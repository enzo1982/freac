# Defaults which need to be known before the compilers are initialized.

# On macOS, prefer gcc and g++ from the PATH. With Xcode 3, CMake would pick cc
# and c++ from /Developer/usr/bin, which are GCC 4.0 and do not know the
# optimizations for universal binaries. gcc and g++ are GCC 4.2 there and clang
# on current versions of macOS.
if(CMAKE_HOST_APPLE AND NOT CMAKE_TOOLCHAIN_FILE)
	if(NOT CMAKE_C_COMPILER AND "$ENV{CC}" STREQUAL "")
		find_program(FREAC_DEFAULT_CC NAMES gcc PATHS ENV PATH NO_DEFAULT_PATH)
		mark_as_advanced(FREAC_DEFAULT_CC)

		if(FREAC_DEFAULT_CC)
			set(CMAKE_C_COMPILER "${FREAC_DEFAULT_CC}")
		endif()
	endif()

	if(NOT CMAKE_CXX_COMPILER AND "$ENV{CXX}" STREQUAL "")
		find_program(FREAC_DEFAULT_CXX NAMES g++ PATHS ENV PATH NO_DEFAULT_PATH)
		mark_as_advanced(FREAC_DEFAULT_CXX)

		if(FREAC_DEFAULT_CXX)
			set(CMAKE_CXX_COMPILER "${FREAC_DEFAULT_CXX}")
		endif()
	endif()
endif()
