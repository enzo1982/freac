# Program resources

# freac_add_resources(<target> <.rc file> [<dependency>...])
#
# Adds Windows resources. windres from older binutils cannot preprocess files
# if the source path or an include path contains spaces, which rules out
# CMake's built-in rule as that passes absolute paths. So run windres in the
# folder of the .rc file instead. This also adds the dependencies on headers
# and icons, which windres cannot report.
function(freac_add_resources target rc)
	get_filename_component(rc "${rc}" ABSOLUTE)
	get_filename_component(dir "${rc}" DIRECTORY)
	get_filename_component(file "${rc}" NAME)

	set(depends "${rc}")

	foreach(dependency IN LISTS ARGN)
		get_filename_component(dependency "${dependency}" ABSOLUTE)
		list(APPEND depends "${dependency}")
	endforeach()

	if(MSVC)
		set_property(SOURCE "${rc}" APPEND PROPERTY OBJECT_DEPENDS "${depends}")
		target_sources(${target} PRIVATE "${rc}")
		return()
	endif()

	if(CMAKE_HOST_WIN32)
		separate_arguments(flags WINDOWS_COMMAND "${CMAKE_RC_FLAGS}")
	else()
		separate_arguments(flags UNIX_COMMAND "${CMAKE_RC_FLAGS}")
	endif()

	# windres defaults to x64, even in toolchains with a 32 bit gcc.
	if(FREAC_ARCH STREQUAL "x86")
		list(APPEND flags --target=pe-i386)
	elseif(FREAC_ARCH STREQUAL "x86_64")
		list(APPEND flags --target=pe-x86-64)
	endif()

	set(object "${CMAKE_CURRENT_BINARY_DIR}/${target}-resources.obj")

	add_custom_command(OUTPUT "${object}"
		COMMAND "${CMAKE_RC_COMPILER}" -O coff ${flags} "${file}" -o "${object}"
		WORKING_DIRECTORY "${dir}"
		DEPENDS ${depends}
		COMMENT "Building resources for ${target}"
		VERBATIM)

	set_source_files_properties("${object}" PROPERTIES GENERATED ON EXTERNAL_OBJECT ON)
	target_sources(${target} PRIVATE "${object}")
endfunction()

# freac_add_haiku_resources(<target> <.rdef file>)
#
# Compiles Haiku resource definitions and adds them to the program after
# linking it.
function(freac_add_haiku_resources target rdef)
	get_filename_component(rdef "${rdef}" ABSOLUTE)
	get_filename_component(name "${rdef}" NAME_WE)

	find_program(FREAC_HAIKU_RC rc)
	find_program(FREAC_HAIKU_XRES xres)
	mark_as_advanced(FREAC_HAIKU_RC FREAC_HAIKU_XRES)

	if(NOT FREAC_HAIKU_RC OR NOT FREAC_HAIKU_XRES)
		message(FATAL_ERROR "The Haiku resource tools rc and xres were not found.")
	endif()

	set(rsrc "${CMAKE_CURRENT_BINARY_DIR}/${name}.rsrc")

	add_custom_command(OUTPUT "${rsrc}"
		COMMAND "${FREAC_HAIKU_RC}" -o "${rsrc}" "${rdef}"
		DEPENDS "${rdef}"
		COMMENT "Compiling resources for ${target}"
		VERBATIM)

	add_custom_target(${target}-resources DEPENDS "${rsrc}")
	add_dependencies(${target} ${target}-resources)

	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND "${FREAC_HAIKU_XRES}" -o "$<TARGET_FILE:${target}>" "${rsrc}"
		VERBATIM)
endfunction()
