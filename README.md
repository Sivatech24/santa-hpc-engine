# Santa HPC Engine 0.1.0

A modular C++17 + optional CUDA implementation of the computational parts of
`santa_fixed.ipynb` and `santa.ipynb`.

## What this version implements

- Loads the three Santa competition CSV files.
- Extracts the notebook's 52-feature ML matrix and adds separately named EDA metrics (medians, register utilization, raw target headroom gap, and input-order differences).
- Computes arithmetic relationship counts (addition, subtraction,
  multiplication, exact division) on the union of starting values and targets.
- Uses OpenMP for CPU arithmetic matching when available.
- Splits target batches across every visible CUDA device; on Kaggle T4 x2 this uses both GPUs when there are enough targets.
- Simulates every baseline program with strict register, arithmetic, positivity,
  exact-division and value-limit checks.
- Performs dependency-aware pruning and re-simulates the result before accepting.
- Writes feature CSVs, arithmetic candidate counts, submission CSV and audit CSV.

## Important scope boundary

This is the first accelerated foundation, not a complete optimal-program solver.
The notebook's arithmetic candidate analysis uses `starting_values ∪ targets`
as a mathematical candidate pool. Those matches are **not proof that an
instruction is executable at a particular point in a program**. The separate
simulator enforces actual register availability.

The included `enumerate_one_step` interface is a bounded executable-instruction
enumerator. Multi-step search, beam search, Pareto optimization and GPU state
frontiers should be added only after defining a search objective and proving
state-equivalence rules.

## Build on Windows

Install Visual Studio 2022 C++ build tools and CMake. For CUDA acceleration,
install a compatible NVIDIA driver and CUDA Toolkit with `nvcc`.

```powershell
cmake -S . -B build -A x64 -DSANTA_ENABLE_CUDA=ON
cmake --build build --config Release -j
```

CPU-only build:

```powershell
cmake -S . -B build -A x64 -DSANTA_ENABLE_CUDA=OFF
cmake --build build --config Release -j
```

The build first looks for the system `nlohmann_json` package, then falls back to CMake FetchContent. Install `nlohmann-json3-dev` on Debian/Ubuntu to build without FetchContent.

## Run

```powershell
.\build\Release\santa_hpc.exe `
  "C:\path\practice_puzzles.csv" `
  "C:\path\puzzles.csv" `
  "C:\path\sample_submission.csv" `
  "C:\path\santa_output"
```

Expected output files:

- `practice_features.csv`
- `scored_features.csv`
- `practice_arithmetic_candidates.csv`
- `submission.csv`
- `submission_audit.csv`

## CUDA notes

The CMake file targets compute capabilities 7.5 (Tesla T4) and 8.6
(RTX 3050). CUDA is optional. The CUDA kernel evaluates target × candidate ×
candidate combinations in parallel and uses overflow guards for 64-bit
unsigned arithmetic.

The CUDA arithmetic evaluator partitions target batches across all visible GPUs. The current code assumes non-negative puzzle integers fit in `uint64_t`.
If the actual competition data contains values above `2^64-1`, the parser and
CPU verifier must be upgraded to arbitrary-precision integers; such values
must not silently be truncated or sent to this CUDA kernel.

## Design

- `types.hpp`: shared domain types.
- `csv.hpp/.cpp`: CSV input/output.
- `features.hpp/.cpp`: reusable feature and arithmetic analysis.
- `simulator.hpp/.cpp`: exact simulator and dependency pruning.
- `search.hpp/.cpp`: executable one-step candidate enumeration.
- `cuda_api.hpp` and `arithmetic_kernel.cu`: optional GPU backend.
- `main.cpp`: CLI orchestration.

The code deliberately keeps the verifier on CPU as the final authority. The notebooks use two meanings of `target_headroom`: the ML notebook uses `value_limit / max(target_max, 1)`, while the fixed EDA notebook uses `value_limit - target_max`. This project keeps the ratio as `target_headroom` and exposes the difference separately as `target_headroom_gap` to avoid silently conflating them. It also retains sorted target differences for the ML feature definition and adds `input_order_difference_*` fields for the fixed notebook's input-order calculation.
