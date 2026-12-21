# Code signing, for MinGW builds. The build counter is in src/CMakeLists.txt,
# as post-build steps can only be added in the folder creating the target.

if(NOT WIN32 OR MSVC)
	return()
endif()

set(targets freac freacgui freaccmd)
get_property(components GLOBAL PROPERTY FREAC_COMPONENTS)
list(APPEND targets ${components})

set(files)

foreach(target IN LISTS targets)
	list(APPEND files "$<TARGET_FILE:${target}>")
endforeach()

add_custom_target(codesign
	COMMAND signtool sign -fd sha1 -tr http://timestamp.digicert.com -td sha1 ${files}
	COMMAND signtool sign -fd sha256 -tr http://timestamp.digicert.com -td sha256 -as ${files}
	VERBATIM)

add_dependencies(codesign ${targets})
