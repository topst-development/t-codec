CMAKE_MINIMUM_REQUIRED(VERSION 2.8)

if (VPU_V3_ON)
add_subdirectory(vdec_v3)
endif()

add_subdirectory(plugin)
add_subdirectory(wrapper)

if(DEFINED WMV78DEC )
	if(${WMV78DEC} STREQUAL "enable")
        add_subdirectory(sw)
	endif()
endif()