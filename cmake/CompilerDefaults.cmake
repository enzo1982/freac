# Default flags for the build types. This file is read by CMake while it
# initializes each language, so the values can still be changed in the cache.
#
# Release builds are optimized for size. Debug builds define DEBUG, which
# enables additional checks. MSVC uses CMake's defaults.

if(NOT MSVC)
	foreach(lang C CXX)
		if(CMAKE_SYSTEM_NAME STREQUAL "SunOS")
			set(CMAKE_${lang}_FLAGS_RELEASE_INIT "-DNDEBUG")
		else()
			set(CMAKE_${lang}_FLAGS_RELEASE_INIT "-Os -DNDEBUG")
		endif()

		set(CMAKE_${lang}_FLAGS_DEBUG_INIT "-g -DDEBUG")
	endforeach()
endif()
