cmake_minimum_required(VERSION 3.18)
project(cubiomes_cuda LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CUBIOMES_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/cubiomes" CACHE PATH "Directory containing cubiomes generator.h")
if(NOT EXISTS "${CUBIOMES_ROOT}/tables/btree263.h")
    message(FATAL_ERROR "Initialize the cubiomes submodule or set CUBIOMES_ROOT to the pinned 26.3 source tree.")
endif()

if(TARGET cubiomes_static)
    set(cpu_target cubiomes_static)
else()
    # Include the generator and structure routines used by the backend. The host
    # may already supply cubiomes_static when consuming this project as a subdirectory.
    set(cpu_sources biomenoise.c biomes.c carver.c finders.c generator.c layers.c
        noise.c quadbase.c terrainnoise.c util.c xradv.c features/abandoned_camp.c
        features/end_city.c features/fortress.c features/stronghold.c)
    list(TRANSFORM cpu_sources PREPEND "${CUBIOMES_ROOT}/")
    add_library(cubiomes_cuda_cpu STATIC ${cpu_sources})
    target_compile_features(cubiomes_cuda_cpu PRIVATE c_std_11)
    target_compile_options(cubiomes_cuda_cpu PRIVATE -fwrapv)
    set(cpu_target cubiomes_cuda_cpu)
endif()

find_package(Threads REQUIRED)
add_library(cubiomes_cuda STATIC src/viewercuda.cpp src/cuda_biometree.cpp src/cuda_biomes.cpp)
target_compile_features(cubiomes_cuda PUBLIC cxx_std_17)
target_compile_options(cubiomes_cuda PRIVATE -fwrapv)
target_include_directories(cubiomes_cuda PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CUBIOMES_ROOT}")
target_link_libraries(cubiomes_cuda PUBLIC ${cpu_target} PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX)
    target_link_libraries(cubiomes_cuda PUBLIC m)
endif()

option(CUBIOMES_CUDA_BUILD_PTX "Use nvcc to build the CUDA driver module" OFF)
set(CUBIOMES_CUDA_PTX_ARCH "compute_75" CACHE STRING "Virtual architecture passed to nvcc")
if(CUBIOMES_CUDA_BUILD_PTX)
    find_program(CUBIOMES_CUDA_NVCC nvcc REQUIRED)
    set(kernel "${CMAKE_CURRENT_SOURCE_DIR}/src/viewer_scan.cu")
    file(GLOB kernel_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cuh")
    set(ptx "${CMAKE_CURRENT_BINARY_DIR}/kernels/viewer-scan.ptx")
    add_custom_command(OUTPUT "${ptx}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/kernels"
        COMMAND "${CUBIOMES_CUDA_NVCC}" --ptx --std=c++14 --fmad=false
                "--gpu-architecture=${CUBIOMES_CUDA_PTX_ARCH}" "${kernel}" -o "${ptx}"
        DEPENDS "${kernel}" ${kernel_headers} VERBATIM)
    add_custom_target(cubiomes_cuda_ptx ALL DEPENDS "${ptx}")
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    add_executable(cuda_tile examples/tile.cpp)
    target_link_libraries(cuda_tile PRIVATE cubiomes_cuda)
    if(CUBIOMES_CUDA_BUILD_PTX)
        add_custom_target(cuda_tile_module ALL
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ptx}" "$<TARGET_FILE_DIR:cuda_tile>/viewer-scan.ptx"
            DEPENDS cubiomes_cuda_ptx cuda_tile VERBATIM)
    endif()
    include(CTest)
    if(BUILD_TESTING)
        add_test(NAME cuda_tile_cpu COMMAND cuda_tile --cpu)
        add_executable(cuda_scan_math tests/cuda_scan_math.cpp)
        target_link_libraries(cuda_scan_math PRIVATE cubiomes_cuda)
        add_test(NAME cuda_scan_math COMMAND cuda_scan_math)
        add_executable(cuda_end_math tests/cuda_end_biomes.cpp src/cuda_biomes.cpp)
        target_include_directories(cuda_end_math PRIVATE src "${CUBIOMES_ROOT}")
        target_link_libraries(cuda_end_math PRIVATE ${cpu_target})
        add_test(NAME cuda_end_math COMMAND cuda_end_math)
    endif()
endif()
