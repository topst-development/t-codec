CMAKE_MINIMUM_REQUIRED(VERSION 2.8)

if (VPU_LEGACY_ON)
add_subdirectory(plugin)
endif()

if (VPU_V3_ON)
add_subdirectory(venc_v3)
endif()

add_subdirectory(wrapper)