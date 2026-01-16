CMAKE_MINIMUM_REQUIRED(VERSION 2.8)

add_subdirectory(interface)
add_subdirectory(audio)

if (VPU_LEGACY_ON)
add_subdirectory(video)
endif()