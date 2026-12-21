# User options and the defaults for each platform.

include(CMakeDependentOption)

option(FREAC_EXCEPTIONS       "Keep C++ exceptions enabled" OFF)
option(FREAC_YOUTUBE          "Build the YouTube video download extension (needs smooth-js)" OFF)
option(FREAC_VIDEO_DOWNLOADER "Build the vi:ldr video downloader edition instead of fre:ac" OFF)

# Drive change notifications on Linux use libudev, which is loaded at runtime.
# Sandboxed builds without access to udev, like the Flatpak, turn this off.
cmake_dependent_option(FREAC_UDEV "Watch for drive changes using libudev" ON "FREAC_LINUX" OFF)

if(CMAKE_CONFIGURATION_TYPES)
	set(FREAC_CONFIGS ${CMAKE_CONFIGURATION_TYPES})
else()
	set(FREAC_CONFIGS ${CMAKE_BUILD_TYPE})
endif()

# Output folders
#
# MinGW and Unix builds create bin for the programs, the Windows DLL and the
# components in bin/boca, and lib for the library. Visual C++ builds create
# [<platform>/]<configuration>, with the components in a boca folder there.
set(FREAC_OUTPUT_DIR "${PROJECT_BINARY_DIR}" CACHE PATH "Folder to create the output folders in")

if(MSVC)
	if(FREAC_ARCH STREQUAL "x86")
		set(dir "${FREAC_OUTPUT_DIR}")
	elseif(FREAC_ARCH STREQUAL "x86_64")
		set(dir "${FREAC_OUTPUT_DIR}/x64")
	else()
		string(TOUPPER ${FREAC_ARCH} platform)
		set(dir "${FREAC_OUTPUT_DIR}/${platform}")
	endif()

	set(FREAC_BINDIR "${dir}")
	set(FREAC_LIBDIR "${dir}")
else()
	set(FREAC_BINDIR "${FREAC_OUTPUT_DIR}/bin")
	set(FREAC_LIBDIR "${FREAC_OUTPUT_DIR}/lib")
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${FREAC_BINDIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${FREAC_LIBDIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${FREAC_LIBDIR}")

# Not using $<CONFIG> for this, which needs CMake 3.4
if(MSVC)
	foreach(config IN LISTS FREAC_CONFIGS)
		string(TOUPPER "${config}" name)

		foreach(type RUNTIME LIBRARY ARCHIVE)
			set(CMAKE_${type}_OUTPUT_DIRECTORY_${name} "${dir}/${config}")
		endforeach()
	endforeach()
endif()

# Install folders. Components are installed to <libdir>/freac, the translations
# and icons to <datadir>/freac and the documentation to <datadir>/doc/freac.
set(default_datadir share)

if(FREAC_HAIKU)
	set(default_datadir data)

	if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
		set(CMAKE_INSTALL_PREFIX /system/non-packaged CACHE PATH "Install prefix" FORCE)
	endif()
endif()

# GNUInstallDirs is not used, as it picks lib64 on some systems.
set(CMAKE_INSTALL_BINDIR  bin                CACHE STRING "Folder for programs")
set(CMAKE_INSTALL_LIBDIR  lib                CACHE STRING "Folder for libraries")
set(CMAKE_INSTALL_DATADIR ${default_datadir} CACHE STRING "Folder for data files")
