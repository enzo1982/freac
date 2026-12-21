# The fre:ac library and the programs freac and freaccmd.
#
# On Windows, the programs load freac.dll at runtime after adding the boca
# folder to the DLL search path, so they only link to smooth. The BoCA DLL is
# in that folder too.

set(sources
	config.cpp
	dllinterfaces.cpp
	freac.cpp
	joblist.cpp
	player.cpp
	progress.cpp
	startconsole.cpp
	startgui.cpp
	utilities.cpp

	dialogs/adddirectory.cpp
	dialogs/addpattern.cpp
	dialogs/charset.cpp
	dialogs/error.cpp
	dialogs/format.cpp
	dialogs/overwrite.cpp
	dialogs/splitter.cpp

	dialogs/config/config.cpp
	dialogs/config/config_albumart.cpp
	dialogs/config/config_cuesheets.cpp
	dialogs/config/config_dsp.cpp
	dialogs/config/config_encoders.cpp
	dialogs/config/config_files.cpp
	dialogs/config/config_interface.cpp
	dialogs/config/config_language.cpp
	dialogs/config/config_metadata.cpp
	dialogs/config/config_playlists.cpp
	dialogs/config/config_resources.cpp
	dialogs/config/config_tagfields.cpp
	dialogs/config/config_tagformats.cpp
	dialogs/config/config_verification.cpp
	dialogs/config/configcomponent.cpp
	dialogs/config/configentry.cpp

	dialogs/metadata/managequeries.cpp
	dialogs/metadata/multimatch.cpp
	dialogs/metadata/query.cpp
	dialogs/metadata/submit.cpp

	engine/component.cpp
	engine/converter.cpp
	engine/decoder.cpp
	engine/encoder.cpp
	engine/locking.cpp
	engine/processor.cpp
	engine/verifier.cpp
	engine/worker.cpp
	engine/worker_singlefile.cpp

	gui/edit_folder.cpp
	gui/layer_tooltip.cpp
	gui/main_joblist.cpp
	gui/main_threads.cpp
	gui/playback.cpp

	jobs/job.cpp
	jobs/jobmanager.cpp
	jobs/engine/convert.cpp
	jobs/joblist/addfiles.cpp
	jobs/joblist/addfolders.cpp
	jobs/joblist/addtracks.cpp
	jobs/joblist/removeall.cpp
	jobs/joblist/removedisc.cpp
	jobs/other/checkforupdates.cpp

	metadata/freedbdiscid.cpp
	metadata/metadatalookup.cpp
	metadata/metadataqueue.cpp)

# Platform support for releasing Objective-C objects and drive notifications
if(APPLE)
	list(APPEND sources support/autorelease_osx.mm support/notification_osx.mm)
elseif(WIN32)
	list(APPEND sources support/autorelease_none.cpp support/notification_win32.cpp)
elseif(FREAC_UDEV)
	list(APPEND sources support/autorelease_none.cpp support/notification_udev.cpp)
else()
	list(APPEND sources support/autorelease_none.cpp support/notification_none.cpp)
endif()

if(MSVC)
	# For browsing in the IDE
	file(GLOB_RECURSE headers "${PROJECT_SOURCE_DIR}/include/*.h")
	list(APPEND sources ${headers})
endif()

set(include_dir "${PROJECT_SOURCE_DIR}/include")

### Library ###

add_library(freac SHARED ${sources})
freac_configure_target(freac)

target_include_directories(freac PRIVATE "${include_dir}")
target_link_libraries(freac PRIVATE BoCA::boca)

if(MSVC)
	# Show the folder structure in the IDE (CMake 3.8 and later)
	if(NOT CMAKE_VERSION VERSION_LESS 3.8)
		set(files ${sources})
		list(REMOVE_ITEM files ${headers})

		source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Source Files" FILES ${files})
		source_group(TREE "${include_dir}" PREFIX "Header Files" FILES ${headers})
	endif()

	# The GUI program is named freac.exe and would use the same file name.
	set_target_properties(freac PROPERTIES PDB_NAME freac.dll)
endif()

# libudev is loaded at runtime, only its header is needed.
if(FREAC_UDEV)
	find_path(FREAC_LIBUDEV_INCLUDE_DIR libudev.h)
	mark_as_advanced(FREAC_LIBUDEV_INCLUDE_DIR)

	if(NOT FREAC_LIBUDEV_INCLUDE_DIR)
		message(FATAL_ERROR "libudev.h was not found. Install the libudev development package or set FREAC_UDEV to OFF.")
	endif()

	target_include_directories(freac PRIVATE "${FREAC_LIBUDEV_INCLUDE_DIR}")
endif()

if(WIN32)
	target_link_libraries(freac PRIVATE ws2_32)
elseif(APPLE)
	target_link_libraries(freac PRIVATE "-framework Cocoa" "-framework IOKit")
endif()

if(FREAC_VIDEO_DOWNLOADER)
	target_compile_definitions(freac PRIVATE BUILD_VIDEO_DOWNLOADER)
endif()

# Optimized builds show the date of the build in the version string. It is
# taken when configuring, so it is only used by builds of a single type.
if(CMAKE_BUILD_TYPE MATCHES "^(Release|RelWithDebInfo|MinSizeRel)$")
	string(TIMESTAMP date "%Y%m%d")
	set_property(SOURCE freac.cpp APPEND PROPERTY COMPILE_DEFINITIONS "FREAC_DATE=\"${date}\"")
endif()

# File names:
#
#   MSVC:    freac.dll, freac.lib
#   MinGW:   freac.dll, libfreac.a
#   macOS:   libfreac-1.1.0.dylib
#   others:  libfreac-1.1.so.0
set_target_properties(freac PROPERTIES DEFINE_SYMBOL "")

if(WIN32)
	set_target_properties(freac PROPERTIES PREFIX "")

	if(NOT MSVC)
		set_target_properties(freac PROPERTIES IMPORT_PREFIX "lib" IMPORT_SUFFIX ".a")
	endif()
else()
	set_target_properties(freac PROPERTIES
		OUTPUT_NAME freac-${FREAC_VERSION}
		VERSION     ${FREAC_REVISION}
		SOVERSION   ${FREAC_REVISION})

	install(TARGETS freac LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()

# Count release builds of MinGW and Unix builds in the BuildNumber file if
# countbuild is available.
#
# This needs a makefile generator. Post-build steps of Ninja run through a
# nested cmd.exe, which is not in the PATH of the fre:ac CDKs.
if(CMAKE_GENERATOR MATCHES "(MSYS|Unix|MinGW) Makefiles" AND CMAKE_BUILD_TYPE STREQUAL "Release")
	find_program(FREAC_COUNTBUILD countbuild)
	find_program(FREAC_SH sh)
	mark_as_advanced(FREAC_COUNTBUILD FREAC_SH)

	if(FREAC_COUNTBUILD AND FREAC_SH)
		add_custom_command(TARGET freac POST_BUILD
			COMMAND "${CMAKE_COMMAND}"
				"-DSH=${FREAC_SH}"
				"-DCOUNTBUILD=${FREAC_COUNTBUILD}"
				"-DDIR=${PROJECT_SOURCE_DIR}"
				-P "${PROJECT_SOURCE_DIR}/cmake/CountBuild.cmake"
			VERBATIM)
	endif()
endif()

### Programs ###

add_executable(freacgui WIN32 loader/gui.cpp)
add_executable(freaccmd loader/console.cpp)

foreach(target freacgui freaccmd)
	freac_configure_target(${target})

	target_include_directories(${target} PRIVATE "${include_dir}")

	if(WIN32)
		target_link_libraries(${target} PRIVATE smooth::smooth)

		if(FREAC_VIDEO_DOWNLOADER)
			freac_add_resources(${target} "${PROJECT_SOURCE_DIR}/resources/resources_vd.rc"
				"${include_dir}/resources.h" "${PROJECT_SOURCE_DIR}/icons/freac.ico")
		else()
			freac_add_resources(${target} "${PROJECT_SOURCE_DIR}/resources/resources.rc"
				"${include_dir}/resources.h" "${PROJECT_SOURCE_DIR}/icons/freac.ico")
		endif()
	else()
		target_link_libraries(${target} PRIVATE freac BoCA::boca)

		install(TARGETS ${target} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
	endif()

	if(FREAC_VIDEO_DOWNLOADER)
		target_compile_definitions(${target} PRIVATE BUILD_VIDEO_DOWNLOADER)
	endif()
endforeach()

set_target_properties(freacgui PROPERTIES OUTPUT_NAME freac)

# The programs load the library at runtime on Windows. Build it with them.
if(WIN32)
	add_dependencies(freacgui freac)
	add_dependencies(freaccmd freac)
endif()

if(FREAC_HAIKU)
	freac_add_haiku_resources(freacgui "${PROJECT_SOURCE_DIR}/resources/resources.rdef")
endif()

# Kept from the previous build system, which linked these on OpenBSD.
if(FREAC_OPENBSD)
	foreach(lib ogg vorbis vorbisfile)
		find_library(FREAC_LIB_${lib} ${lib})
		mark_as_advanced(FREAC_LIB_${lib})

		if(FREAC_LIB_${lib})
			target_link_libraries(freacgui PRIVATE "${FREAC_LIB_${lib}}")
			target_link_libraries(freaccmd PRIVATE "${FREAC_LIB_${lib}}")
		endif()
	endforeach()
endif()

# Start the GUI when debugging in Visual Studio (CMake 3.6 and later)
set_property(DIRECTORY "${PROJECT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT freacgui)
