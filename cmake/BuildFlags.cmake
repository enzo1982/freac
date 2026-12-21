# Compiler and linker flags shared by all targets.
#
# CMake 3.3 is still supported for building on macOS 10.5, so some newer
# features are not used here:
#
# - target_link_options, the LINK_FLAGS properties are used instead (3.13)
#
# RTTI is disabled through the BoCA and smooth packages if smooth was built
# without it, as classes deriving from smooth classes need the same setting.

# cmake_parse_arguments is built in since CMake 3.5.
include(CMakeParseArguments)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Programs find the libraries in the build tree using rpaths, which are removed
# on installation. Libraries installed in non-standard places keep theirs.
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)

if(APPLE)
	# Use full paths as install names, like other libraries installed to a
	# prefix. Programs in the build tree then do not need rpaths either, which
	# install_name_tool cannot remove before macOS 10.6.
	set(CMAKE_MACOSX_RPATH OFF)

	if(IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
		set(CMAKE_INSTALL_NAME_DIR "${CMAKE_INSTALL_LIBDIR}")
	else()
		set(CMAKE_INSTALL_NAME_DIR "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}")
	endif()
endif()

if(MSVC)
	# Link time code generation (CMake 3.9 and later)
	set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
else()
	include(CheckCCompilerFlag)
	check_c_compiler_flag(-fmacro-prefix-map=/from/=/to/ FREAC_HAVE_MACRO_PREFIX_MAP)

	if(NOT FREAC_EXCEPTIONS)
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-exceptions")
	endif()
endif()

if(NOT WIN32)
	set(THREADS_PREFER_PTHREAD_FLAG ON)
	find_package(Threads REQUIRED)
endif()

if(APPLE)
	set(deployment "${CMAKE_OSX_DEPLOYMENT_TARGET}")

	if(NOT deployment)
		execute_process(COMMAND sw_vers -productVersion
				OUTPUT_VARIABLE deployment OUTPUT_STRIP_TRAILING_WHITESPACE)
	endif()

	if(deployment VERSION_LESS 11)
		set(FREAC_MACOS_MARCH core2)
	else()
		set(FREAC_MACOS_MARCH haswell)
	endif()
endif()

# freac_link_flags(<target> <flag>...) adds linker flags for all configurations.
function(freac_link_flags target)
	foreach(flag IN LISTS ARGN)
		set_property(TARGET ${target} APPEND_STRING PROPERTY LINK_FLAGS " ${flag}")
	endforeach()
endfunction()

# freac_config_link_flags(<target> <configuration> <flag>...)
function(freac_config_link_flags target config)
	string(TOUPPER "${config}" config)

	foreach(flag IN LISTS ARGN)
		set_property(TARGET ${target} APPEND_STRING PROPERTY LINK_FLAGS_${config} " ${flag}")
	endforeach()
endfunction()

# freac_configure_target(<target>)
#
# Sets the flags shared by the library, the programs, the components and the
# tests. Symbols are hidden by default.
function(freac_configure_target target)
	get_target_property(type ${target} TYPE)

	target_link_libraries(${target} PRIVATE BoCA::boca)

	if(MSVC)
		target_compile_definitions(${target} PRIVATE UNICODE _UNICODE)

		# smooth defines WinMain on Windows. Unlike MinGW, MSVC does not fall back
		# to it for console programs.
		if(type STREQUAL "EXECUTABLE")
			freac_link_flags(${target} /ENTRY:WinMainCRTStartup)
		endif()

		return()
	endif()

	# CMake compiles using absolute paths. Keep them out of __FILE__, which
	# assert() would otherwise embed in the binaries.
	if(FREAC_HAVE_MACRO_PREFIX_MAP)
		target_compile_options(${target} PRIVATE "-fmacro-prefix-map=${PROJECT_SOURCE_DIR}/=")
	endif()

	target_compile_options(${target} PRIVATE -fvisibility=hidden -Wall)

	if(NOT WIN32)
		target_link_libraries(${target} PRIVATE Threads::Threads)
	endif()

	# Tune release builds for each architecture of universal binaries.
	if(APPLE)
		get_target_property(archs ${target} OSX_ARCHITECTURES)

		if(NOT archs)
			set(archs ${CMAKE_OSX_ARCHITECTURES})
		endif()

		# Options are de-duplicated, so each of these values must be unique.
		set(arch_flags)

		if("i386" IN_LIST archs)
			list(APPEND arch_flags -Xarch_i386 -march=prescott)
		endif()

		if("x86_64" IN_LIST archs)
			list(APPEND arch_flags -Xarch_x86_64 -march=${FREAC_MACOS_MARCH})
		endif()

		if("ppc" IN_LIST archs)
			list(APPEND arch_flags -Xarch_ppc -mcpu=G4)
		endif()

		if("ppc64" IN_LIST archs)
			list(APPEND arch_flags -Xarch_ppc64 -mcpu=G5)
		endif()

		foreach(flag IN LISTS arch_flags)
			target_compile_options(${target} PRIVATE "$<$<CONFIG:Release>:${flag}>")
		endforeach()
	endif()

	# Strip release builds
	if(APPLE)
		freac_config_link_flags(${target} Release -Wl,-x)
	else()
		freac_config_link_flags(${target} Release -s)
	endif()

	if(WIN32)
		freac_link_flags(${target} -Wl,--dynamicbase,--nxcompat)
	endif()
endfunction()
