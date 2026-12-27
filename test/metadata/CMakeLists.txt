# Tests for the metadata components, built and run by the check target.
#
# The tests compile parts of the components themselves. They load the metadata
# components from the boca folder next to them, read the reference data from a
# data folder there and create their scratch folders there as well.

set(shared "${PROJECT_SOURCE_DIR}/components/metadata/shared")
set(cddb "${PROJECT_SOURCE_DIR}/components/metadata/cddb")
set(musicbrainz "${PROJECT_SOURCE_DIR}/components/metadata/musicbrainz")

add_executable(cddb EXCLUDE_FROM_ALL
	cddb.cpp
	${shared}/coverartarchive.cpp
	${shared}/coverartcache.cpp
	${shared}/coverartconfig.cpp
	${cddb}/cddbconfig.cpp
	${cddb}/convert.cpp
	${cddb}/cddb/cddb.cpp
	${cddb}/cddb/cddbbatch.cpp
	${cddb}/cddb/cddbcache.cpp
	${cddb}/cddb/cddbinfo.cpp
	${cddb}/cddb/cddblocal.cpp
	${cddb}/cddb/cddbremote.cpp
	${cddb}/cddb/coverart.cpp)

add_executable(musicbrainz EXCLUDE_FROM_ALL
	musicbrainz.cpp
	${shared}/coverartarchive.cpp
	${shared}/coverartcache.cpp
	${shared}/coverartconfig.cpp
	${musicbrainz}/config.cpp
	${musicbrainz}/musicbrainz/discid.cpp
	${musicbrainz}/musicbrainz/network.cpp
	${musicbrainz}/musicbrainz/parser.cpp)

set(tests cddb musicbrainz)

foreach(test IN LISTS tests)
	freac_configure_target(${test})

	target_include_directories(${test} PRIVATE "${PROJECT_SOURCE_DIR}/include")
	target_link_libraries(${test} PRIVATE BoCA::boca)

	set_target_properties(${test} PROPERTIES FOLDER tests)

	if(NOT MSVC)
		set_target_properties(${test} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
	endif()

	add_custom_command(TARGET ${test} POST_BUILD
		COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:${test}>/data"
		VERBATIM)
endforeach()

# Copy the metadata components to the boca folder, one at a time before
# CMake 3.5.
get_property(components GLOBAL PROPERTY FREAC_COMPONENTS)

set(commands COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:cddb>/boca")

foreach(component IN LISTS components)
	if(component MATCHES "^freac_metadata_")
		list(APPEND commands COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"$<TARGET_FILE:${component}>" "$<TARGET_FILE_DIR:cddb>/boca")

		add_dependencies(cddb ${component})
	endif()
endforeach()

add_custom_command(TARGET cddb POST_BUILD ${commands} VERBATIM)

set(commands)

foreach(test IN LISTS tests)
	list(APPEND commands COMMAND "${CMAKE_COMMAND}"
		"-DTEST=$<TARGET_FILE:${test}>"
		"-DBOCA_DIR=$<TARGET_FILE_DIR:BoCA::boca>"
		"-DSMOOTH_DIR=$<TARGET_FILE_DIR:smooth::smooth>"
		-P "${PROJECT_SOURCE_DIR}/cmake/RunTest.cmake")
endforeach()

add_custom_target(check ${commands}
	COMMENT "Running the tests"
	VERBATIM)

add_dependencies(check ${tests})
set_target_properties(check PROPERTIES FOLDER tests)
