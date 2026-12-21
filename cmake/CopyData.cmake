# Copies the data files of fre:ac next to the programs on Windows, where fre:ac
# is run from the output folder. Files are only copied if changed.
#
#   cmake -DSOURCE_DIR=<source folder> -DBIN_DIR=<program folder> -DPACKAGING_DIR=<folder> -P CopyData.cmake

set(icon_folders conversion freedb joblist other player select settings tools)

file(COPY "${SOURCE_DIR}/icons/freac.png" DESTINATION "${BIN_DIR}/icons")

foreach(folder IN LISTS icon_folders)
	file(COPY "${SOURCE_DIR}/icons/${folder}" DESTINATION "${BIN_DIR}/icons")
endforeach()

file(GLOB translations
	"${SOURCE_DIR}/i18n/freac/freac*.xml"
	"${SOURCE_DIR}/i18n/tips/tips*.xml"
	"${SOURCE_DIR}/i18n/updater/eupdate*.xml")

file(COPY "${SOURCE_DIR}/i18n/Readme.lang" ${translations} DESTINATION "${BIN_DIR}/lang")

file(COPY "${SOURCE_DIR}/manual" DESTINATION "${BIN_DIR}")

# Translations of the installer
file(GLOB translations "${SOURCE_DIR}/i18n/setup/setup*.xml")
file(COPY ${translations} DESTINATION "${PACKAGING_DIR}/lang")
