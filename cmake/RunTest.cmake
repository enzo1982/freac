# Runs a test program. Windows finds the DLLs of BoCA and smooth in the PATH.
#
#   cmake -DTEST=<program> -DBOCA_DIR=<folder> -DSMOOTH_DIR=<folder> -P RunTest.cmake

if(CMAKE_HOST_WIN32)
	set(ENV{PATH} "${BOCA_DIR};${SMOOTH_DIR};$ENV{PATH}")
endif()

execute_process(COMMAND "${TEST}" RESULT_VARIABLE result)

if(NOT result EQUAL 0)
	get_filename_component(name "${TEST}" NAME)
	message(FATAL_ERROR "${name} failed")
endif()
