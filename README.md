# cubiomes-cuda

Source and license details are in [NOTICE.md](NOTICE.md).

A C++17 CUDA backend for selected cubiomes scans. The host library builds with
CMake and a GNU-compatible compiler. It loads the NVIDIA driver on the first
supported request on 64-bit Windows or Linux. Applications can use it without Qt.

## Standalone build

```sh
git clone --recurse-submodules https://github.com/meownifold/cubiomes-cuda.git
cd cubiomes-cuda
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/cuda_tile --cpu
```

On Windows use MinGW-w64 and run `build\cuda_tile.exe`. To use a separate
checkout of the pinned cubiomes source, pass `-DCUBIOMES_ROOT=/path/to/cubiomes`
at configure time. Use C++17 in callers that include the pinned cubiomes headers.

To generate the driver module, put `nvcc` on PATH and configure with
`-DCUBIOMES_CUDA_BUILD_PTX=ON`. Set `CUBIOMES_CUDA_PTX_ARCH` to a virtual
architecture supported by the toolkit and GPU (default `compute_75`).
The build places `viewer-scan.ptx` beside the example. Run
`./build/cuda_tile --require-gpu` for a 128 × 128 block comparison of the queued
GPU result with cubiomes CPU. A driver, module loading or parity failure gives
a nonzero exit code. Running `cuda_tile` with no arguments allows CPU fallback.

## Use in an application

Use `add_subdirectory` and link the `cubiomes_cuda` target. If the parent
project already defines `cubiomes_static`, the backend links that target.
Place the matching PTX beside the application executable. The driver first
tries an architecture-specific `viewer-scan-smNN.cubin` when present, then PTX.
The [example](examples/tile.cpp) sets up a cubiomes generator, requests CUDA,
checks whether the tile ran on the GPU and handles fallback.

| Entry point | Supported workloads |
| --- | --- |
| `cudaOverworldBiomeTile` | Single-layer rectangular maps in the modern Overworld (1.18+), scales 1 and 4, starting at 4,096 output cells. |
| `cudaOverworldSurfaceTile` | Block biomes at the estimated surface height used by Cubiomes Viewer; optionally returns each block's height. |
| `cudaOverworldBiomeMinima` | Smallest centered square side per biome, using a caller-supplied center. |
| `cudaMayContainBiomes`, `cudaCheckBiomeFilter` | Batch prefiltering and evaluation of supported Overworld biome filters. |
| `cudaStructureOffsets`, `cudaStructureSeedMask` | Candidate positions or seed masks for supported structure placement algorithms. Check `cudaSupportsStructure` before dispatch. |
| `cudaEndBiomeTile` | Single-layer End tiles from 1.9 onwards at scales 4 and 16, within the supported tile size and coordinate range. |

The [Overworld and structure API](src/viewercuda.h) and [End API](src/cuda_biomes.h)
return `false` when the caller must use its CPU path. A batch is synchronous;
concurrent calls share a serialized CUDA context. GPU classification uses the
built-in biome tables selected by the generator's Minecraft version. Applications
using external biome tables or custom profile rules must evaluate those on their
profile-aware CPU backend.

Overworld scans support original precision (`Exact`), approximate FP32
(`Mixed`), immediate FP64 boundary refinement (`Checked`) and queued FP64
refinement (`Queued`). Queued mode refines fixed-height columns in one GPU batch.
Surface scans resolve uncertain heights before collecting the second batch for
uncertain biome boundaries. cubiomes CPU is the reference for exact and
boundary-checked modes.

## License

This backend was extracted from Cubiomes Viewer and retains its GPLv3 license.
The cubiomes dependency retains its own MIT license.
