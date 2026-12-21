# Installation. Windows builds are used directly from the output folders, so
# the data files are copied there instead.
#
# Before CMake 3.13, targets can only be installed by the folder creating them,
# so the library and the programs are installed by src and the components by
# the function adding them.

if(WIN32)
	# The translations of the installer go to packaging/windows/lang in the
	# output folder.
	add_custom_target(data ALL
		COMMAND "${CMAKE_COMMAND}"
			"-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
			"-DBIN_DIR=$<TARGET_FILE_DIR:freacgui>"
			"-DPACKAGING_DIR=${FREAC_OUTPUT_DIR}/packaging/windows"
			-P "${PROJECT_SOURCE_DIR}/cmake/CopyData.cmake"
		COMMENT "Copying data files"
		VERBATIM)

	return()
endif()

set(FREAC_INSTALL_PKGDATADIR ${CMAKE_INSTALL_DATADIR}/freac)
set(FREAC_INSTALL_DOCDIR     ${CMAKE_INSTALL_DATADIR}/doc/freac)

set(file_permissions OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
set(directory_permissions OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)

# Translations
file(GLOB translations
	"${PROJECT_SOURCE_DIR}/i18n/freac/freac*.xml"
	"${PROJECT_SOURCE_DIR}/i18n/tips/tips*.xml")

install(FILES i18n/Readme.lang ${translations} DESTINATION ${FREAC_INSTALL_PKGDATADIR}/lang)

# Icons
install(FILES icons/freac.png DESTINATION ${FREAC_INSTALL_PKGDATADIR}/icons)

install(DIRECTORY icons/conversion icons/freedb icons/joblist icons/other icons/player icons/select icons/settings icons/tools
	DESTINATION ${FREAC_INSTALL_PKGDATADIR}/icons
	FILE_PERMISSIONS ${file_permissions}
	DIRECTORY_PERMISSIONS ${directory_permissions})

# Documentation
file(GLOB readmes "${PROJECT_SOURCE_DIR}/Readme*")

install(FILES ${readmes} DESTINATION ${FREAC_INSTALL_DOCDIR})

install(DIRECTORY manual
	DESTINATION ${FREAC_INSTALL_DOCDIR}
	FILE_PERMISSIONS ${file_permissions}
	DIRECTORY_PERMISSIONS ${directory_permissions})

# Desktop integration
if(NOT APPLE AND NOT FREAC_HAIKU)
	install(FILES metadata/org.freac.freac.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
	install(FILES metadata/org.freac.freac.appdata.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)

	install(FILES icons/freac-64x64.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/64x64/apps RENAME org.freac.freac.png)
	install(FILES icons/freac.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps RENAME org.freac.freac.png)
endif()

# Update the linker cache, unless installing to a staging folder
set(run_ldconfig OFF)

if(NOT APPLE AND NOT FREAC_SUNOS AND NOT FREAC_HAIKU)
	set(run_ldconfig ON)

	install(CODE [[
		if("$ENV{DESTDIR}" STREQUAL "" AND EXISTS /sbin/ldconfig)
			execute_process(COMMAND /sbin/ldconfig RESULT_VARIABLE ignored ERROR_QUIET)
		endif()
	]])
endif()

# Uninstallation
configure_file(cmake/Uninstall.cmake.in "${PROJECT_BINARY_DIR}/Uninstall.cmake" @ONLY)

add_custom_target(uninstall
	COMMAND "${CMAKE_COMMAND}" -P "${PROJECT_BINARY_DIR}/Uninstall.cmake"
	VERBATIM)
