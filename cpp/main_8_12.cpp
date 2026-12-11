#include <iostream>
#include <bit>
#include <cstring>
// The IDCM orbit can be chosen at compile time, e.g. -DDATA_FILE='"../Data/Data_8_12_12.cpp"'
#ifndef DATA_FILE
#define DATA_FILE "../Data/Data_8_12_0.cpp"
#endif
#include DATA_FILE
#include <string>
#include <algorithm>
#include <iostream>

using namespace std;

// 708 ridges for orbits 0 and 15, 720 for orbits 12 and 13
#ifndef NBR_RIDGES
#define NBR_RIDGES 720
#endif
#define RESULT_SIZE (1u<<25)
#ifndef NBR_LOOPS
#define NBR_LOOPS 1 //the first batch of NBR_X0 values only, for comparison with the GPU output
#endif
#define DIVISOR 32

struct StructX0 {
    unsigned long X0 = 0ul;
    unsigned int precalc[14] = {0u};
};

const int nbrX0 = NBR_X0;
const int nbrX1 = NBR_X1;
unsigned int listX1[nbrX1];
//unsigned long out[RESULT_SIZE];
//int nOut = 0;
StructX0 listX0[nbrX0];


void increment_vect(unsigned int vect[], const unsigned int ref[], const int starting_index, const int size) {
    vect[0] = (vect[0] + 1) % ref[starting_index];
    int k = 0;
    while (vect[k] == 0 and k < size - 1) {
        k += 1;
        vect[k] = (vect[k] + 1) % ref[starting_index + k];
    }
}

int main() {
    unsigned int vectX0[sizeVectX0];
    for (int k = 0; k < sizeVectX0; k++) vectX0[k] = 0;
    unsigned int vectX1[sizeVectX1];
    for (int k = 0; k < sizeVectX1; k++) vectX1[k] = 0;
    unsigned int list_shifts[NBR_GROUPS];
    unsigned int list_ref[NBR_GROUPS - 1];
    unsigned long list_elementary[NBR_GROUPS - 1][11];
    unsigned long X0;
    for (int l = 0; l < N; l++) {
        for (int k = 0; k < NBR_FACETS; k++) {
            if (M[l][k] < 0 || M[l][k] >= NBR_RIDGES) {
                cerr << "Ridge index " << M[l][k] << " does not fit in NBR_RIDGES=" << NBR_RIDGES
                     << ", recompile with a larger -DNBR_RIDGES\n";
                return 1;
            }
        }
    }
    //Initialiser les shifts et les générateurs de combinaison linéaire
    list_shifts[NBR_GROUPS - 1] = 64 - NBR_GENERATORS;
    for (int k = NBR_GROUPS - 2; k > -1; k--) {
        list_shifts[k] = list_groups[k + 1] + list_shifts[k + 1];
    }
    for (int i = 1; i < NBR_GROUPS; i++) {
        int position = 0;
        for (unsigned int j = 0; j < (1u << (list_groups[i])); j++) {
            if (std::popcount(j) <= 2) {
                unsigned long jl = j;
                list_elementary[i - 1][position] = (jl << list_shifts[i]);
                position += 1;
            }
        }
        list_ref[i - 1] = position;
    }
    // Check that the split of the generators between X0 (64 bits) and X1 (32 bits, bit 31 being reserved)
    // is valid, and that NBR_X0, NBR_X1 and NBR_LOOPS cover every combination exactly once
    if (sizeVectX0 + sizeVectX1 != NBR_GROUPS - 1) {
        cerr << "sizeVectX0 + sizeVectX1 must be equal to NBR_GROUPS - 1\n";
        return 1;
    }
    unsigned long totalX0 = 1, totalX1 = 1;
    for (int i = 0; i < sizeVectX0; i++) totalX0 *= list_ref[i];
    for (int i = sizeVectX0; i < NBR_GROUPS - 1; i++) {
        totalX1 *= list_ref[i];
        for (unsigned int k = 0; k < list_ref[i]; k++) {
            if (list_elementary[i][k] >> 31) {
                cerr << "The generators of X1 do not fit in bits 0 to 30 (group " << i + 1
                     << "), move groups from X1 to X0 by increasing sizeVectX0\n";
                return 1;
            }
        }
    }
    if (totalX1 != (unsigned long) NBR_X1) {
        cerr << "NBR_X1 must be " << totalX1 << " for this data file\n";
        return 1;
    }
    if ((unsigned long) NBR_X0 * NBR_LOOPS > totalX0) {
        cerr << "NBR_X0 * NBR_LOOPS = " << (unsigned long) NBR_X0 * NBR_LOOPS << " exceeds the " << totalX0
             << " values of X0\n";
        return 1;
    }
    if ((unsigned long) NBR_X0 * NBR_LOOPS < totalX0) {
        cerr << "Note: partial enumeration of " << (unsigned long) NBR_X0 * NBR_LOOPS << " out of the " << totalX0
             << " values of X0\n";
    }
    //Initialiser les listX1
    unsigned int X1;
    for (unsigned int &X1_val: listX1) {
        X1 = 1u << 31;
        for (int i = 0; i < sizeVectX1; i++) {
            X1 |= (list_elementary[i + sizeVectX0][vectX1[i]]);
        }
        X1_val = X1;
        increment_vect(vectX1, list_ref, sizeVectX0, sizeVectX1);
    }
    for (int l = 0; l < NBR_LOOPS; l++) {
        for (auto &dataX0: listX0) {
            for (unsigned int &dataPrecalc: dataX0.precalc) {
                dataPrecalc = 0;
            }
        }
        for (auto &dataX0: listX0) {
            X0 = (1ul << 63);
            for (int i = 0; i < sizeVectX0; i++) {
                X0 |= list_elementary[i][vectX0[i]];
            }
            dataX0.X0 = X0;
            increment_vect(vectX0, list_ref, 0, sizeVectX0);
        }
        for (auto &dataX0: listX0) {
            for (int i = 0; i < NBR_FACETS; i++) {
                if ((std::popcount(dataX0.X0 & A[i])) & 1u) {
                    dataX0.precalc[i / DIVISOR] |= (1u << (i % DIVISOR));
                }
            }
        }
        // Thread-safe with -fopenmp: the working arrays and counters are local to each iteration,
        // A, M, F and listX1 are only read, and each output line is written in a critical section
        // (the lines then come out in an arbitrary order, compare sorted outputs)
        #pragma omp parallel for schedule(dynamic, 256)
        for (int idx = 0; idx < nbrX0; idx++) {
            const StructX0 &dataX0 = listX0[idx];
            unsigned int a[NBR_FACETS];
            int r[NBR_RIDGES];
            bool Ax[NBR_FACETS];
            for (int j = 0; j < NBR_FACETS; j++) a[j] = ((A[j] << 33) >> 33)| (((dataX0.precalc[j/DIVISOR] >> (j % DIVISOR)) & 1u) << 31);
            const unsigned long X0_val = dataX0.X0;
            for (const unsigned int &X1_val: listX1) {
                memset(r, 0, sizeof(r));
                memset(Ax,false, sizeof(Ax));
                int count = 0;
                bool skip = false;
                for (int j = 0; j < NBR_FACETS; j++) {
                    Ax[j] = std::popcount(a[j] & X1_val) & 1;
                    if (Ax[j]) count++;
                    if (count > MAX_NBR_FACETS) {
                        skip = true;
                        break;
                    }
                }
                if (skip) continue;
                for (int j = 0; j < NBR_FACETS; j++) {
                    if (Ax[j]) {
                        for (int k = 0; k < N; k++) {
                            /*If the pseudomanifold condition is not satisfied*/
                            r[M[k][j]]++;
                            if ((r[M[k][j]]) >= 3) {
                                skip = true;
                                break;
                            }
                        }
                    }
                    if (skip) break;
                }
                if (skip) continue;
                string line = "[";
                bool first_appeared = false;
                for (int j = 0; j < NBR_FACETS; j++) {
                    if (std::popcount((X0_val | (unsigned long) (X1_val ^ (1u << 31))) & A[j]) & 1ul) {
                        if (first_appeared) line += ',';
                        first_appeared = true;
                        line += to_string(F[j]);
                    }
                }
                line += "]\n";
                #pragma omp critical
                cout << line;
            }
        }
    }
    return 0;
}



