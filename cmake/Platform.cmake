# Detection of the target system and architecture.

include(CheckCSourceCompiles)

if(CMAKE_SYSTEM_NAME MATCHES "^(MSYS|CYGWIN)")
	message(FATAL_ERROR
		"fre:ac needs a native Windows CMake to build with MinGW. "
		"The MSYS and Cygwin versions of CMake target the POSIX emulation layer.")
endif()

foreach(system Linux FreeBSD OpenBSD NetBSD SunOS Haiku GNU)
	string(TOUPPER ${system} name)

	if(CMAKE_SYSTEM_NAME STREQUAL system)
		set(FREAC_${name} ON)
	else()
		set(FREAC_${name} OFF)
	endif()
endforeach()

# The architecture must be found by really compiling something. Neither the
# host processor, 'gcc -dumpmachine' nor 'gcc -E' can be trusted: multilib
# toolchains that default to 32 bit through their specs report x86_64 for all.
function(freac_detect_arch result)
	if(MSVC)
		set(id "${CMAKE_C_COMPILER_ARCHITECTURE_ID}")

		if(NOT id)
			set(id "${MSVC_C_ARCHITECTURE_ID}") # before CMake 3.10
		endif()

		if(id STREQUAL "x64")
			set(arch x86_64)
		elseif(id STREQUAL "X86")
			set(arch x86)
		elseif(id STREQUAL "ARM64EC")
			set(arch arm64ec)
		elseif(id MATCHES "^ARM64")
			set(arch arm64)
		elseif(id MATCHES "^ARM")
			set(arch arm)
		else()
			message(FATAL_ERROR "Unsupported MSVC architecture '${id}'")
		endif()

		set(${result} ${arch} PARENT_SCOPE)
		return()
	endif()

	if(APPLE AND CMAKE_OSX_ARCHITECTURES)
		set(archs)

		foreach(arch IN LISTS CMAKE_OSX_ARCHITECTURES)
			if(arch STREQUAL "i386")
				set(arch x86)
			endif()

			list(APPEND archs ${arch})
		endforeach()
		set(${result} "${archs}" PARENT_SCOPE)
		return()
	endif()

	set(x86_64_test  "defined __x86_64__")
	set(x86_test     "defined __i386__")
	set(arm64_test   "defined __aarch64__")
	set(arm_test     "defined __arm__")
	set(mips_test    "defined __mips__")
	set(ppc64_test   "defined __powerpc64__")
	set(ppc_test     "defined __powerpc__ && !defined __powerpc64__")
	set(riscv64_test "defined __riscv && __riscv_xlen == 64")

	set(CMAKE_REQUIRED_QUIET ON)

	foreach(arch x86_64 x86 arm64 arm mips ppc64 ppc riscv64)
		check_c_source_compiles("
			#if !(${${arch}_test})
			#error other architecture
			#endif
			int main(void) { return 0; }" FREAC_ARCH_IS_${arch})

		if(FREAC_ARCH_IS_${arch})
			set(${result} ${arch} PARENT_SCOPE)
			return()
		endif()
	endforeach()

	set(${result} other PARENT_SCOPE)
endfunction()

if(NOT FREAC_ARCH)
	freac_detect_arch(FREAC_ARCH)
	set(FREAC_ARCH "${FREAC_ARCH}" CACHE INTERNAL "Target architecture")
endif()

message(STATUS "Building fre:ac for ${CMAKE_SYSTEM_NAME} (${FREAC_ARCH})")
