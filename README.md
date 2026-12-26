# Topological Sort in C — Kahn's Algorithm
![Tests](https://github.com/HerbertDaca/topsort_C/actions/workflows/tests.yml/badge.svg)
![C](https://img.shields.io/badge/C-C11-blue)
![Complexity](https://img.shields.io/badge/Complexity-O(V%2BE)-brightgreen)
![Benchmark](https://img.shields.io/badge/Benchmark-1M_vertices-blue)
An implementation of Kahn's topological sorting algorithm for directed graphs, with dynamic adjacency lists, linear-time traversal, defensive input parsing, regression tests and an empirical scalability benchmark.

![Scalability benchmark](results/scalability.png)

## Project history and contribution

The original 2024 coursework by Herbert Daca implemented singly linked lists, graph adjacency lists, manual memory allocation, edge removal and Kahn-style topological sorting with cycle detection in C. The original `main.c` and `graph.txt` remain byte-for-byte unchanged at the repository root; their SHA-256 hashes are in [original.sha256](docs/original.sha256). The original sample graph intentionally contains a cycle (0 → 1 → 0). The historical program has a fixed graph size, a local Windows file path, a reversed output order and memory-management problems; it is retained for attribution, not built by the new Makefile.

The December 2026 AI-assisted modernization preserves Kahn's zero-indegree processing principle but replaces the graph representation with dynamically allocated, index-linked adjacency lists, maintains indegree counts, uses an array FIFO, avoids destructive graph mutation, validates input and adds tests, memory checks, benchmark, plots, documentation and CI. The modernized entry point is `src/cli.c`, separate from the original code. No claim is made that the benchmark, tests or optimized implementation existed in 2024.

## Quick start

Linux or WSL with GCC, GNU Make and Python 3 (Python is used for black-box tests and benchmark summaries). The C algorithm is C11; the timing harness uses POSIX `clock_gettime`, and the allocation test uses GNU linker wrapping.

```bash
make
./build/topsort 6 examples.txt
./build/topsort 6 graph.txt
```

The first command prints a valid topological order (multiple orders may be valid). The second detects the cycle in the original sample, writes an error to stderr, returns exit code 1 and prints no partial order.

### Input format and exit codes

The CLI expects the vertex count and a path to an edge list. Vertex IDs are zero-based, from 0 to V−1, inclusive. Lines contain exactly two nonnegative integer IDs (source, destination), with whitespace separating them. Blank lines and comments beginning with `#` are accepted; comments may follow an edge. Duplicate edges, self-loops and isolated vertices are represented without special cases. An empty graph is allowed.

| Exit code | Meaning |
| ---: | --- |
| 0 | A valid complete order, possibly empty |
| 1 | Directed cycle, no topological order exists |
| 2 | Invalid input, I/O or allocation error |

Malformed input, missing input files, overly long lines and out-of-range vertices are rejected. The public API returns typed status codes and does not mutate the graph during sorting. The caller frees the returned order on success and destroys the graph when done.

## Algorithm and complexity

Kahn's algorithm:

1. Maintain the number of incoming edges (indegree) of every vertex as edges are added.
2. Enqueue all vertices with indegree zero.
3. Dequeue a vertex and append it to the result (the same FIFO array).
4. Iterate over its outgoing adjacency entries, decrement each destination's indegree, and enqueue a destination when its indegree becomes zero.
5. If fewer than V vertices were processed, report a directed cycle.

Every vertex is scanned once to initialize the queue, enqueued at most once and dequeued at most once. Every edge leaving a processed vertex is inspected exactly once. Copying indegrees costs O(V). Thus sorting is **O(V+E)** time, with O(V) auxiliary memory. The graph itself requires O(V+E) memory; adding edges with geometric capacity growth takes amortized O(1) per edge. No repeated search of all adjacency lists and no physical deletion of edge nodes are necessary.

The historical implementation prepended sorted vertices to a linked list, checked incoming edges by repeatedly searching adjacency lists, and popped a list node without freeing it. The modern implementation produces the correct processing order, uses a non-destructive array queue, checks allocation results, releases resources on success and failure, and reports cycles explicitly rather than returning an invalid partial order.

## Actual benchmark

GCC 14.2.0, Linux x86_64, Intel Xeon Platinum 8573C, optimization `-O2`. Two deterministic DAG families were evaluated independently: a chain (i→i+1) and fanout (i→i+1, i+2, i+7, when valid). Both families include a chain of dependencies.

Seven sizes from 1,000 to 1,000,000 vertices, one warm-up and nine recorded trials per size/family (126 timed sorts and 14 warm-ups). All measured orders were verified against all input edges and checked for permutation correctness. Only the sort call is timed, including allocation of its scratch arrays and copying of indegrees; graph construction, correctness checking, console output and deallocation of the result are outside the timer. The benchmark records actual work counters (processed vertices and visited adjacency entries). Times are medians, not theoretical estimates.

| Vertices | Chain edges | Chain median (ms) | Fanout edges | Fanout median (ms) |
| ---: | ---: | ---: | ---: | ---: |
| 1,000 | 999 | 0.007 | 2,990 | 0.016 |
| 10,000 | 9,999 | 0.077 | 29,990 | 0.154 |
| 50,000 | 49,999 | 0.534 | 149,990 | 0.838 |
| 100,000 | 99,999 | 0.803 | 299,990 | 1.655 |
| 250,000 | 249,999 | 1.982 | 749,990 | 4.129 |
| 500,000 | 499,999 | 3.990 | 1,499,990 | 9.364 |
| 1,000,000 | 999,999 | 8.997 | 2,999,990 | 20.203 |

For the largest fanout DAG, exactly 1,000,000 vertices and 2,999,990 edge entries were processed. The observed counts support the implemented O(V+E) traversal. The theoretical guarantee follows from the algorithm's loop invariants, not from curve fitting.

**Limitations:** timings are from one virtualized Linux environment and vary with caching, allocations, compiler, host load and CPU. Both graphs are sparse, deterministic and have a chain backbone; this is not a test of dense, random or unusually wide DAGs. Validation and preprocessing durations are not measured. No original-vs-modern speedup is claimed: the original implementation is fixed to six vertices and cannot run a comparable benchmark without further modifications. The plotted min–max bands are not confidence intervals.

Evidence: [raw timings](results/benchmark_runs.csv), [summary](results/benchmark_summary.csv), [environment manifest](results/manifest.json), [chart](results/scalability.png).

## Regression and memory testing

```bash
make test
make sanitize
make benchmark
python3 -m pip install -r requirements.txt
make chart
```

- **37 regression tests**: 16 C cases, 16 CLI cases and 5 allocation-focused cases (8 injected failures); one C case exercises 100 seeded random DAGs. All passed locally.
- **32 tests** from the C and CLI suites passed under AddressSanitizer and UndefinedBehaviorSanitizer locally, with no reported address/undefined-behavior errors. The allocation-interposition tests run separately and verify zero tracked live allocations for the explicitly tested failure paths.
- LeakSanitizer's local attempt was blocked by the process-tracing environment (see [diagnostic](results/leak_sanitizer_environment.txt)). The successful local ASan/UBSan run explicitly set `detect_leaks=0`; it does **not** establish absence of leaks. `make sanitize` defaults to leak detection enabled, and GitHub Actions uses that default. The remote action is prepared but has not yet been run.
- In an environment with the same restriction, rerun `make sanitize ASAN_OPTIONS=detect_leaks=0:halt_on_error=1`. On an ordinary Linux runner, keep the default.

See [test log](results/test_log.txt) and [sanitizer log](results/sanitizer_log.txt). This is testing coverage, not a proof of memory safety.

## Repository layout

| Path | Role |
| --- | --- |
| `main.c`, `graph.txt` | Historical, original source and cyclic graph |
| `include/topsort.h` | Public graph and sort API |
| `src/topsort.c` | Modern graph, Kahn sorter, independent order validator |
| `src/cli.c` | Portable input and output |
| `examples.txt` | Acyclic demonstration graph |
| `tests/` | C, CLI and allocation failure regression tests |
| `benchmark/` | C benchmark, summary, manifest and plotting scripts |
| `results/` | Recorded experiments, charts and test logs |
| `Makefile` | Build/test/sanitize/benchmark targets |
| `.github/workflows/tests.yml` | CI configuration |

## Updating the existing repository

Keep the existing history; this package is an update, not a replacement repository. The original code and graph remain at the same paths. Precompiled binaries, object files and local Code::Blocks configuration are not included. If these are already tracked on GitHub, remove them from the current branch in an ordinary commit if desired; `.gitignore` alone does not untrack files. The original commit history remains available. Do not execute historical binaries to run the new code. No new license is assigned without the author's choice.
