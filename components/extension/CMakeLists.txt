# Extensions

freac_add_component(extension accuraterip SOURCES
	accuraterip/accuraterip.cpp
	accuraterip/configdialog.cpp)

freac_add_component(extension cddb SOURCES
	cddb/cddb.cpp)

freac_add_component(extension donate DATA donate/freac.extension.donate SOURCES
	donate/dialog.cpp
	donate/donate.cpp
	donate/methods/bitcoin.cpp
	donate/methods/donorbox.cpp
	donate/methods/ethereum.cpp
	donate/methods/method.cpp
	donate/methods/paypal.cpp
	donate/methods/sepa.cpp)

freac_add_component(extension langnotify DATA langnotify/freac.extension.langnotify SOURCES
	langnotify/dialog.cpp
	langnotify/langnotify.cpp)

freac_add_component(extension notifier DATA notifier/freac.extension.notifier SOURCES
	notifier/config.cpp
	notifier/notifier.cpp
	notifier/player.cpp)

freac_add_component(extension protocols SOURCES
	protocols/config.cpp
	protocols/layer.cpp
	protocols/protocols.cpp
	protocols/systeminfo.cpp
	protocols/writer.cpp)

freac_add_component(extension tagedit SOURCES
	tagedit/config.cpp
	tagedit/layer.cpp
	tagedit/tagedit.cpp
	tagedit/tagspec.cpp
	tagedit/utilities.cpp
	tagedit/chooser/chooser.cpp
	tagedit/chooser/chooser_albums.cpp
	tagedit/chooser/chooser_files.cpp
	tagedit/chooser/chooser_files_tree.cpp
	tagedit/chooser/chooser_files_utilities.cpp
	tagedit/chooser/chooser_tracks.cpp
	tagedit/editor/editor.cpp
	tagedit/editor/editor_advanced.cpp
	tagedit/editor/editor_advanced_number.cpp
	tagedit/editor/editor_advanced_text.cpp
	tagedit/editor/editor_basic.cpp
	tagedit/editor/editor_basic_albumart.cpp
	tagedit/editor/editor_details.cpp
	tagedit/editor/editor_lyrics.cpp
	tagedit/editor/editor_publisher.cpp
	tagedit/editor/editor_rating.cpp
	tagedit/editor/multivalueeditbox.cpp
	tagedit/editor/valuelist.cpp)

# The YouTube extension uses the smooth-js JavaScript library. It is not part of
# the smooth package, so look for it next to the smooth library.
if(FREAC_YOUTUBE)
	set(hints)
	get_target_property(configs smooth::smooth IMPORTED_CONFIGURATIONS)

	foreach(config IN LISTS configs)
		foreach(property IMPORTED_IMPLIB_${config} IMPORTED_LOCATION_${config})
			get_target_property(file smooth::smooth ${property})

			if(file)
				get_filename_component(dir "${file}" DIRECTORY)
				list(APPEND hints "${dir}")
			endif()
		endforeach()
	endforeach()

	find_library(FREAC_SMOOTH_JS_LIBRARY NAMES smooth-js-${smooth_VERSION_MAJOR}.${smooth_VERSION_MINOR} smooth-js HINTS ${hints})
	mark_as_advanced(FREAC_SMOOTH_JS_LIBRARY)

	if(NOT FREAC_SMOOTH_JS_LIBRARY)
		message(FATAL_ERROR "The smooth-js library was not found. Build smooth with SMOOTH_BUILD_V8 or set FREAC_YOUTUBE to OFF.")
	endif()

	freac_add_component(extension youtube DATA youtube/freac.extension.youtube SOURCES
		youtube/config.cpp
		youtube/converter.cpp
		youtube/layer.cpp
		youtube/scriptutilities.cpp
		youtube/video.cpp
		youtube/videolist.cpp
		youtube/videolistentry.cpp
		youtube/videosite.cpp
		youtube/youtube.cpp)

	target_compile_definitions(freac_extension_youtube PRIVATE V8_USE_UNSAFE_HANDLES)
	target_link_libraries(freac_extension_youtube PRIVATE "${FREAC_SMOOTH_JS_LIBRARY}")

	# V8 does not support PowerPC Macs.
	if(APPLE AND CMAKE_OSX_ARCHITECTURES)
		set(archs ${CMAKE_OSX_ARCHITECTURES})
		list(REMOVE_ITEM archs ppc ppc64)
		set_target_properties(freac_extension_youtube PROPERTIES OSX_ARCHITECTURES "${archs}")
	endif()
endif()
