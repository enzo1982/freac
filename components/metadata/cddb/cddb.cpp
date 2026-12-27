 /* fre:ac - free audio converter
  * Copyright (C) 2026 Shen-Ta Hsieh
  *
  * This program is free software; you can redistribute it and/or
  * modify it under the terms of the GNU General Public License as
  * published by the Free Software Foundation, either version 2 of
  * the License, or (at your option) any later version.
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#include <smooth.h>
#include <smooth/dll.h>

#include "cddb.h"
#include "config.h"
#include "cddbconfig.h"
#include "convert.h"

#include "cddb/cddbcache.h"
#include "cddb/cddbbatch.h"
#include "cddb/coverart.h"

#include "dialogs/manage.h"
#include "dialogs/managesubmits.h"

const String &BoCA::MetadataCDDB::GetComponentSpecs()
{
	static String	 componentSpecs = "		\
							\
	  <?xml version=\"1.0\" encoding=\"UTF-8\"?>	\
	  <component>					\
	    <name>CDDB</name>				\
	    <version>1.0</version>			\
	    <id>cddb-metadata</id>			\
	    <type>metadata</type>			\
	  </component>					\
							\
	";

	return componentSpecs;
}

Void smooth::AttachDLL(Void *instance)
{
}

/* The cache lives as long as the component library is loaded.
 */
Void smooth::DetachDLL()
{
	BoCA::CDDBCache::Free();
}

/* Whether a query result has matches.
 */
static Bool IsMatch(Int result)
{
	return result == BoCA::METADATA_QUERY_RESULT_SINGLE || result == BoCA::METADATA_QUERY_RESULT_MULTIPLE || result == BoCA::METADATA_QUERY_RESULT_FUZZY;
}

BoCA::MetadataCDDB::MetadataCDDB()
{
	configLayer = NIL;

	source	    = SourceNone;
	fuzzy	    = False;

	local	    = NIL;
	remote	    = NIL;

	cancel.Connect(&MetadataCDDB::IsCanceled, this);
}

BoCA::MetadataCDDB::~MetadataCDDB()
{
	if (configLayer != NIL) Object::DeleteObject(configLayer);

	if (local  != NIL) delete local;
	if (remote != NIL) delete remote;
}

BoCA::ConfigLayer *BoCA::MetadataCDDB::GetConfigurationLayer()
{
	if (configLayer == NIL) configLayer = new ConfigureCDDB();

	return configLayer;
}

Int BoCA::MetadataCDDB::GetQueryKeys() const
{
	return METADATA_QUERY_KEY_TOC;
}

/* Look in the cache, then in the local database, then on the server,
 * and stop at the first place that has a result.
 */
Int BoCA::MetadataCDDB::Query(const RecordData &nKnown, Array<MetadataMatch> &matches)
{
	/* Check if we are invoked to show a dialog.
	 */
	const Config	*config = GetConfiguration();

	if (config->GetIntValue(CDDBConfig::ConfigID, "ManageCache",   -1) != -1) return OnManageCache();
	if (config->GetIntValue(CDDBConfig::ConfigID, "ManageSubmits", -1) != -1) return OnManageSubmits();

	/* Get query string.
	 */
	known	    = nKnown;
	queryString = CDDB::QueryStringFromInfo(known.disc);

	source	    = SourceNone;
	fuzzy	    = False;
	cached	    = NIL;

	errorState  = False;
	errorString = NIL;

	matches.RemoveAll();

	if (local  != NIL) { delete local;  local  = NIL; }
	if (remote != NIL) { delete remote; remote = NIL; }

	if (queryString == NIL) return METADATA_QUERY_RESULT_NONE;

	/* Look in the cache.
	 */
	if (config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableCacheID, CDDBConfig::EnableCacheDefault))
	{
		cached = CDDBCache::Get()->GetCacheEntry(queryString);

		if (cached != NIL)
		{
			MetadataMatch	 match;

			match.recordID = CDDBConvert::GetRecordID(cached.category, cached.discID);
			match.title    = String("(").Append(cached.category).Append(") ").Append(cached.dArtist == CDDBInfo::VariousArtistsID ? CDDBConvert::GetVariousArtists() : cached.dArtist).Append(" / ").Append(cached.dTitle);

			/* A record of an inexact match has the revision -1, see
			 * Read. It stays an inexact match, so that an exact match
			 * of another provider comes first.
			 */
			match.fuzzy    = (cached.revision == -1);

			matches.Add(match);

			source = SourceCache;

			return match.fuzzy ? METADATA_QUERY_RESULT_FUZZY : METADATA_QUERY_RESULT_SINGLE;
		}
	}

	/* Look in the local database.
	 */
	I18n	*i18n = I18n::Get();

	if (config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableLocalID, CDDBConfig::EnableLocalDefault))
	{
		local = new CDDBLocal(CDDBConfig::GetLocalDirectory(config));

		Int	 result = QueryDatabase(*local, matches);

		if (IsMatch(result))
		{
			source = SourceLocal;

			return result;
		}
		else if (result == METADATA_QUERY_RESULT_ERROR && !config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableRemoteID, CDDBConfig::EnableRemoteDefault))
		{
			errorState  = True;
			errorString = i18n->TranslateString("Unable to read the local CDDB database.", "Metadata::CDDB::Query::Errors");

			return METADATA_QUERY_RESULT_ERROR;
		}
	}

	/* Query the server, unless the lookup was canceled during the
	 * search in the local database.
	 */
	if (IsCanceled()) return METADATA_QUERY_RESULT_NONE;

	if (config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableRemoteID, CDDBConfig::EnableRemoteDefault))
	{
		remote = new CDDBRemote(config, &cancel);

		Int	 result = QueryDatabase(*remote, matches);

		/* A canceled query ends without an error.
		 */
		if (IsCanceled()) return METADATA_QUERY_RESULT_NONE;

		if (result == METADATA_QUERY_RESULT_ERROR)
		{
			errorState  = True;
			errorString = i18n->TranslateString("Some error occurred trying to connect to the freedb server.", "Metadata::CDDB::Query::Errors");
		}
		else if (result != METADATA_QUERY_RESULT_NONE)
		{
			source = SourceRemote;
		}

		return result;
	}

	return METADATA_QUERY_RESULT_NONE;
}

Int BoCA::MetadataCDDB::QueryDatabase(CDDB &cddb, Array<MetadataMatch> &matches)
{
	cddb.ConnectToServer();

	Int	 result = cddb.Query(queryString);

	cddb.CloseConnection();

	if (!IsMatch(result)) return result;

	fuzzy = (result == METADATA_QUERY_RESULT_FUZZY);

	for (Int i = 0; i < cddb.GetNumberOfMatches(); i++)
	{
		MetadataMatch	 match;

		match.recordID = CDDBConvert::GetRecordID(cddb.GetNthCategory(i), cddb.GetNthDiscID(i));
		match.title    = String("(").Append(cddb.GetNthCategory(i)).Append(") ").Append(cddb.GetNthTitle(i));
		match.fuzzy    = fuzzy;

		matches.Add(match);
	}

	return result;
}

/* Read a match of the last query. The record goes into the cache,
 * as the fre:ac CDDB code did after each query.
 */
Bool BoCA::MetadataCDDB::Read(const String &recordID, RecordData &record)
{
	const Config	*config = GetConfiguration();
	I18n		*i18n	= I18n::Get();

	errorState  = False;
	errorString = NIL;

	String		 category;
	UnsignedInt32	 discID	  = 0;
	CDDBInfo	 cddbInfo;
	Bool		 result	  = False;

	if (!CDDBConvert::ParseRecordID(recordID, category, discID))
	{
		errorState  = True;
		errorString = i18n->TranslateString("The record ID %1 is not valid.", "Metadata::CDDB::Query::Errors").Replace("%1", recordID);

		return False;
	}

	if (source == SourceCache && cached.category == category && cached.discID == discID)
	{
		cddbInfo = cached;
		result	 = True;
	}
	else if (source == SourceLocal && local != NIL)
	{
		result = local->Read(category, discID, cddbInfo);
	}
	else if (source == SourceRemote && remote != NIL)
	{
		remote->ConnectToServer();

		result = remote->Read(category, discID, cddbInfo);

		remote->CloseConnection();
	}

	if (!result)
	{
		errorState = True;

		if	(source == SourceLocal)	 errorString = i18n->TranslateString("Unable to read the local CDDB database.", "Metadata::CDDB::Query::Errors");
		else if (source == SourceRemote) errorString = i18n->TranslateString("Some error occurred trying to connect to the freedb server.", "Metadata::CDDB::Query::Errors");
		else				 errorString = i18n->TranslateString("The record %1 is not in the result of the last query.", "Metadata::CDDB::Query::Errors").Replace("%1", recordID);

		return False;
	}

	/* Use the TOC of this disc after a fuzzy match.
	 */
	if (fuzzy)
	{
		cddbInfo.revision = -1;

		cddbInfo.UpdateFromQueryString(queryString);
	}

	if (source != SourceCache) CDDBCache::Get()->AddCacheEntry(cddbInfo, config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableCacheID, CDDBConfig::EnableCacheDefault));

	return CDDBConvert::ToRecordData(cddbInfo, known.disc, record);
}

Int BoCA::MetadataCDDB::GetSubmitData() const
{
	return METADATA_SUBMIT_DATA_RECORD;
}

Int BoCA::MetadataCDDB::GetSubmitMethod() const
{
	return METADATA_SUBMIT_BY_PROVIDER;
}

/* Write the record to the local database, then put it into the
 * submit queue or send it to the server, then update the cache.
 */
Bool BoCA::MetadataCDDB::Submit(const RecordData &record)
{
	const Config	*config = GetConfiguration();
	I18n		*i18n	= I18n::Get();
	CDDBInfo	 cddbInfo;

	errorState  = False;
	errorString = NIL;

	if (!CDDBConvert::FromRecordData(record, cddbInfo))
	{
		errorState  = True;
		errorString = i18n->TranslateString("The disc has no table of contents.", "Metadata::CDDB::Submit::Errors");

		return False;
	}

	if (cddbInfo.category == NIL) cddbInfo.category = CDDBConvert::GetCDDBGenre(record.disc.genre);

	cddbInfo.revision++;

	/* A local write error stops the submit only if the record goes
	 * nowhere else. With the remote database on, the record still goes
	 * to the server or the queue, as a local database can be a read-only
	 * copy that serves only lookups.
	 */
	Bool	 remote = config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableRemoteID, CDDBConfig::EnableRemoteDefault);

	/* The local database gets a copy of the record, because the
	 * category and revision that it writes apply to that database only.
	 * The queue and the server give back the category and revision that
	 * they used, and the cache keeps those.
	 */
	const CDDBInfo	&localInfo = cddbInfo;

	if (config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableLocalID, CDDBConfig::EnableLocalDefault) && !CDDBLocal(CDDBConfig::GetLocalDirectory(config)).Submit(localInfo))
	{
		if (!remote)
		{
			errorState  = True;
			errorString = i18n->TranslateString("Unable to write to the local CDDB database.", "Metadata::CDDB::Submit::Errors");

			return False;
		}

		Protocol::Get("CDDB communication")->Write("CDDB: Unable to write to the local CDDB database; the record is submitted anyway.", MessageTypeWarning);
	}

	/* Without the remote database, the record goes to the local
	 * database only, and not to the queue, so a later send does not
	 * take records that the user did not want to send.
	 */
	if (remote && config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::QueueSubmitsID, CDDBConfig::QueueSubmitsDefault))
	{
		if (!CDDBBatch(config).AddSubmit(cddbInfo))
		{
			errorState  = True;
			errorString = i18n->TranslateString("Unable to add the record to the submit queue.", "Metadata::CDDB::Submit::Errors");

			return False;
		}
	}
	else if (remote)
	{
		if (!CDDBRemote(config, &cancel).Submit(cddbInfo))
		{
			errorState  = True;
			errorString = i18n->TranslateString("Some error occurred trying to connect to the freedb server.", "Metadata::CDDB::Submit::Errors");

			return False;
		}
	}

	CDDBCache::Get()->AddCacheEntry(cddbInfo, config->GetIntValue(CDDBConfig::ConfigID, CDDBConfig::EnableCacheID, CDDBConfig::EnableCacheDefault));

	return True;
}

Bool BoCA::MetadataCDDB::CanReadPictures() const
{
	return GetConfiguration()->GetIntValue(CDDBConfig::ConfigID, ConfigureCoverArt::EnableLookupID, ConfigureCoverArt::EnableLookupDefault);
}

/* List the pictures that the Cover Art Archive has for a record. The
 * record names the releases, so this needs no query before.
 */
Bool BoCA::MetadataCDDB::QueryPictures(const RecordData &record, Array<MetadataPicture> &pictures)
{
	errorState  = False;
	errorString = NIL;

	pictures.RemoveAll();

	if (!CanReadPictures()) return True;

	if (CDDBCoverArt(GetConfiguration(), &cancel).QueryPictures(CDDBConvert::GetCoverArt(record), pictures))
	{
		CoverArtArchive::SetPreferredSize(pictures, GetConfiguration()->GetIntValue(CDDBConfig::ConfigID, ConfigureCoverArt::SizeID, ConfigureCoverArt::SizeDefault));

		return True;
	}

	errorState  = True;
	errorString = I18n::Get()->TranslateString("Unable to download album art.", "Metadata::CDDB::Query::Errors");

	return False;
}

Bool BoCA::MetadataCDDB::ReadPicture(const String &pictureID, Int size, Picture &picture)
{
	errorState  = False;
	errorString = NIL;

	if (CDDBCoverArt(GetConfiguration(), &cancel).ReadPicture(pictureID, size, picture)) return True;

	errorState  = True;
	errorString = I18n::Get()->TranslateString("Unable to download album art.", "Metadata::CDDB::Query::Errors");

	return False;
}

Bool BoCA::MetadataCDDB::OnManageCache()
{
	cddbManageDlg().ShowDialog();
	return True;
}

Bool BoCA::MetadataCDDB::OnManageSubmits()
{
	cddbManageSubmitsDlg().ShowDialog();
	return True;
}
