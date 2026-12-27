 /* fre:ac - free audio converter
  * Copyright (C) 2026 Robert Kausch
  *
  * This program is free software; you can redistribute it and/or
  * modify it under the terms of the GNU General Public License as
  * published by the Free Software Foundation, either version 2 of
  * the License, or (at your option) any later version.
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#include "coverart.h"

#include "cddbremote.h"

#include "../cddbconfig.h"

#include "../../shared/coverartconfig.h"

static const char	*CoverLine	 = "# Cover: ";
static const char	*ReleaseLine	 = "# Artid: ";

static const char	*ReleasePath	 = "/release/";

/* Number of releases to ask for when looking for the best one.
 */
static const Int	 MaxReleases	 = 10;

/* Picture type, as in ID3v2 tags.
 */
static const Int	 TypeFrontCover	 = 3;

BoCA::CDDBCoverArt::CDDBCoverArt(const Config *iConfig, Callback0<Bool> *iCancel) : CoverArtArchive(iConfig->GetStringValue(CDDBConfig::ConfigID, ConfigureCoverArt::URLID, ConfigureCoverArt::URLDefault), "CDDB communication", iCancel)
{
	config = iConfig;

	SelectTypes(config->GetStringValue(CDDBConfig::ConfigID, ConfigureCoverArt::TypesID, ConfigureCoverArt::TypesDefault));
}

Void BoCA::CDDBCoverArt::SetupRequest(Net::Protocols::HTTP &http)
{
	CDDBRemote::SetupProxy(config, http);
}

/* Add the cover in a comment line of a CDDB record to a list of IDs.
 * The lines are:
 *
 * # Cover: https://coverartarchive.org/release/<release ID>/<image ID>-500.jpg
 * # Artid: <release ID>
 *
 * A release ID is added only if there is no cover for the release yet.
 */
Bool BoCA::CDDBCoverArt::ParseRecordLine(const String &line, Array<String> &ids)
{
	String	 id;

	if (line.StartsWith(CoverLine))
	{
		Int	 start = line.Find(ReleasePath);

		if (start < 0) return False;

		/* Cut off size and extension after the image ID.
		 */
		id = line.Tail(line.Length() - start - String(ReleasePath).Length()).Trim();

		Int	 end = id.Find("/") + 1;

		if (end == 0) return False;

		while (end < id.Length() && id[end] >= '0' && id[end] <= '9') end++;

		id = id.Head(end);
	}
	else if (line.StartsWith(ReleaseLine))
	{
		id = line.Tail(line.Length() - String(ReleaseLine).Length()).Trim();
	}

	String	 releaseID;
	String	 imageID;

	if (!ParseID(id, releaseID, imageID)) return False;

	id = releaseID;

	if (imageID != NIL) id.Append("/").Append(imageID);

	foreach (const String &existing, ids)
	{
		if (existing == id || (imageID == NIL && existing.StartsWith(releaseID))) return True;
	}

	ids.Add(id);

	return True;
}

/* The comment lines for an ID, in the form that GnuDB uses.
 */
String BoCA::CDDBCoverArt::FormatRecordLines(const String &id)
{
	String	 releaseID;
	String	 imageID;
	String	 lines;

	if (!ParseID(id, releaseID, imageID)) return NIL;

	if (imageID != NIL) lines.Append(CoverLine).Append("https://coverartarchive.org").Append(ReleasePath).Append(releaseID).Append("/").Append(imageID).Append("-500.jpg\n");

	lines.Append(ReleaseLine).Append(releaseID).Append("\n");

	return lines;
}

/* List the pictures of the most complete release that has a front cover.
 * That is the one with the most of the selected types, then the one with
 * the most selected pictures, then the first one. The releases of a
 * record are different editions of the same album, so pictures of several
 * releases are not mixed.
 *
 * If no listing has a front cover, use the images that the record names,
 * as those are covers. Returns False if requests failed or were canceled
 * and there are no pictures.
 */
Bool BoCA::CDDBCoverArt::QueryPictures(const Array<String> &ids, Array<MetadataPicture> &pictures)
{
	Array<String>		 releases;
	Array<MetadataPicture>	 named;
	Bool			 failed = False;

	foreach (const String &id, ids)
	{
		String	 releaseID;
		String	 imageID;

		if (!ParseID(id, releaseID, imageID)) continue;

		Bool	 known = False;

		foreach (const String &release, releases) if (release == releaseID) known = True;

		if (!known) releases.Add(releaseID);

		if (imageID == NIL) continue;

		MetadataPicture	 picture;

		picture.pictureID = String(releaseID).Append("/").Append(imageID);
		picture.type	  = TypeFrontCover;

		/* These can be covers of different releases, so use only one.
		 */
		picture.selected  = named.Length() == 0 && IsTypeSelected("Front");

		picture.sizes.Add(250);
		picture.sizes.Add(500);
		picture.sizes.Add(1200);

		named.Add(picture);
	}

	/* A release usually has one front and one back cover, so if only those
	 * are selected, no release can be better than one that has them.
	 */
	Bool	 coversOnly = True;

	foreach (const String &type, types) if (type != "Front" && type != "Back") coversOnly = False;

	Array<MetadataPicture>	 best;
	Int			 bestTypes    = 0;
	Int			 bestPictures = 0;

	for (Int i = 0; i < releases.Length() && i < MaxReleases; i++)
	{
		Array<MetadataPicture>	 found;
		JSON			 listing;
		Int			 status = GetListing(releases.GetNth(i), listing);

		if (IsCanceled()) return False;

		/* Status 404 means that the release has no pictures.
		 */
		if (status != 200 && status != 404) failed = True;

		/* Do not wait for more timeouts if the server does not answer.
		 */
		if (status == 0) break;

		if (status != 200) continue;

		ParseListing(listing, releases.GetNth(i), types, found);

		Bool	 haveFront   = False;
		Int	 numTypes    = CountSelectedTypes(listing, types);
		Int	 numPictures = 0;

		foreach (const MetadataPicture &picture, found)
		{
			if (picture.type == TypeFrontCover) haveFront = True;
			if (picture.selected)		    numPictures++;
		}

		if (!haveFront) continue;

		if (best.Length() == 0 || numTypes > bestTypes || (numTypes == bestTypes && numPictures > bestPictures))
		{
			best	     = found;
			bestTypes    = numTypes;
			bestPictures = numPictures;
		}

		if (coversOnly && bestTypes == types.Length()) break;
	}

	if (best.Length() > 0)
	{
		foreach (const MetadataPicture &picture, best) pictures.Add(picture);

		return True;
	}

	foreach (const MetadataPicture &picture, named) pictures.Add(picture);

	return pictures.Length() > 0 || !failed;
}
