# Presentation
> This GPU algorithm is now superseded by the dynamic programming algorithm of the repository [Pic5_public](https://github.com/MVallee1998/Pic5_public), which gives the same results.

CUDA and C++ implementations of **Algorithm 1** of [arXiv:2301.00806](https://arxiv.org/abs/2301.00806), which enumerates the weak pseudo-manifolds of Picard number four having maximal Buchstaber number.
It does not produce the whole database, only the hard cases of ``8_12`` and all of ``9_13``, ``10_14`` and ``11_15``; the other cases were computed in Python with [SC_toolbox](https://github.com/MVallee1998/SC_toolbox).

Published in:
- [The characterization of $(n-1)$-spheres with $n+4$ vertices having maximal Buchstaber number](https://doi.org/10.1515/crelle-2024-0027), _Journal für die reine und angewandte Mathematik (Crelle's Journal)_ 2024 (811), 267–292 ([arXiv:2301.00806](https://arxiv.org/abs/2301.00806)).
- [GPU Algorithm for Enumerating PL Spheres of Picard Number 4: Application to Toric Topology](https://doi.org/10.4230/LIPIcs.SoCG.2024.41), _40th International Symposium on Computational Geometry (SoCG 2024)_, LIPIcs 293, 41:1–41:15 (archived software: [doi:10.4230/artifacts.22476](https://doi.org/10.4230/artifacts.22476)).
# Abstract
We provide a GPU-friendly algorithm for obtaining all weak pseudo-manifolds whose facets are all in an input set of facets satisfying given conditions. We use it here to completely list up toric colorable seed PL-spheres with a few vertices implying the complete characterization of PL-spheres of dimension $n−1$ with $n+4$ vertices having maximal Buchstaber numbers.
# Content
- [Data](./Data): the input facets, one file per IDCM orbit, computed in Python.
- [cuda](./cuda): the GPU algorithm, one file per dimension $n-1$. The aliases (number of active threads, etc.) are tuned to each IDCM orbit; for ``8_12`` they are derived from the data file (see [Testing the CUDA algorithm](#testing-the-cuda-algorithm)).
- [C++](./cpp): the CPU version, used to check the GPU output.
- [build](./build): the SLURM job scripts used on a cluster; adapt the job name, paths and executable name.

The input data file is set by the ``#include`` at line 4 of each ``*.cu`` or ``*.cpp`` file; for ``8_12``, use ``-DDATA_FILE`` instead (see below).
# How to compile and run the algorithm?
### Installing NVIDIA® CUDA® Toolkit
The GPU algorithm runs on NVIDIA graphics cards only. Install the [CUDA Toolkit](https://developer.nvidia.com/cuda-toolkit), preferably on Linux, or in a conda environment (with a CUDA version no newer than the one ``nvidia-smi`` reports):
```bash
conda create -n cuda13 -c conda-forge cuda-nvcc=13.5 cuda-cudart-dev=13.5 cuda-version=13.5
conda activate cuda13
```
The code needs C++20 (``std::popcount``); it was last tested with CUDA 13.5 and GCC 15/16.
### Compiling and running the CUDA algorithm
From the root folder of the project:
```bash
nvcc -std=c++20 -O3 -arch=sm_86 ./cuda/main_8_12.cu -o ./build/GPU_exec_8_12
mkdir -p outputs && ./build/GPU_exec_8_12 > ./outputs/GPU_output_8_12.txt
```
- ``-std=c++20`` is required: ``nvcc`` defaults to C++17.
- ``-arch=sm_86`` is the architecture of the graphics card, find yours [here](https://developer.nvidia.com/cuda-gpus).
- ``-w`` silences the expected warnings that some integer constants of the data files are "so large that they are unsigned" (they are stored in ``unsigned long`` arrays).

The output is written at the end of the run, or whenever more than $2^{23}$ results are buffered. Errors go to the standard error, with a non-zero exit status.

For ``8_12``, the IDCM orbit is chosen at compile time, and the number of threads per block is derived from its number of facets:
```bash
nvcc -std=c++20 -O3 -arch=sm_86 -DDATA_FILE='"../Data/Data_8_12_12.cpp"' ./cuda/main_8_12.cu -o ./build/GPU_exec_8_12_12
```
``-DNBR_LOOPS=1`` restricts the run to the first batch of ``NBR_X0`` values, the one the C++ version enumerates.
### Compiling the C++ algorithm
```bash
g++ -std=c++20 -O2 ./cpp/main_8_12.cpp -o ./build/CPU_exec_8_12
./build/CPU_exec_8_12 > ./outputs/CPU_output_8_12.txt
```
This build is single-threaded (``-DDATA_FILE=...`` works here too).
For ``8_12``, compile with ``-fopenmp`` to use all the cores, and choose the number of threads with ``OMP_NUM_THREADS`` (all the logical cores by default):
```bash
g++ -std=c++20 -O2 -fopenmp ./cpp/main_8_12.cpp -o ./build/CPU_exec_8_12_omp
OMP_NUM_THREADS=8 ./build/CPU_exec_8_12_omp > ./outputs/CPU_output_8_12.txt
```
The multithreaded output comes in an arbitrary order, which changes between runs: compare sorted outputs.

The C++ version only enumerates the first batch of ``NBR_X0`` values (``NBR_LOOPS 1``): it checks the GPU algorithm rather than performing a complete enumeration.

### Testing the CUDA algorithm
Four IDCM orbits of ``8_12`` are handled here, all by [main_8_12.cu](./cuda/main_8_12.cu):

| orbit | data file | facets | ridges | threads per block | ``NBR_X0`` (X0 per loop) | ``NBR_X1`` | loops |
|-------|-----------|--------|--------|-------------------|--------------------------|------------|-------|
| 0  | [Data_8_12_0.cpp](./Data/Data_8_12_0.cpp)   | 304 | 708 | 76 | 1 771 561 | 98   | 121 |
| 12 | [Data_8_12_12.cpp](./Data/Data_8_12_12.cpp) | 312 | 720 | 78 | 5 021 863 | 224  | 121 |
| 13 | [Data_8_12_13.cpp](./Data/Data_8_12_13.cpp) | 312 | 720 | 78 | 1 771 561 | 448  | 121 |
| 15 | [Data_8_12_15.cpp](./Data/Data_8_12_15.cpp) | 304 | 708 | 76 | 1 771 561 | 112  | 121 |

Both versions enumerate the same complexes in the first loop, so the GPU output can be checked against the CPU output, here for orbit ``12``:
```bash
mkdir -p build outputs
ORBIT=12
nvcc -std=c++20 -O3 -arch=sm_86 -DNBR_LOOPS=1 -DDATA_FILE="\"../Data/Data_8_12_$ORBIT.cpp\"" ./cuda/main_8_12.cu -o ./build/GPU_test_8_12_$ORBIT
g++ -std=c++20 -O2 -DDATA_FILE="\"../Data/Data_8_12_$ORBIT.cpp\"" ./cpp/main_8_12.cpp -o ./build/CPU_test_8_12_$ORBIT
./build/GPU_test_8_12_$ORBIT | sort > ./outputs/GPU_test_8_12_$ORBIT.txt
./build/CPU_test_8_12_$ORBIT | sort > ./outputs/CPU_test_8_12_$ORBIT.txt
cmp ./outputs/GPU_test_8_12_$ORBIT.txt ./outputs/CPU_test_8_12_$ORBIT.txt && echo "GPU and CPU outputs are identical"
```
The outputs are sorted because the GPU returns the complexes in no particular order.

Since both versions share the same encoding of the generators, an identical output is necessary but not sufficient: each line should also be a distinct complex, each of whose ridges lies in exactly two facets.
The generators are split between ``X0`` (64 bits, the first ``sizeVectX0`` groups) and ``X1`` (32 bits, the last ``sizeVectX1`` groups, bit 31 reserved), so the generators of ``X1`` must fit in bits 0 to 30.
Both versions check this at startup, together with ``NBR_X1`` and the coverage of every ``X0`` by ``NBR_X0 * NBR_LOOPS``, and stop with an error otherwise.

Last check (December 2026, CUDA 13.5, GCC 15.3 for ``nvcc`` and GCC 16.2 for the C++ version; GPU: NVIDIA RTX A2000 8GB Laptop; CPU: Intel Core i7-12700H, 14 cores, C++ version with ``-fopenmp`` and ``OMP_NUM_THREADS=20``):

| orbit | complexes, first loop | GPU time, first loop | CPU time, first loop | speedup | complexes, full GPU run | GPU time, full run |
|-------|-----------------------|----------------------|----------------------|---------|-------------------------|--------------------|
| 0     | 3370                  | 2.7 s                | 15.4 s               | ×5.7    | 29 596                  | 5 min 11 s         |
| 12    | 3974                  | 10.1 s               | 1 min 20 s           | ×7.9    | 35 025                  | 19 min 52 s        |
| 13    | 4299                  | 4.9 s                | 49.2 s               | ×10     |                         |                    |
| 15    | 4581                  | 2.7 s                | 14.6 s               | ×5.4    |                         |                    |

For every orbit, the GPU and CPU outputs of the first loop are identical, and all the complexes listed are distinct weak pseudo-manifolds.
The speedup is the ratio of the CPU time to the GPU time, the GPU time including the host-side precomputation and the output.

# What to do with the output of the algorithm?
The output lists all the weak pseudo-manifolds whose facets are in the given set and which satisfy the upper bound conjecture.
Each of these pure simplicial complexes is encoded as the list of its facets in binary form: e.g. ``[3,5,6]`` stands for the facets ``[[1,2],[1,3],[2,3]]``, the boundary of the 2-simplex on the vertices ``1,2,3``.
See the aforementioned article for the remaining steps towards the complete list of seed PL-spheres of Picard number 4 having maximal Buchstaber number.

# The results obtained with this algorithm
The [Results](./Results) folder holds the complete database, up to simplicial isomorphism, of the seed PL-spheres of Picard number $p \le 4$ having maximal Buchstaber number.
The files are named ``CSPLS_n_m`` (_Colorizable Seed PL-Spheres_), where $n-1$ is the dimension and $m$ the number of vertices; each sphere is stored as the array of the binary representation of its facets.
Their numbers:

| p⟍n | $1$ | $2$ | $3$ | $4$    | $5$   | $6$   | $7$    | $8$   | $9$   | $10$ | $11$ | $>11$ | total  |
|-----|-----|-----|-----|--------|-------|-------|--------|-------|-------|------|------|-------|--------|
| $1$ | $1$ |     |     |        |       |       |        |       |       |      |      |       | $1$    |
| $2$ |     | $1$ |     |        |       |       |        |       |       |      |      |       | $1$    |
| $3$ |     | $1$ | $1$ | $1$    |       |       |        |       |       |      |      |       | $3$    |
| $4$ |     | $1$ | $4$ | $20+1$ | $142$ | $733$ | $1190$ | $776$ | $243$ | $39$ | $4$  |       | $3153$ |

The $+1$ for $p=4,m=8$ is a product of simplices, which is not in [CSPLS_4_8](./Results/CSPLS_4_8).

# References
If you use this code or the database, please cite:
- Suyoung Choi, Hyeontae Jang and Mathieu Vallée. _The characterization of $(n-1)$-spheres with $n+4$ vertices having maximal Buchstaber number._ J. reine angew. Math. (Crelle's Journal) 2024 (811), 267–292. [doi:10.1515/crelle-2024-0027](https://doi.org/10.1515/crelle-2024-0027), [arXiv:2301.00806](https://arxiv.org/abs/2301.00806).
- Suyoung Choi, Hyeontae Jang and Mathieu Vallée. _GPU Algorithm for Enumerating PL Spheres of Picard Number 4: Application to Toric Topology._ In 40th International Symposium on Computational Geometry (SoCG 2024), LIPIcs 293, 41:1–41:15. Schloss Dagstuhl – Leibniz-Zentrum für Informatik, 2024. [doi:10.4230/LIPIcs.SoCG.2024.41](https://doi.org/10.4230/LIPIcs.SoCG.2024.41).
