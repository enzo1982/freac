# Metadata lookup components

freac_add_component(metadata cddb SOURCES
	cddb/cddb.cpp
	cddb/cddbconfig.cpp
	cddb/config.cpp
	cddb/convert.cpp
	cddb/cddb/cddb.cpp
	cddb/cddb/cddbbatch.cpp
	cddb/cddb/cddbcache.cpp
	cddb/cddb/cddbinfo.cpp
	cddb/cddb/cddblocal.cpp
	cddb/cddb/cddbremote.cpp
	cddb/cddb/coverart.cpp
	cddb/dialogs/extsettings.cpp
	cddb/dialogs/manage.cpp
	cddb/dialogs/managesubmits.cpp
	shared/coverartarchive.cpp
	shared/coverartcache.cpp
	shared/coverartconfig.cpp)

freac_add_component(metadata musicbrainz SOURCES
	musicbrainz/config.cpp
	musicbrainz/musicbrainz.cpp
	musicbrainz/musicbrainz/discid.cpp
	musicbrainz/musicbrainz/network.cpp
	musicbrainz/musicbrainz/parser.cpp
	shared/coverartarchive.cpp
	shared/coverartcache.cpp
	shared/coverartconfig.cpp)
