# countbuild is a shell script without extension, so run it using sh. Failing
# to count a build does not fail the build.

get_filename_component(extension "${COUNTBUILD}" EXT)

if(extension STREQUAL ".exe")
	set(command "${COUNTBUILD}")
else()
	set(command "${SH}" "${COUNTBUILD}")
endif()

execute_process(COMMAND ${command} BuildNumber
		WORKING_DIRECTORY "${DIR}"
		RESULT_VARIABLE ignored
		OUTPUT_QUIET)
