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

#include "musicbrainz.h"
#include "config.h"

#include "musicbrainz/network.h"
#include "musicbrainz/parser.h"

#include "../shared/coverartarchive.h"

const String &BoCA::MusicBrainz::GetComponentSpecs()
{
	static String	 componentSpecs = "			\
								\
	  <?xml version=\"1.0\" encoding=\"UTF-8\"?>		\
	  <component>						\
	    <name>MusicBrainz</name>				\
	    <version>1.0</version>				\
	    <id>musicbrainz-metadata</id>			\
	    <type>metadata</type>				\
	  </component>						\
								\
	";

	return componentSpecs;
}

BoCA::MusicBrainz::MusicBrainz()
{
	configLayer = NIL;

	haveTOC	    = False;
	response    = NIL;
}

BoCA::MusicBrainz::~MusicBrainz()
{
	if (configLayer != NIL) Object::DeleteObject(configLayer);

	if (response != NIL) delete response;
}

BoCA::ConfigLayer *BoCA::MusicBrainz::GetConfigurationLayer()
{
	if (configLayer == NIL) configLayer = new ConfigureMusicBrainz();

	return configLayer;
}

/* The server URL without a slash at the end.
 */
String BoCA::MusicBrainz::GetServer() const
{
	String	 server = MusicBrainzNetwork::NormalizeServerURL(GetConfiguration()->GetStringValue(ConfigureMusicBrainz::ConfigID, ConfigureMusicBrainz::ServerID, ConfigureMusicBrainz::ServerDefault));

	if (server == NIL) server = ConfigureMusicBrainz::ServerDefault;

	return server;
}

/* Set the error for the HTTP status of a request. 0 means that there was
 * no answer, and -1 that the answer could not be read.
 */
Void BoCA::MusicBrainz::SetStatusError(Int status)
{
	I18n	*i18n	= I18n::Get();
	String	 server = GetServer();

	errorState = True;

	if	(status == -1) errorString = i18n->TranslateString("The answer of %1 could not be read.", "Metadata::MusicBrainz::Errors").Replace("%1", server);
	else if (status ==  0) errorString = i18n->TranslateString("Unable to connect to %1.", "Metadata::MusicBrainz::Errors").Replace("%1", server);
	else		       errorString = i18n->TranslateString("The server %1 returned the HTTP status %2.", "Metadata::MusicBrainz::Errors").Replace("%1", server).Replace("%2", String::FromInt(status));
}

Int BoCA::MusicBrainz::GetQueryKeys() const
{
	return METADATA_QUERY_KEY_TOC | METADATA_QUERY_KEY_ID;
}

/* The request path for a disc ID lookup.
 */
static String GetDiscIDPath(const BoCA::MusicBrainzTOC &toc)
{
	return String("/ws/2/discid/").Append(toc.GetDiscID()).Append("?inc=artist-credits+recordings+labels+release-groups+isrcs+genres");
}

/* Query by release ID if the known data has one, else by disc ID.
 * The response stays in memory for Read.
 */
Int BoCA::MusicBrainz::Query(const RecordData &nKnown, Array<MetadataMatch> &matches)
{
	I18n	*i18n	= I18n::Get();
	String	 server = GetServer();

	known	    = nKnown;
	haveTOC	    = toc.FromInfo(known.disc);

	errorState  = False;
	errorString = NIL;

	matches.RemoveAll();
	dataFirstRecords.RemoveAll();

	if (response != NIL) { delete response; response = NIL; }

	/* Build the request. The ID is a release MBID from NormalizeRecordID
	 * or the record ID release/position of an earlier MusicBrainz record.
	 * A release query returns each medium that fits the TOC, so the
	 * position is not used.
	 */
	String	 id	     = known.disc.GetOtherInfo(INFO_METADATA_RECORDID);
	Bool	 discIDQuery = (id == NIL);
	String	 path;

	if (!discIDQuery)
	{
		String	 releaseID;
		Int	 position = 0;

		if (!MusicBrainzParser::ParseRecordID(id, releaseID, position)) releaseID = id;

		releaseID = MusicBrainzTOC::NormalizeReleaseID(releaseID);

		if (releaseID == NIL)
		{
			errorState  = True;
			errorString = i18n->TranslateString("%1 is not a valid MusicBrainz release ID.", "Metadata::MusicBrainz::Errors").Replace("%1", id);

			return METADATA_QUERY_RESULT_ERROR;
		}

		path = String("/ws/2/release/").Append(releaseID).Append("?inc=artist-credits+recordings+labels+release-groups+isrcs+discids+genres");
	}
	else if (haveTOC)
	{
		path = GetDiscIDPath(toc);
	}
	else
	{
		return METADATA_QUERY_RESULT_NONE;
	}

	/* Send it. If the disc has only an offsets string with data tracks
	 * and the server does not know the disc ID, try again with the data
	 * tracks at the start.
	 */
	Callback0<Bool>		 cancel;

	cancel.Connect(&MusicBrainz::IsCanceled, this);

	Buffer<UnsignedByte>	 buffer;
	Int			 status = MusicBrainzNetwork::Get(String(server).Append(path), buffer, &cancel);

	/* A canceled request is no error; it found nothing.
	 */
	if (IsCanceled()) return METADATA_QUERY_RESULT_NONE;

	if (status == 404 && !MusicBrainzParser::IsErrorDocument(buffer)) status = -1;

	if (status == 404 && discIDQuery && MusicBrainzTOC::IsDataTrackPlaceUnknown(known.disc))
	{
		toc.FromInfo(known.disc, True);

		path   = GetDiscIDPath(toc);
		status = MusicBrainzNetwork::Get(String(server).Append(path), buffer, &cancel);

		if (IsCanceled()) return METADATA_QUERY_RESULT_NONE;

		if (status == 404 && !MusicBrainzParser::IsErrorDocument(buffer)) status = -1;
	}

	if (status == 404) return METADATA_QUERY_RESULT_NONE;

	if (status != 200)
	{
		SetStatusError(status);

		return METADATA_QUERY_RESULT_ERROR;
	}

	/* Read the response.
	 */
	response = new XML::Document();
	response->ParseMemory((UnsignedByte *) buffer, buffer.Size());

	XML::Node	*metadata = MusicBrainzParser::GetMetadataNode(*response);

	if (metadata == NIL)
	{
		SetStatusError(-1);

		return METADATA_QUERY_RESULT_ERROR;
	}

	/* A release query compares the media with the TOC, also with the
	 * data tracks at the start if the place of the data tracks is unknown.
	 */
	if (!discIDQuery) return MusicBrainzParser::GetReleaseMatches(metadata, known.disc, haveTOC ? &toc : NIL, matches, dataFirstTOC, dataFirstRecords);

	return MusicBrainzParser::GetMatches(metadata, haveTOC ? &toc : NIL, discIDQuery, matches);
}

/* Read a match from the response of the last query; no new request.
 */
Bool BoCA::MusicBrainz::Read(const String &recordID, RecordData &record)
{
	I18n	*i18n = I18n::Get();

	errorState  = False;
	errorString = NIL;

	/* A match of the pass with the data tracks at the start is read
	 * with the TOC of that pass.
	 */
	const MusicBrainzTOC	*recordTOC = haveTOC ? &toc : NIL;

	foreach (const String &dataFirstRecord, dataFirstRecords)
	{
		if (dataFirstRecord == recordID) recordTOC = &dataFirstTOC;
	}

	if (response == NIL || !MusicBrainzParser::GetRecord(MusicBrainzParser::GetMetadataNode(*response), recordID, recordTOC, known.disc, record))
	{
		errorState  = True;
		errorString = i18n->TranslateString("The record %1 is not in the answer of the server.", "Metadata::MusicBrainz::Errors").Replace("%1", recordID);

		return False;
	}

	return True;
}

/* Read the official website of an artist or label. The result is empty
 * if there is none.
 */
Bool BoCA::MusicBrainz::ReadWebsite(const String &type, const String &id, String &website)
{
	website = NIL;

	if (id == NIL) return True;

	Callback0<Bool>		 cancel;

	cancel.Connect(&MusicBrainz::IsCanceled, this);

	Buffer<UnsignedByte>	 buffer;
	Int			 status = MusicBrainzNetwork::Get(String(GetServer()).Append("/ws/2/").Append(type).Append("/").Append(id).Append("?inc=url-rels"), buffer, &cancel);

	if (IsCanceled()) return False;

	if (status == 404) return True;
	if (status != 200) { SetStatusError(status); return False; }

	XML::Document	 document;

	document.ParseMemory((UnsignedByte *) buffer, buffer.Size());

	XML::Node	*metadata = MusicBrainzParser::GetMetadataNode(document);

	if (metadata == NIL) { SetStatusError(-1); return False; }

	website = MusicBrainzParser::GetWebsite(metadata);

	return True;
}

/* Add the people involved, the copyright and the websites of the artist
 * and label. MusicBrainz does not give the people for a disc ID query,
 * and the websites only for queries of the artist and label.
 */
Bool BoCA::MusicBrainz::ReadDetails(RecordData &record)
{
	errorState  = False;
	errorString = NIL;

	String	 releaseID = record.disc.GetOtherInfo(INFO_MUSICBRAINZ_ALBUMID);

	if (releaseID == NIL) return True;

	Callback0<Bool>		 cancel;

	cancel.Connect(&MusicBrainz::IsCanceled, this);

	Buffer<UnsignedByte>	 buffer;
	Int			 status = MusicBrainzNetwork::Get(String(GetServer()).Append("/ws/2/release/").Append(releaseID).Append("?inc=recordings+labels+artist-rels+label-rels+work-rels+recording-level-rels+work-level-rels"), buffer, &cancel);

	if (IsCanceled()) return False;

	if (status != 200) { SetStatusError(status); return False; }

	XML::Document	 document;

	document.ParseMemory((UnsignedByte *) buffer, buffer.Size());

	XML::Node	*metadata = MusicBrainzParser::GetMetadataNode(document);

	if (metadata == NIL) { SetStatusError(-1); return False; }

	MusicBrainzParser::AddDetails(metadata, record);

	/* Try the label even if the request for the artist failed.
	 */
	String	 artistID = MusicBrainzParser::GetMainArtist(record);
	String	 artistWebsite;
	String	 labelWebsite;

	Bool	 success  = ReadWebsite("artist", artistID, artistWebsite);

	if (IsCanceled()) return False;

	if (!ReadWebsite("label", MusicBrainzParser::GetMainLabel(metadata), labelWebsite)) success = False;

	MusicBrainzParser::AddWebsites(artistID, artistWebsite, labelWebsite, record);

	return success;
}

String BoCA::MusicBrainz::NormalizeRecordID(const String &input)
{
	return MusicBrainzTOC::NormalizeReleaseID(input);
}

Int BoCA::MusicBrainz::GetSubmitData() const
{
	return METADATA_SUBMIT_DATA_TOC;
}

Int BoCA::MusicBrainz::GetSubmitMethod() const
{
	return METADATA_SUBMIT_BY_USER;
}

/* Open the page on which the user attaches the disc ID to a release.
 */
Bool BoCA::MusicBrainz::Submit(const RecordData &record)
{
	MusicBrainzTOC	 recordTOC;

	if (!recordTOC.FromInfo(record.disc))
	{
		errorState  = True;
		errorString = I18n::Get()->TranslateString("The disc has no table of contents.", "Metadata::MusicBrainz::Errors");

		return False;
	}

	return S::System::System::OpenURL(recordTOC.GetAttachURL(GetServer()));
}

Bool BoCA::MusicBrainz::CanReadPictures() const
{
	return GetConfiguration()->GetIntValue(ConfigureMusicBrainz::ConfigID, ConfigureCoverArt::EnableLookupID, ConfigureCoverArt::EnableLookupDefault);
}

/* List the pictures that the Cover Art Archive has for the release of a
 * record. The record says if there are any, so this needs no query
 * before and sends no request for a release without pictures.
 */
Bool BoCA::MusicBrainz::QueryPictures(const RecordData &record, Array<MetadataPicture> &pictures)
{
	errorState  = False;
	errorString = NIL;

	pictures.RemoveAll();

	String	 releaseID = MusicBrainzParser::GetCoverArt(record);

	if (!CanReadPictures() || releaseID == NIL) return True;

	Callback0<Bool>	 cancel;

	cancel.Connect(&MusicBrainz::IsCanceled, this);

	CoverArtArchive	 archive(GetConfiguration()->GetStringValue(ConfigureMusicBrainz::ConfigID, ConfigureCoverArt::URLID, ConfigureCoverArt::URLDefault), "MusicBrainz communication", &cancel);

	archive.SelectTypes(GetConfiguration()->GetStringValue(ConfigureMusicBrainz::ConfigID, ConfigureCoverArt::TypesID, ConfigureCoverArt::TypesDefault));

	/* Status 404 means that the release has no pictures.
	 */
	Int	 status = archive.QueryRelease(releaseID, pictures);

	if (status == 200 || status == 404)
	{
		CoverArtArchive::SetPreferredSize(pictures, GetConfiguration()->GetIntValue(ConfigureMusicBrainz::ConfigID, ConfigureCoverArt::SizeID, ConfigureCoverArt::SizeDefault));

		return True;
	}

	errorState  = True;
	errorString = I18n::Get()->TranslateString("Unable to download album art.", "Metadata::MusicBrainz::Errors");

	return False;
}

Bool BoCA::MusicBrainz::ReadPicture(const String &pictureID, Int size, Picture &picture)
{
	errorState  = False;
	errorString = NIL;

	Callback0<Bool>	 cancel;

	cancel.Connect(&MusicBrainz::IsCanceled, this);

	if (CoverArtArchive(GetConfiguration()->GetStringValue(ConfigureMusicBrainz::ConfigID, ConfigureCoverArt::URLID, ConfigureCoverArt::URLDefault), "MusicBrainz communication", &cancel).ReadPicture(pictureID, size, picture)) return True;

	errorState  = True;
	errorString = I18n::Get()->TranslateString("Unable to download album art.", "Metadata::MusicBrainz::Errors");

	return False;
}
