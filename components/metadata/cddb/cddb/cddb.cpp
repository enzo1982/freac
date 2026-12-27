 /* fre:ac - free audio converter
  * Copyright (C) 2001-2026 Robert Kausch <robert.kausch@freac.org>
  *
  * This program is free software; you can redistribute it and/or
  * modify it under the terms of the GNU General Public License as
  * published by the Free Software Foundation, either version 2 of
  * the License, or (at your option) any later version.
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#include "cddb.h"

#include "../cddbconfig.h"

#include "coverart.h"

#include <boca.h>

using namespace BoCA;

BoCA::CDDB::CDDB()
{
}

BoCA::CDDB::~CDDB()
{
	ids.RemoveAll();
	titles.RemoveAll();
	categories.RemoveAll();
}

String BoCA::CDDB::DiscIDToString(UnsignedInt32 discID)
{
	return Number((Int64) discID).ToHexString(8);
}

UnsignedInt32 BoCA::CDDB::StringToDiscID(const String &string)
{
	return (Int64) Number::FromHexString(string);
}

/* The freedb disc ID: the sum of the digits of each track start in
 * seconds, the disc length in seconds and the number of tracks. Track
 * starts count the two seconds of lead-in that offsets strings include.
 */
static Int SumOfDigits(Int n)
{
	Int	 sum = 0;

	while (n > 0)
	{
		sum += n % 10;
		n   /= 10;
	}

	return sum;
}

static const Int	 FramesPerSecond = 75;
static const Int	 LeadInFrames	 = 150;

UnsignedInt32 BoCA::CDDB::DiscIDFromMCDI(const MCDI &mcdi)
{
	Int	 numTocEntries = mcdi.GetNumberOfEntries();
	Int	 n	       = 0;

	for (Int i = 0; i < numTocEntries; i++) n += SumOfDigits((mcdi.GetNthEntryOffset(i) + LeadInFrames) / FramesPerSecond);

	Int	 t = mcdi.GetNthEntryOffset(numTocEntries) / FramesPerSecond - mcdi.GetNthEntryOffset(0) / FramesPerSecond;

	return ((n % 0xff) << 24 | t << 8 | numTocEntries);
}

UnsignedInt32 BoCA::CDDB::DiscIDFromOffsets(const String &offsets)
{
	const Array<String>	&values = offsets.Explode("+");

	if (values.Length() < 3) return 0;

	Int	 n = 0;

	for (Int i = 1; i < values.Length() - 1; i++) n += SumOfDigits((Int64) Number::FromHexString(values.GetNth(i)) / FramesPerSecond);

	Int	 t = (Int64) Number::FromHexString(values.GetLast()) / FramesPerSecond - (Int64) Number::FromHexString(values.GetNth(1)) / FramesPerSecond;

	return ((n % 0xff) << 24 | t << 8 | (values.Length() - 2));
}

String BoCA::CDDB::QueryStringFromMCDI(const MCDI &mcdi)
{
	Int	 numTocEntries = mcdi.GetNumberOfEntries();
	String	 str = String("cddb query ").Append(CDDB::DiscIDToString(CDDB::DiscIDFromMCDI(mcdi)));

	str.Append(" ").Append(String::FromInt(numTocEntries));

	for (Int i = 0; i < numTocEntries; i++)
	{
		str.Append(" ").Append(String::FromInt(mcdi.GetNthEntryOffset(i) + 150));
	}

	str.Append(" ").Append(String::FromInt(mcdi.GetNthEntryOffset(numTocEntries) / 75 + 2));

	return str;
}

String BoCA::CDDB::QueryStringFromOffsets(const String &offsets)
{
	const Array<String>	&values = offsets.Explode("+");

	String	 str = String("cddb query ").Append(CDDB::DiscIDToString(CDDB::DiscIDFromOffsets(offsets)));

	str.Append(" ").Append(String::FromInt(values.Length() - 2));

	for (Int i = 1; i < values.Length() - 1; i++)
	{
		str.Append(" ").Append(String::FromInt((Int64) Number::FromHexString(values.GetNth(i))));
	}

	str.Append(" ").Append(String::FromInt((Int64) Number::FromHexString(values.GetLast()) / 75));

	return str;
}

Bool BoCA::CDDB::UpdateEntry(CDDBInfo &cddbInfo)
{
	if (ConnectToServer() == False) return False;

	Int	 query = Query(cddbInfo.GetQueryString());

	if (query == METADATA_QUERY_RESULT_ERROR)
	{
		CloseConnection();

		return False;
	}

	if (cddbInfo.revision == 0)
	{
		/* This is a new entry; see if it already exists in another category.
		 */
		if (query == METADATA_QUERY_RESULT_SINGLE || query == METADATA_QUERY_RESULT_MULTIPLE)
		{
			cddbInfo.category = GetNthCategory(0);
		}
	}

	if (query != METADATA_QUERY_RESULT_FUZZY)
	{
		/* Reset the CDDBInfo before each read, so that the offsets
		 * of an earlier category do not stay in it.
		 */
		CDDBInfo	 revisionInfo;

		while (Read(cddbInfo.category, cddbInfo.discID, revisionInfo))
		{
			Bool	 foundCollision = False;
			Bool	 noCategoryLeft = False;

			for (Int i = 0; i < cddbInfo.trackOffsets.Length(); i++)
			{
				if (cddbInfo.trackOffsets.GetNth(i) != revisionInfo.trackOffsets.GetNth(i))
				{
					/* Found disc ID collision. Try next category.
					 */
					if	(cddbInfo.category == "rock")	    cddbInfo.category = "misc";
					else if (cddbInfo.category == "misc")	    cddbInfo.category = "newage";
					else if (cddbInfo.category == "newage")	    cddbInfo.category = "soundtrack";
					else if (cddbInfo.category == "soundtrack") cddbInfo.category = "blues";
					else if (cddbInfo.category == "blues")	    cddbInfo.category = "jazz";
					else if (cddbInfo.category == "jazz")	    cddbInfo.category = "folk";
					else if (cddbInfo.category == "folk")	    cddbInfo.category = "country";
					else if (cddbInfo.category == "country")    cddbInfo.category = "reggae";
					else if (cddbInfo.category == "reggae")	    cddbInfo.category = "classical";
					else if (cddbInfo.category == "classical")  cddbInfo.category = "data";
					else if (cddbInfo.category == "data")	    cddbInfo.category = "unknown";
					else					    noCategoryLeft = True;

					foundCollision = True;

					break;
				}
			}

			/* Stop if every category holds another disc.
			 */
			if (noCategoryLeft)
			{
				CloseConnection();

				return False;
			}

			if (!foundCollision)
			{
				/* Increment revision of old entry.
				 */
				cddbInfo.revision = revisionInfo.revision + 1;

				break;
			}

			revisionInfo.Reset();
		}
	}

	CloseConnection();

	return True;
}

/* Format a complete CDDB record according
 * to the rules from the freedb how-to. The
 * cover art lines are added by the server, so
 * they are only written to local files and not
 * included in submits.
 */
String BoCA::CDDB::FormatCDDBRecord(const CDDBInfo &cddbInfo, Bool includeCoverArt)
{
	String	 content;

	content.Append("# xmcd").Append("\n");
	content.Append("# ").Append("\n");
	content.Append("# Track frame offsets:").Append("\n");

	foreach (Int trackOffset, cddbInfo.trackOffsets)
	{
		content.Append("#     ").Append(String::FromInt(trackOffset)).Append("\n");
	}

	content.Append("# ").Append("\n");
	content.Append("# Disc length: ").Append(String::FromInt(cddbInfo.discLength)).Append("\n");
	content.Append("# ").Append("\n");
	content.Append("# Revision: ").Append(String::FromInt(cddbInfo.revision)).Append("\n");
	content.Append("# Submitted via: ").Append(GetClientName()).Append(" ").Append(GetClientVersion()).Append("\n");

	if (includeCoverArt)
	{
		foreach (const String &cover, cddbInfo.coverArt) content.Append(CDDBCoverArt::FormatRecordLines(cover));
	}

	content.Append("# ").Append("\n");

	content.Append(FormatCDDBEntry("DISCID", CDDB::DiscIDToString(cddbInfo.discID)));
	content.Append(FormatCDDBEntry("DTITLE", String(cddbInfo.dArtist.Replace("\n", " ").Trim()).Append(" / ").Append(cddbInfo.dTitle.Replace("\n", " ").Trim())));
	content.Append(FormatCDDBEntry("DYEAR", String::FromInt(cddbInfo.dYear)));
	content.Append(FormatCDDBEntry("DGENRE", cddbInfo.dGenre.Replace("\n", " ").Trim()));

	for (Int i = 0; i < cddbInfo.trackTitles.Length(); i++)
	{
		if (cddbInfo.dArtist == CDDBInfo::VariousArtistsID) content.Append(FormatCDDBEntry(String("TTITLE").Append(String::FromInt(i)), cddbInfo.trackArtists.GetNth(i).Replace("\n", " ").Trim().Append(" / ").Append(cddbInfo.trackTitles.GetNth(i).Replace("\n", " ").Trim())));
		else						    content.Append(FormatCDDBEntry(String("TTITLE").Append(String::FromInt(i)), cddbInfo.trackTitles.GetNth(i).Replace("\n", " ").Trim()));
	}

	content.Append(FormatCDDBEntry("EXTD", cddbInfo.comment));

	for (Int i = 0; i < cddbInfo.trackComments.Length(); i++)
	{
		content.Append(FormatCDDBEntry(String("EXTT").Append(String::FromInt(i)), cddbInfo.trackComments.GetNth(i)));
	}

	content.Append(FormatCDDBEntry("PLAYORDER", cddbInfo.playOrder.Replace("\n", " ").Trim()));

	return content;
}

/* Parse a complete CDDB record and fill the
 * given CDDBInfo structure.
 */
Bool BoCA::CDDB::ParseCDDBRecord(const String &record, CDDBInfo &cddbInfo)
{
	Bool	 sampler = True;
	Int	 index	 = 0;

	while (index < record.Length())
	{
		String	 line = ParseCDDBEntry(record, index);

		if (line.StartsWith("DISCID"))
		{
			String	 discIDString;

			for (Int l = 7; l < line.Length(); l++) discIDString[l - 7] = line[l];

			cddbInfo.discID = StringToDiscID(discIDString);
		}
		else if (line.StartsWith("DTITLE"))
		{
			Int	 k;

			for (k = 7; k < line.Length(); k++)
			{
				if (line[k] == ' ' && line[k + 1] == '/' && line[k + 2] == ' ') break;

				cddbInfo.dArtist[k - 7] = line[k];
			}

			for (Int l = k + 3; l < line.Length(); l++) cddbInfo.dTitle[l - k - 3] = line[l];

			if (cddbInfo.dTitle == NIL) cddbInfo.dTitle = cddbInfo.dArtist;

			cddbInfo.dArtist  = cddbInfo.dArtist.Replace("\n", " ").Trim();
			cddbInfo.dTitle	  = cddbInfo.dTitle.Replace("\n", " ").Trim();

			if (cddbInfo.dArtist.ToLower().Contains("various")) cddbInfo.dArtist = CDDBInfo::VariousArtistsID;

			cddbInfo.oDArtist = cddbInfo.dArtist;
			cddbInfo.oDTitle  = cddbInfo.dTitle;
		}
		else if (line.StartsWith("DGENRE"))
		{
			for (Int l = 7; l < line.Length(); l++) cddbInfo.dGenre[l - 7] = line[l];

			cddbInfo.dGenre  = cddbInfo.dGenre.Replace("\n", " ").Trim();

			cddbInfo.oDGenre = cddbInfo.dGenre;
		}
		else if (line.StartsWith("DYEAR"))
		{
			String	 year;

			for (Int l = 6; l < line.Length(); l++) year[l - 6] = line[l];

			cddbInfo.dYear = year.ToInt();
		}
		else if (line.StartsWith("TTITLE"))
		{
			Int	 k     = line.Find("=");
			Int	 track = line.SubString(6, k - 6).ToInt();

			String	 artist;
			String	 title;

			if (line.Contains(" / "))
			{
				Int	 l;

				for (l = k + 1; l < line.Length(); l++)
				{
					if (line[l] == ' ' && line[l + 1] == '/' && line[l + 2] == ' ') break;

					artist[l - k - 1] = line[l];
				}

				for (Int m = l + 3; m < line.Length(); m++) title[m - l - 3] = line[m];

				if (title == NIL) { title = artist; artist = NIL; }
			}
			else
			{
				for (Int l = k + 1; l < line.Length(); l++) title[l - k - 1] = line[l];

				if (!title.ToLower().Contains("data")) sampler = False;
			}

			artist = artist.Replace("\n", " ").Trim();
			title  = title.Replace("\n", " ").Trim();

			cddbInfo.trackArtists.Add(artist, track);
			cddbInfo.trackTitles.Add(title, track);

			cddbInfo.oTrackArtists.Add(artist, track);
			cddbInfo.oTrackTitles.Add(title, track);
		}
		else if (line.StartsWith("EXTD"))
		{
			for (Int k = 5; k < line.Length(); k++) cddbInfo.comment[k - 5] = line[k];

			cddbInfo.oComment = cddbInfo.comment;
		}
		else if (line.StartsWith("EXTT"))
		{
			Int	 k     = line.Find("=");
			Int	 track = line.SubString(4, k - 4).ToInt();

			String	 comment;

			for (Int l = k + 1; l < line.Length(); l++) comment[l - k - 1] = line[l];

			cddbInfo.trackComments.Add(comment, track);

			cddbInfo.oTrackComments.Add(comment, track);
		}
		else if (line.StartsWith("PLAYORDER"))
		{
			for (Int k = 10; k < line.Length(); k++) cddbInfo.playOrder[k - 10] = line[k];

			cddbInfo.playOrder = cddbInfo.playOrder.Replace("\n", " ").Trim();
		}
		else if (line.StartsWith("# Revision: "))
		{
			String	 revision;

			for (Int l = 12; l < line.Length(); l++) revision[l - 12] = line[l];

			cddbInfo.revision = revision.ToInt();
		}
		else if (line.StartsWith("# Cover: ") || line.StartsWith("# Artid: "))
		{
			/* GnuDB lists each cover as the address of an image at the
			 * Cover Art Archive, followed by the ID of its release.
			 */
			CDDBCoverArt::ParseRecordLine(line, cddbInfo.coverArt);
		}
		else if (line.StartsWith("# Track frame offsets:"))
		{
			Int	 track = 0;

			do
			{
				Int	 oldIndex = index;

				line = ParseCDDBEntry(record, index);

				if (line[0] == '#' && line.Length() <= 2) break;

				Int	 firstDigit = 0;
				String	 offset;

				for (Int n = 2; n < line.Length(); n++)
				{
					if (line[n] != ' ' && line[n] != '\t')
					{
						firstDigit = n;

						break;
					}
				}

				for (Int l = firstDigit; l < line.Length(); l++) offset[l - firstDigit] = line[l];

				if (offset.ToInt() == 0)
				{
					index = oldIndex;

					break;
				}

				cddbInfo.trackOffsets.Add(offset.ToInt(), track++);
			}
			while (True);
		}
		else if (line.StartsWith("# Disc length: "))
		{
			String	 discLength;

			for (Int l = 15; l < line.Length(); l++) discLength[l - 15] = line[l];

			cddbInfo.discLength = discLength.ToInt();
		}
		else if (line.StartsWith("210 "))
		{
			String	 category;

			for (Int l = 4; l < line.Length(); l++)
			{
				if (line[l] == ' ') break;

				category[l - 4] = line[l];
			}

			cddbInfo.category = category;
		}
	}

	/* Set disc artist to "Various" for sampler CDs.
	 */
	if (sampler) cddbInfo.dArtist = CDDBInfo::VariousArtistsID;

	return True;
}

/* Format a CDDB entry according to the rules
 * from the freedb how-to. Replace special
 * characters and split lines at 256 chars
 * minus two to account for line breaks.
 */
String BoCA::CDDB::FormatCDDBEntry(const String &entry, const String &value)
{
	if (value == NIL) return String(entry).Append("=\n");

	String	 result;
	Int	 totalChars = value.Length();
	Int	 lineChars  = 256 - entry.Length() - 1 - 2;

	for (Int i = 0; i < totalChars; )
	{
		String	 line = String(entry).Append("=");

		for (Int c = 0; c < lineChars && i < totalChars; c++, i++)
		{
			if (value[i] == '\n' || value[i] == '\t' || value[i] == '\\')
			{
				if (c >= lineChars - 1) break;

				if (value[i] == '\n') line.Append("\\n");
				if (value[i] == '\t') line.Append("\\t");
				if (value[i] == '\\') line.Append("\\\\");

				c++;

				continue;
			}

			line[line.Length()] = value[i];
		}

		result.Append(line).Append("\n");
	}

	return result;
}

/* Parse the next CDDB entry according to the
 * rules from the freedb how-to. Substitute
 * special character sequences and concatenate
 * multiline entries.
 */
String BoCA::CDDB::ParseCDDBEntry(const String &cddb, Int &index)
{
	String	 result;
	String	 entry;

	while (index < cddb.Length())
	{
		if (cddb[index] == '=')		break;
		if (cddb[index] == '\n')	{ index++; return entry; }

		entry[entry.Length()] = cddb[index++];
	}

	/* A last line without "=" is returned as it is.
	 */
	if (index >= cddb.Length()) return entry;

	String	 key = String(entry).Append("=");

	result.Append(key);

	index -= entry.Length();

	/* Join the lines that start with the same key. The key is compared
	 * as it is in the record, so that each line moves the index on.
	 */
	while (index + key.Length() <= cddb.Length() && cddb.SubString(index, key.Length()) == key)
	{
		index += key.Length();

		while (index < cddb.Length() && cddb[index] != '\n')
		{
			if (cddb[index] == '\\' && index + 1 < cddb.Length())
			{
				if (cddb[index + 1] == 'n') result[result.Length()] = '\n';
				if (cddb[index + 1] == 't') result[result.Length()] = '\t';
				if (cddb[index + 1] == '\\') result[result.Length()] = '\\';

				index += 2;
			}
			else
			{
				result[result.Length()] = cddb[index++];
			}
		}

		index++;
	}

	return result;
}

/* The query string for the TOC in an Info object, or NIL if it has none.
 */
String BoCA::CDDB::QueryStringFromInfo(const Info &info)
{
	if	(info.mcdi.IsValid()) return QueryStringFromMCDI(info.mcdi);
	else if (info.offsets != NIL) return QueryStringFromOffsets(info.offsets);

	return NIL;
}

/* The client name and version that the freedb server gets.
 */
String BoCA::CDDB::GetClientName()
{
	String	 name = Application::Get()->getClientName.Call();

	if (name == NIL) name = "fre:ac";

	return name;
}

/* The client version without the build date that can follow
 * it, e.g. "v1.1.7" of "v1.1.7 (20260926)". The freedb protocol
 * does not allow spaces in the version.
 */
String BoCA::CDDB::GetClientVersion()
{
	String	 version = Application::Get()->getClientVersion.Call();

	if (version.Contains(" ")) version = version.Head(version.Find(" "));
	if (version == NIL)	   version = "unknown";

	return version;
}
