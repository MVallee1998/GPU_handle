# Presentation
This project contains the CUDA and C++ implementations of **Algorithm 1** in [arxiv:2301.00806](https://arxiv.org/abs/2301.00806) for enumerating weak pseudo-manifolds of Picard number four having maximal Buchstaber number.

The algorithm and its results are published in:
- [The characterization of $(n-1)$-spheres with $n+4$ vertices having maximal Buchstaber number](https://doi.org/10.1515/crelle-2024-0027), _Journal für die reine und angewandte Mathematik (Crelle's Journal)_ 2024 (811), 267–292 ([arXiv:2301.00806](https://arxiv.org/abs/2301.00806)).
- [GPU Algorithm for Enumerating PL Spheres of Picard Number 4: Application to Toric Topology](https://doi.org/10.4230/LIPIcs.SoCG.2024.41), _40th International Symposium on Computational Geometry (SoCG 2024)_, LIPIcs 293, 41:1–41:15 (archived software: [doi:10.4230/artifacts.22476](https://doi.org/10.4230/artifacts.22476)).
# Abstract
We provide a GPU-friendly algorithm for obtaining all weak pseudo-manifolds whose facets are all in an input set of facets satisfying given conditions. We use it here to completely list up toric colorable seed PL-spheres with a few vertices implying the complete characterization of PL-spheres of dimension $n−1$ with $n+4$ vertices having maximal Buchstaber numbers.
# Content
The [Data](./Data) folder gathers the input facets for all the necessary dimensions $n-1$, one for each IDCM orbit. This data was computed using python, since it does not require much computing power.

The [cuda](./cuda) folder gathers the GPU algorithms, with one file for each dimension $n-1$. Note the changes in the values of aliases (number of active threads, etc...) which changes according to each IDCM orbit for the best suitability to the GPU. For the case ``8_12`` these values are derived from the chosen data file (see [Testing the CUDA algorithm](#testing-the-cuda-algorithm)).

The [C++](./cpp) folder contains the CPU version of the GPU algorithm which was used for comparing the output with the GPU algorithm.

The [build](./build) folder contains the SLURM job scripts that were used for running the GPU executables on a cluster; adapt the job name, paths and executable name to your own setup.

Remember to change the data file you are using as an input in the appropriate ``*.cu`` or ``*.cpp`` script at line 5 (for the case ``8_12``, use ``-DDATA_FILE`` as explained below).
# How to compile and run the algorithm?
### Installing NVIDIA® CUDA® Toolkit
This GPU algorithm was implemented for NVIDIA graphic cards only.
The installation information can be found on the official [NVIDIA website](https://developer.nvidia.com/cuda-toolkit).
We strongly advise the interested reader to use Linux for compiling and running the algorithm.

If you cannot install the toolkit system-wide, a user-level alternative is a conda environment (pick a CUDA version no newer than the one ``nvidia-smi`` reports for your driver):
```bash
conda create -n cuda13 -c conda-forge cuda-nvcc=13.5 cuda-cudart-dev=13.5 cuda-version=13.5
conda activate cuda13
```
The code needs a C++20 compiler (it uses ``std::popcount``); it was last tested with CUDA 13.5 and GCC 15/16.
### Compiling and running the CUDA algorithm
An example is better than a thousand words, if launched from the root folder of the project, the following command
```bash
nvcc -std=c++20 -O3 -arch=sm_86 ./cuda/main_8_12.cu -o ./build/GPU_exec_8_12
```
will compile the cuda script ``main_8_12.cu`` into the executable ``GPU_exec_8_12``,
where:
- ``nvcc`` is the CUDA Toolkit compiler installed beforehand (e.g. ``/usr/local/cuda/bin/nvcc``).
- ``-std=c++20`` is required, ``nvcc`` defaults to C++17.
- ``./cuda/main_8_12.cu`` is the CUDA script we want to compile and ``-o ./build/GPU_exec_8_12`` is the argument for specifying the output executable.
- ``-arch=sm_86`` is the argument for specifying the architecture of the graphic card used for running the algorithm, find yours [here](https://developer.nvidia.com/cuda-gpus).

The compiler warns that some integer constants of the data files are "so large that they are unsigned": this is expected, as they are stored in ``unsigned long`` arrays, and these warnings can be silenced with ``-w``.

For running it, it suffices to launch the executable ``./build/GPU_exec_8_12`` in the terminal with an output parsing to a file (e.g. ``mkdir -p outputs && ./build/GPU_exec_8_12 > ./outputs/GPU_output_8_12.txt``).
The output is only written at the end of the run (or when more than $2^{23}$ results are buffered); errors are reported on the standard error and make the program exit with a non-zero status.

For the case ``8_12``, the IDCM orbit can be selected at compile time instead of editing the source; the number of threads per block is derived from the number of facets of the orbit:
```bash
nvcc -std=c++20 -O3 -arch=sm_86 -DDATA_FILE='"../Data/Data_8_12_12.cpp"' ./cuda/main_8_12.cu -o ./build/GPU_exec_8_12_12
```
Adding ``-DNBR_LOOPS=1`` restricts the run to the first batch of ``NBR_X0`` values, which is the batch the C++ version enumerates, and is useful for comparing both outputs.
### Compiling the C++ algorithm
For compiling, for example launch:
```bash
g++ -std=c++20 -O2 ./cpp/main_8_12.cpp -o ./build/CPU_exec_8_12
```
(``-DDATA_FILE=...`` works here too for the case ``8_12``.)
Do not add ``-fopenmp``: the OpenMP pragma in the C++ version is not thread-safe as written (the array ``a`` is shared between threads and ``F`` is made private, hence uninitialized), so the program must be compiled and run single-threaded.
For running it, it suffices to launch the executable ``./build/CPU_exec_8_12`` in the terminal with an output parsing to a file (e.g. ``./build/CPU_exec_8_12 > ./outputs/CPU_output_8_12.txt``).
Note that the C++ version only enumerates the first batch of ``NBR_X0`` values (``NBR_LOOPS 1``), it is meant for checking the GPU algorithm rather than for a complete enumeration.

### Testing the CUDA algorithm
For the case ``8_12``, there are four IDCM orbits, all handled by [main_8_12.cu](./cuda/main_8_12.cu):

| orbit | data file | facets | ridges | threads per block | ``NBR_X0`` (X0 per loop) | ``NBR_X1`` | loops |
|-------|-----------|--------|--------|-------------------|--------------------------|------------|-------|
| 0  | [Data_8_12_0.cpp](./Data/Data_8_12_0.cpp)   | 304 | 708 | 76 | 1 771 561 | 98   | 121 |
| 12 | [Data_8_12_12.cpp](./Data/Data_8_12_12.cpp) | 312 | 720 | 78 | 5 021 863 | 224  | 121 |
| 13 | [Data_8_12_13.cpp](./Data/Data_8_12_13.cpp) | 312 | 720 | 78 | 1 771 561 | 448  | 121 |
| 15 | [Data_8_12_15.cpp](./Data/Data_8_12_15.cpp) | 304 | 708 | 76 | 1 771 561 | 112  | 121 |

The GPU and CPU versions enumerate the same complexes for the first loop, so the GPU output can be checked against the CPU output for a given orbit (here orbit ``12``) with:
```bash
mkdir -p build outputs
ORBIT=12
nvcc -std=c++20 -O3 -arch=sm_86 -DNBR_LOOPS=1 -DDATA_FILE="\"../Data/Data_8_12_$ORBIT.cpp\"" ./cuda/main_8_12.cu -o ./build/GPU_test_8_12_$ORBIT
g++ -std=c++20 -O2 -DDATA_FILE="\"../Data/Data_8_12_$ORBIT.cpp\"" ./cpp/main_8_12.cpp -o ./build/CPU_test_8_12_$ORBIT
./build/GPU_test_8_12_$ORBIT | sort > ./outputs/GPU_test_8_12_$ORBIT.txt
./build/CPU_test_8_12_$ORBIT | sort > ./outputs/CPU_test_8_12_$ORBIT.txt
cmp ./outputs/GPU_test_8_12_$ORBIT.txt ./outputs/CPU_test_8_12_$ORBIT.txt && echo "GPU and CPU outputs are identical"
```
The outputs are sorted before comparing since the GPU returns the complexes in no particular order.

Since both versions share the same encoding of the generators, an identical output is necessary but not sufficient: each output line should also be a distinct complex, all of whose ridges are contained in exactly two facets.
In particular, the generators are split between ``X0`` (64 bits, the first ``sizeVectX0`` groups) and ``X1`` (32 bits, the last ``sizeVectX1`` groups, bit 31 being reserved), so the generators of ``X1`` must fit in bits 0 to 30.
Both versions now check this at startup, together with ``NBR_X1`` and the coverage of every ``X0`` by ``NBR_X0 * NBR_LOOPS``, and stop with an error otherwise.
The data file of orbit ``12`` was affected (its group 9 was spread over bits 30 to 32, so 7 values of ``X1`` were merged into 2, which led to duplicates and to complexes never being enumerated); it was fixed by moving this group from ``X1`` to ``X0`` (``sizeVectX0`` from 8 to 9, ``NBR_X1`` from 1568 to 224 and ``NBR_X0`` from 717 409 to 5 021 863), the facets being unchanged.

Last check (December 2026, CUDA 13.5, GCC 15.3 for ``nvcc`` and GCC 16.2 for the C++ version, NVIDIA RTX A2000 Laptop GPU, single-threaded C++ version):

| orbit | complexes in the first loop | GPU vs CPU | GPU time (first loop) | CPU time (first loop) | speedup | complexes, full GPU run | GPU time (full run) |
|-------|-----------------------------|------------|-----------------------|-----------------------|---------|-------------------------|---------------------|
| 0     | 3370                        | identical  | 2.7 s                 | 2 min 09 s            | ×48     | 29 596                  | 5 min 11 s          |
| 12    | 3974                        | identical  | 10.1 s                | 15 min 38 s           | ×93     | 35 025                  | 19 min 52 s         |
| 13    | 4299                        | identical  | 4.9 s                 | 10 min 12 s           | ×124    |                         |                     |
| 15    | 4581                        | identical  | 2.7 s                 | 3 min 01 s            | ×67     |                         |                     |

The speedup is the ratio of the CPU time to the GPU time for the first loop, the GPU time including the host-side precomputation and the output, against a single CPU core.
All the complexes listed are distinct and are weak pseudo-manifolds. With the former split of orbit ``12``, the full run gave 62 833 lines but only 16 222 distinct complexes, all of them among the 35 025 above.

# What to do with the output of the algorithm ?
The algorithm outputs all weak pseudo manifolds having their facets in a given set and satisfying the upper bound conjecture.
These simplicial complexes are pure and encoded as the list of their facets in a binary form.
For example the binary array ``[3,5,6]`` represents the simplicial complex whose facets are ``[[1,2],[1,3],[2,3]]``, it is the boundary of a 2-simplex having vertices ``1,2,3``.
See the aforementioned article for what is left to perform in order to obtain the complete list of seed PL-spheres of Picard number 4 having maximal Buchstaber number. 

# The results obtained with this algorithm
Find in the [Results](./Results) folder the complete database (up to simplicial isomorphisms) of Seed PL-spheres of Picard number $p$ smaller or equal to four having maximal Buchstaber number.
The name format of the files is ``CSPLS_n_m`` where $n-1$ represents the dimension and $m$ the number of vertices, the letters ``CSPLS`` stand for _Colorizable Seed PL-Spheres_. 
Once more, these text files store the PL-spheres as the array of the binary representation of their facets.
Their quantity is as follows:

| p⟍n | $1$ | $2$ | $3$ | $4$    | $5$   | $6$   | $7$    | $8$   | $9$   | $10$ | $11$ | $>11$ | total  |
|-----|-----|-----|-----|--------|-------|-------|--------|-------|-------|------|------|-------|--------|
| $1$ | $1$ |     |     |        |       |       |        |       |       |      |      |       | $1$    |
| $2$ |     | $1$ |     |        |       |       |        |       |       |      |      |       | $1$    |
| $3$ |     | $1$ | $1$ | $1$    |       |       |        |       |       |      |      |       | $3$    |
| $4$ |     | $1$ | $4$ | $20+1$ | $142$ | $733$ | $1190$ | $776$ | $243$ | $39$ | $4$  |       | $3153$ |

Notice the $+1$ for $p=4,m=8$ which is not in the file [CSPLS_4_8](./Results/CSPLS_4_8) and which represents a product of simplices.

# References
If you use this code or the database, please cite:
- Suyoung Choi, Hyeontae Jang and Mathieu Vallée. _The characterization of $(n-1)$-spheres with $n+4$ vertices having maximal Buchstaber number._ J. reine angew. Math. (Crelle's Journal) 2024 (811), 267–292. [doi:10.1515/crelle-2024-0027](https://doi.org/10.1515/crelle-2024-0027), [arXiv:2301.00806](https://arxiv.org/abs/2301.00806).
- Suyoung Choi, Hyeontae Jang and Mathieu Vallée. _GPU Algorithm for Enumerating PL Spheres of Picard Number 4: Application to Toric Topology._ In 40th International Symposium on Computational Geometry (SoCG 2024), LIPIcs 293, 41:1–41:15. Schloss Dagstuhl – Leibniz-Zentrum für Informatik, 2024. [doi:10.4230/LIPIcs.SoCG.2024.41](https://doi.org/10.4230/LIPIcs.SoCG.2024.41).
