# Functions for building components

# freac_add_component(<type> <name> [DATA <folder>] SOURCES <source>...)
#
# Adds the component freac_<type>_<name>.1.0, which is also the target name
# without the version. macOS builds create dynamic libraries rather than
# bundles, as BoCA looks for .dylib files.
#
# DATA names a folder with files used by the component, which is copied next
# to it on Windows and installed with it on other systems.
#
# Components are created in bin/boca and installed to <libdir>/freac.
function(freac_add_component type name)
	cmake_parse_arguments(arg "" "DATA" "SOURCES" ${ARGN})

	set(target freac_${type}_${name})

	if(APPLE)
		add_library(${target} SHARED ${arg_SOURCES})
	else()
		add_library(${target} MODULE ${arg_SOURCES})
	endif()

	freac_configure_target(${target})

	target_compile_definitions(${target} PRIVATE BOCA_COMPONENT_BUILD)
	target_link_libraries(${target} PRIVATE BoCA::boca)

	set_target_properties(${target} PROPERTIES
		PREFIX                   ""
		DEFINE_SYMBOL            ""
		OUTPUT_NAME              ${target}.${FREAC_BOCA_VERSION}
		LIBRARY_OUTPUT_DIRECTORY "${FREAC_BINDIR}/boca"
		FOLDER                   components/${type})

	if(MSVC)
		foreach(config IN LISTS FREAC_CONFIGS)
			string(TOUPPER "${config}" upper)
			set_target_properties(${target} PROPERTIES LIBRARY_OUTPUT_DIRECTORY_${upper} "${FREAC_BINDIR}/${config}/boca")
		endforeach()
	endif()

	if(APPLE)
		set_target_properties(${target} PROPERTIES INSTALL_NAME_DIR "${CMAKE_INSTALL_NAME_DIR}/freac")
	endif()

	if(arg_DATA)
		get_filename_component(data "${arg_DATA}" ABSOLUTE)
		get_filename_component(data_name "${arg_DATA}" NAME)

		if(WIN32)
			add_custom_command(TARGET ${target} POST_BUILD
				COMMAND "${CMAKE_COMMAND}" -E copy_directory "${data}" "$<TARGET_FILE_DIR:${target}>/${data_name}"
				VERBATIM)
		else()
			install(DIRECTORY "${data}" DESTINATION ${CMAKE_INSTALL_LIBDIR}/freac
				FILE_PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
				DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
		endif()
	endif()

	# Install from the folder creating the target, as needed before CMake 3.13.
	if(NOT WIN32)
		install(TARGETS ${target} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/freac)
	endif()

	set_property(GLOBAL APPEND PROPERTY FREAC_COMPONENTS ${target})
endfunction()
