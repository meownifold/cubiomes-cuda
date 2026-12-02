#include "viewercuda.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

int main(int argc, char **argv)
{
    bool cpuOnly = argc == 2 && std::strcmp(argv[1], "--cpu") == 0;
    bool requireGpu = argc == 2 && std::strcmp(argv[1], "--require-gpu") == 0;
    if (argc > 1 && !cpuOnly && !requireGpu) {
        std::fprintf(stderr, "Usage: cuda_tile [--cpu | --require-gpu]\n");
        return 1;
    }
    Generator g;
    setupGenerator(&g, MC_26_3, 0);
    applySeed(&g, DIM_OVERWORLD, 3);
    Range r{1, -128, -128, 128, 128, 63, 1};
    const auto size = getMinCacheSize(&g, r.scale, r.sx, r.sy, r.sz);
    std::vector<int> ids(size);
    setViewerCudaEnabled(!cpuOnly);
    bool gpu = cudaOverworldBiomeTile(g, r, ids.data(), ClimatePrecision::Queued);
    if (requireGpu && !gpu) {
        std::fprintf(stderr, "GPU tile unavailable (%s).\n", viewerCudaStatus());
        return 2;
    }
    if (gpu) {
        std::vector<int> reference(size);
        if (genBiomes(&g, reference.data(), r) ||
            !std::equal(ids.begin(), ids.begin() + r.sx*r.sz, reference.begin())) {
            std::fprintf(stderr, "GPU and cubiomes CPU tile differ.\n");
            return 3;
        }
    } else if (genBiomes(&g, ids.data(), r)) {
        return 4;
    }
    std::printf("seed=3 y=63 cells=%d backend=%s first_biome=%d\n",
                r.sx*r.sz, gpu ? "cuda" : "cpu", ids.front());
    return 0;
}
