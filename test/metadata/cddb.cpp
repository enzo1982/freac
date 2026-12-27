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
#include <smooth/main.h>

#include <boca.h>

#include "../components/metadata/cddb/cddb/cddb.h"
#include "../components/metadata/cddb/cddb/cddbinfo.h"
#include "../components/metadata/cddb/cddb/cddbbatch.h"
#include "../components/metadata/cddb/cddb/cddbcache.h"
#include "../components/metadata/cddb/cddb/cddblocal.h"
#include "../components/metadata/cddb/cddb/coverart.h"
#include "../components/metadata/cddb/convert.h"
#include "../components/metadata/shared/coverartcache.h"

#include "testcheck.h"
#include "testmcdi.h"

#ifndef __WIN32__
#	include <signal.h>
#	include <sys/resource.h>
#endif

using namespace smooth;
using namespace smooth::IO;

using namespace BoCA;

/* This tests the CDDB record code, the conversion
 * to RecordData, the cache and the CDDB component.
 */

/* Gives the tests access to the record parser and formatter.
 */
class CDDBRecords : public CDDB
{
	public:
		using CDDB::FormatCDDBRecord;
		using CDDB::ParseCDDBRecord;
};

static const char	*offsets49HH = "6+96+3C03+7E3A+B600+F7B6+13A69+174E6";
static const char	*offsetsArIS = "16+96+36CA+67C2+A448+E88A+13A31+17B8B+1B146+1EE94+222BB+287F7+2C627+2F655+3315D+37F65+3B3E8+3EE8D+41855+45DDF+49866+4D8CB+52DE0+5550A";
static const char	*offsetsLwHl = "2+96+48D5+9402";

static const char	*query49HH   = "cddb query 3404f606 6 150 15363 32314 46592 63414 80489 1272";

static String GetDataPath(const String &name)
{
	return GUI::Application::GetApplicationDirectory().Append("data").Append(Directory::GetDirectoryDelimiter()).Append(name);
}

static String ReadRecord(const String &name)
{
	String::InputFormat	 inputFormat("UTF-8");

	InStream	 in(STREAM_FILE, GetDataPath(String("cache/cddb/data/").Append(name)), IS_READ);

	return in.InputString(in.Size());
}

static Void CheckDiscIDs()
{
	Check(CDDB::DiscIDFromOffsets(offsets49HH) == 0x3404f606, "freedb disc ID of 49HH from offsets");
	Check(CDDB::DiscIDFromOffsets(offsetsArIS) == 0x54123116, "freedb disc ID of arIS from offsets");
	Check(CDDB::DiscIDToString(0x3404f606) == "3404f606", "DiscIDToString");
	Check(CDDB::QueryStringFromOffsets(offsets49HH) == query49HH, "query string from offsets");

	Array<Int>	 lbas;

	lbas.Add(0);
	lbas.Add(15213);
	lbas.Add(32164);
	lbas.Add(46442);
	lbas.Add(63264);
	lbas.Add(80339);

	MCDI	 mcdi = BuildMCDI(lbas, 95312, lbas.Length());

	Check(CDDB::DiscIDFromMCDI(mcdi) == 0x3404f606, "freedb disc ID of 49HH from MCDI");
	Check(CDDB::QueryStringFromMCDI(mcdi) == query49HH, "query string from MCDI");

	Info	 info;

	Check(CDDB::QueryStringFromInfo(info) == NIL, "query string without TOC");

	info.offsets = offsets49HH;

	Check(CDDB::QueryStringFromInfo(info) == query49HH, "query string from Info offsets");

	info.mcdi = mcdi;
	info.offsets = NIL;

	Check(CDDB::QueryStringFromInfo(info) == query49HH, "query string from Info MCDI");
}

static Void CheckSameRecord(const CDDBInfo &a, const CDDBInfo &b, const String &context)
{
	Check(a.discID == b.discID, String(context).Append(": disc ID"));
	Check(a.revision == b.revision, String(context).Append(": revision"));
	Check(a.discLength == b.discLength, String(context).Append(": disc length"));
	Check(a.dArtist == b.dArtist && a.dTitle == b.dTitle, String(context).Append(": disc artist and title"));
	Check(a.dYear == b.dYear && a.dGenre == b.dGenre, String(context).Append(": year and genre"));
	Check(a.comment == b.comment, String(context).Append(": comment"));
	Check(a.trackOffsets.Length() == b.trackOffsets.Length(), String(context).Append(": number of offsets"));
	Check(a.trackTitles.Length() == b.trackTitles.Length(), String(context).Append(": number of titles"));

	for (Int i = 0; i < a.trackOffsets.Length() && i < b.trackOffsets.Length(); i++)
	{
		Check(a.trackOffsets.GetNth(i) == b.trackOffsets.GetNth(i), String(context).Append(": offset ").Append(String::FromInt(i)));
	}

	for (Int i = 0; i < a.trackTitles.Length() && i < b.trackTitles.Length(); i++)
	{
		Check(a.trackTitles.GetNth(i) == b.trackTitles.GetNth(i), String(context).Append(": title ").Append(String::FromInt(i)));
		Check(a.GetTrackArtist(i + 1) == b.GetTrackArtist(i + 1), String(context).Append(": artist ").Append(String::FromInt(i)));
	}
}

static Void CheckParse()
{
	CDDBInfo	 various;

	CDDBRecords::ParseCDDBRecord(ReadRecord("54123116"), various);

	Check(various.discID == 0x54123116, "parse: disc ID");
	Check(various.dArtist == CDDBInfo::VariousArtistsID, "parse: various artists");
	Check(various.dTitle == "The Saturday Sessions (2007) CD 02", "parse: title");
	Check(various.dYear == 2007 && various.dGenre == "Pop", "parse: year and genre");
	Check(various.revision == 2, "parse: revision");
	Check(various.discLength == 4659, "parse: disc length");
	Check(various.trackOffsets.Length() == 22 && various.trackOffsets.GetNth(21) == 339424, "parse: offsets");
	Check(various.trackArtists.GetNth(0) == "Mika" && various.trackTitles.GetNth(0) == "Grace Kelly (live)", "parse: track 1");
	Check(various.trackTitles.GetNth(21) == "Lost Cause (live)", "parse: track 22");
	Check(various.comment == "YEAR: 2007", "parse: EXTD");

	CDDBInfo	 single;

	CDDBRecords::ParseCDDBRecord(ReadRecord("3404f606"), single);

	Check(single.dArtist == "Ettella Diamant" && single.dTitle == "Ettella Diamant", "parse: single artist");
	Check(single.dYear == 2004 && single.dGenre == "electronic", "parse: single year and genre");
	Check(single.revision == 0, "parse: single revision");
	Check(single.trackTitles.Length() == 6 && single.trackTitles.GetNth(5) == "Smog", "parse: single titles");

	/* Round trip through the formatter.
	 */
	CDDBInfo	 again;

	CDDBRecords::ParseCDDBRecord(CDDBRecords::FormatCDDBRecord(various), again);

	CheckSameRecord(various, again, "round trip various");

	CDDBInfo	 singleAgain;

	CDDBRecords::ParseCDDBRecord(CDDBRecords::FormatCDDBRecord(single), singleAgain);

	CheckSameRecord(single, singleAgain, "round trip single");

	/* A last line without "=" and without a newline, and a key with a
	 * backslash, end the parse.
	 */
	CDDBInfo	 noNewline;

	CDDBRecords::ParseCDDBRecord("DISCID=54123116\nDTITLE=Artist / Album\n# end", noNewline);

	Check(noNewline.discID == 0x54123116 && noNewline.dTitle == "Album", "parse: last line without = and newline");

	CDDBInfo	 backslashKey;

	CDDBRecords::ParseCDDBRecord("A\\x=1\nDTITLE=Artist / Album\n", backslashKey);

	Check(backslashKey.dTitle == "Album", "parse: key with a backslash");
}

static Void CheckConversion()
{
	CDDBInfo	 various;
	Info		 knownDisc;

	CDDBRecords::ParseCDDBRecord(ReadRecord("54123116"), various);

	various.category = "data";
	knownDisc.offsets = offsetsArIS;

	RecordData	 record;

	Check(CDDBConvert::ToRecordData(various, knownDisc, record), "ToRecordData returns True");

	Check(record.provider == "cddb-metadata", "conversion: provider");
	Check(record.recordID == "data/54123116", "conversion: record ID");
	Check(record.revision == 2, "conversion: revision");
	Check(record.disc.offsets == offsetsArIS, "conversion: TOC");
	Check(record.disc.artist == CDDBConvert::GetVariousArtists(), "conversion: disc artist");
	Check(record.disc.GetOtherInfo(INFO_ALBUMARTIST) == CDDBConvert::GetVariousArtists(), "conversion: album artist");
	Check(record.disc.album == "The Saturday Sessions (2007) CD 02", "conversion: album");
	Check(record.disc.year == 2007 && record.disc.genre == "Pop", "conversion: year and genre");
	Check(record.disc.comment == NIL, "conversion: EXTD is not a comment");
	Check(record.tracks.Length() == 22, "conversion: number of tracks");

	if (record.tracks.Length() == 22)
	{
		Check(record.tracks.GetNth(0).track == 1 && record.tracks.GetNth(0).artist == "Mika" && record.tracks.GetNth(0).title == "Grace Kelly (live)", "conversion: track 1");
		Check(record.tracks.GetNth(21).track == 22 && record.tracks.GetNth(21).artist == "Beck", "conversion: track 22");
	}

	Bool	 foundEXTD = False;

	foreach (const String &extension, record.extensions) if (extension == "EXTD=YEAR: 2007") foundEXTD = True;

	Check(foundEXTD, "conversion: EXTD extension");

	/* And back.
	 */
	CDDBInfo	 back;

	Check(CDDBConvert::FromRecordData(record, back), "FromRecordData returns True");
	Check(back.category == "data", "conversion back: category");

	CheckSameRecord(various, back, "conversion back various");

	/* A record with one artist stays a record with one artist.
	 */
	CDDBInfo	 single;

	CDDBRecords::ParseCDDBRecord(ReadRecord("3404f606"), single);

	single.category = "data";
	knownDisc.offsets = offsets49HH;

	RecordData	 singleRecord;
	CDDBInfo	 singleBack;

	CDDBConvert::ToRecordData(single, knownDisc, singleRecord);
	CDDBConvert::FromRecordData(singleRecord, singleBack);

	Check(singleBack.dArtist == "Ettella Diamant", "conversion back: single artist");

	CheckSameRecord(single, singleBack, "conversion back single");

	/* An edited comment wins over the extension.
	 */
	record.disc.comment = "Edited";

	CDDBInfo	 edited;

	CDDBConvert::FromRecordData(record, edited);

	Check(edited.comment == "Edited", "conversion back: edited comment");

	/* A record without TOC cannot be converted back.
	 */
	RecordData	 empty;
	CDDBInfo	 none;

	Check(!CDDBConvert::FromRecordData(empty, none), "conversion back without TOC fails");

	Check(CDDBConvert::GetCDDBGenre("Hard Rock") == "rock", "genre to category");
	Check(CDDBConvert::GetCDDBGenre("Unknown genre") == "misc", "unknown genre to category");
}

static Void CheckConversionMCDI()
{
	Array<Int>	 lbas;

	lbas.Add(0);
	lbas.Add(15213);
	lbas.Add(32164);
	lbas.Add(46442);
	lbas.Add(63264);
	lbas.Add(80339);

	MCDI	 mcdi = BuildMCDI(lbas, 95312, lbas.Length());

	RecordData	 record;

	record.disc.mcdi = mcdi;

	for (Int i = 0; i < 6; i++)
	{
		Info	 track;

		track.track = i + 1;

		record.tracks.Add(track);
	}

	CDDBInfo	 cddbInfo;

	Check(CDDBConvert::FromRecordData(record, cddbInfo), "FromRecordData via MCDI returns True");
	Check(cddbInfo.discID == 0x3404f606, "FromRecordData via MCDI: disc ID");
	Check(cddbInfo.discLength == 1272, "FromRecordData via MCDI: disc length");
	Check(cddbInfo.trackOffsets.Length() == 6, "FromRecordData via MCDI: number of offsets");

	if (cddbInfo.trackOffsets.Length() == 6)
	{
		Check(cddbInfo.trackOffsets.GetNth(0) == 150,	 "FromRecordData via MCDI: offset 0");
		Check(cddbInfo.trackOffsets.GetNth(1) == 15363, "FromRecordData via MCDI: offset 1");
		Check(cddbInfo.trackOffsets.GetNth(2) == 32314, "FromRecordData via MCDI: offset 2");
		Check(cddbInfo.trackOffsets.GetNth(3) == 46592, "FromRecordData via MCDI: offset 3");
		Check(cddbInfo.trackOffsets.GetNth(4) == 63414, "FromRecordData via MCDI: offset 4");
		Check(cddbInfo.trackOffsets.GetNth(5) == 80489, "FromRecordData via MCDI: offset 5");
	}

	/* A variant with a trailing data entry (an Enhanced CD): the
	 * data entry gets CDDBInfo::DataTrackID as its title.
	 */
	Array<Int>	 lbasWithData = lbas;

	lbasWithData.Add(85000);

	MCDI	 mcdiWithData = BuildMCDI(lbasWithData, 106712, lbas.Length());

	RecordData	 dataRecord;

	dataRecord.disc.mcdi = mcdiWithData;

	for (Int i = 0; i < 7; i++)
	{
		Info	 track;

		track.track = i + 1;

		dataRecord.tracks.Add(track);
	}

	CDDBInfo	 fromMCDIData;

	Check(CDDBConvert::FromRecordData(dataRecord, fromMCDIData), "FromRecordData via MCDI with a data track returns True");
	Check(fromMCDIData.trackTitles.Length() == 7, "FromRecordData via MCDI with a data track: number of titles");

	if (fromMCDIData.trackTitles.Length() == 7) Check(fromMCDIData.trackTitles.GetNth(6) == CDDBInfo::DataTrackID, "FromRecordData via MCDI with a data track: data track title");
}

static Void CheckEXTTRoundTrip()
{
	RecordData	 record;

	record.disc.offsets = offsets49HH;

	record.extensions.Add("EXTT0=first comment");
	record.extensions.Add("EXTT2=third comment");

	for (Int i = 0; i < 3; i++)
	{
		Info	 track;

		track.track = i + 1;

		record.tracks.Add(track);
	}

	CDDBInfo	 cddbInfo;

	Check(CDDBConvert::FromRecordData(record, cddbInfo), "EXTT round trip: FromRecordData returns True");
	Check(cddbInfo.trackComments.Length() == 3, "EXTT round trip: number of comments");

	if (cddbInfo.trackComments.Length() == 3)
	{
		Check(cddbInfo.trackComments.GetNth(0) == "first comment", "EXTT round trip: comment 0 from EXTT0");
		Check(cddbInfo.trackComments.GetNth(1) == NIL,		   "EXTT round trip: comment 1 has no extension");
		Check(cddbInfo.trackComments.GetNth(2) == "third comment", "EXTT round trip: comment 2 from EXTT2");
	}

	/* A non-empty track comment wins over its EXTT extension.
	 */
	record.tracks.GetNthReference(0).comment = "Edited comment";

	CDDBInfo	 edited;

	Check(CDDBConvert::FromRecordData(record, edited), "EXTT round trip: FromRecordData with an edited comment returns True");
	Check(edited.trackComments.GetNth(0) == "Edited comment", "EXTT round trip: track comment wins over EXTT0");
}

static Void CheckCache()
{
	Config	*config = Config::Get();

	config->cacheDir = GetDataPath("cache").Append(Directory::GetDirectoryDelimiter());

	CDDBInfo	 cddbInfo = CDDBCache::Get()->GetCacheEntry(query49HH);

	Check(cddbInfo != NIL, "cache entry in the old format is found");
	Check(cddbInfo.category == "data", "cache entry category");
	Check(cddbInfo.dTitle == "Ettella Diamant", "cache entry title");

	Info	 lwHl;

	lwHl.offsets = offsetsLwHl;

	Check(CDDBCache::Get()->GetCacheEntry(CDDB::QueryStringFromInfo(lwHl)) == NIL, "no cache entry for another disc");
}

/* A submit to the local database writes the record file. A submit
 * to a folder that cannot be created fails.
 */
static String ReadFile(const String &fileName)
{
	String::InputFormat	 inputFormat("ISO-8859-1");

	InStream	 in(STREAM_FILE, fileName, IS_READ);

	if (in.GetLastError() != IO_ERROR_OK) return NIL;

	return in.InputString(in.Size());
}

static Int CountText(const String &string, const String &text)
{
	Int	 count = 0;

	for (Int i = 0; i + text.Length() <= string.Length(); i++)
	{
		if (string.SubString(i, text.Length()) == text) count++;
	}

	return count;
}

/* A submit to a Windows style database writes to the
 * file whose range holds the disc ID, also to 00to??.
 */
static Void CheckLocalSubmitWindows(const CDDBInfo &cddbInfo)
{
	String	 delimiter = Directory::GetDirectoryDelimiter();
	String	 folder	   = GUI::Application::GetApplicationDirectory().Append("cddb-local-windows");
	String	 category  = String(folder).Append(delimiter).Append("misc");
	String	 rangeFile = String(category).Append(delimiter).Append("00to5f");
	String	 other	   = "#FILENAME=01000000\nDISCID=01000000\n";

	Directory(category).Create();

	{
		String::OutputFormat	 outputFormat("ISO-8859-1");

		OutStream	 out(STREAM_FILE, rangeFile, OS_REPLACE);

		out.OutputString(other);
	}

	CDDBLocal	 local(String(folder).Append(delimiter));

	Check(local.Submit(cddbInfo), "local submit to the file 00to5f");

	String	 content = ReadFile(rangeFile);

	Check(content.StartsWith(other), "local submit keeps the other records");
	Check(CountText(content, "#FILENAME=54123116") == 1, "local submit adds the record");

	Check(local.Submit(cddbInfo), "local submit replaces a record");

	content = ReadFile(rangeFile);

	Check(content.StartsWith(other) && CountText(content, "#FILENAME=54123116") == 1, "local submit replaces the record once");
	Check(!File(String(rangeFile).Append(".new")).Exists() && !File(String(rangeFile).Append(".freac-old")).Exists(), "local submit removes its temporary files");

	/* A replace that stopped between its two renames leaves only
	 * the old file. The next query or submit must put it back.
	 */
	String	 oldFile = String(rangeFile).Append(".freac-old");

	File(rangeFile).Move(File(oldFile));

	Check(local.Query(cddbInfo.GetQueryString()) == METADATA_QUERY_RESULT_SINGLE, "local query after an interrupted replace");
	Check(ReadFile(rangeFile) == content && !File(oldFile).Exists(), "local query restores the old file");

	File(rangeFile).Move(File(oldFile));

	Check(local.Submit(cddbInfo), "local submit after an interrupted replace");

	content = ReadFile(rangeFile);

	Check(content.StartsWith(other) && CountText(content, "#FILENAME=54123116") == 1, "local submit restores the old file");
	Check(!File(oldFile).Exists(), "local submit removes the restored old file");

	/* A file with the common suffix .old belongs to the user.
	 */
	String	 backup = String(rangeFile).Append(".old");

	File(rangeFile).Copy(File(backup));

	Check(local.Submit(cddbInfo) && File(backup).Exists(), "local submit keeps a .old file of the user");

	File(backup).Delete();

	/* An old file next to its original is left over and is removed.
	 */
	{
		OutStream	 out(STREAM_FILE, oldFile, OS_REPLACE);

		out.OutputString("stale");
	}

	Check(local.Submit(cddbInfo), "local submit with a stale old file");

	content = ReadFile(rangeFile);

	Check(content.StartsWith(other) && CountText(content, "#FILENAME=54123116") == 1 && !content.Contains("stale"), "local submit ignores a stale old file");
	Check(!File(oldFile).Exists(), "local submit removes a stale old file");

#ifndef __WIN32__
	/* A write that stops early must fail and keep the old file.
	 */
	struct rlimit	 limit;

	getrlimit(RLIMIT_FSIZE, &limit);

	struct rlimit	 small = limit;

	small.rlim_cur = content.Length() / 2;

	void		(*handler)(int) = signal(SIGXFSZ, SIG_IGN);

	setrlimit(RLIMIT_FSIZE, &small);

	Bool	 result = local.Submit(cddbInfo);

	setrlimit(RLIMIT_FSIZE, &limit);
	signal(SIGXFSZ, handler);

	Check(!result, "local submit fails on a short write");
	Check(ReadFile(rangeFile) == content, "local submit keeps the file on a short write");
	Check(!File(String(rangeFile).Append(".new")).Exists(), "local submit removes the new file on a short write");
#endif

	/* The record is the last one in the file. Its last line is read
	 * too.
	 */
	CDDBInfo	 ordered = cddbInfo;

	ordered.playOrder = "2,1";

	Check(local.Submit(ordered), "local submit of the last record");

	CDDBLocal	 reader(String(folder).Append(delimiter));
	CDDBInfo	 readBack;

	Check(reader.Query(cddbInfo.GetQueryString()) == METADATA_QUERY_RESULT_SINGLE && reader.Read("misc", cddbInfo.discID, readBack), "local read of the last record");
	Check(readBack.playOrder == "2,1", "local read keeps the last line of the last record");

	File(rangeFile).Delete();
	Directory(category).Delete();
	Directory(folder).Delete();
}

static Void CheckLocalSubmit()
{
	CDDBInfo	 cddbInfo;

	CDDBRecords::ParseCDDBRecord(ReadRecord("54123116"), cddbInfo);

	cddbInfo.category = "misc";

	String	 delimiter = Directory::GetDirectoryDelimiter();
	String	 folder	   = GUI::Application::GetApplicationDirectory().Append("cddb-local-test");
	String	 record	   = String(folder).Append(delimiter).Append("misc").Append(delimiter).Append("54123116");

	Check(CDDBLocal(String(folder).Append(delimiter)).Submit(cddbInfo), "local submit");
	Check(File(record).Exists(), "local submit writes the record file");

	File(record).Move(File(String(record).Append(".freac-old")));

	Check(CDDBLocal(String(folder).Append(delimiter)).Query(cddbInfo.GetQueryString()) == METADATA_QUERY_RESULT_SINGLE, "local query restores a record file");
	Check(File(record).Exists() && !File(String(record).Append(".freac-old")).Exists(), "local query removes the restored old file");

	File(record).Delete();
	Directory(String(folder).Append(delimiter).Append("misc")).Delete();
	Directory(folder).Delete();

	String	 blocker = GUI::Application::GetApplicationDirectory().Append("cddb-local-blocked");

	{
		OutStream	 out(STREAM_FILE, blocker, OS_REPLACE);

		out.OutputString("not a folder");
	}

	Check(!CDDBLocal(String(blocker).Append(delimiter)).Submit(cddbInfo), "local submit to a folder that cannot be created fails");

	File(blocker).Delete();

	CheckLocalSubmitWindows(cddbInfo);
}

/* Writing a record to the cache again keeps its revision. A submit to
 * a database that has the record raises the revision.
 */
static Void CheckCacheRewrite()
{
	CDDBInfo	 cddbInfo;

	CDDBRecords::ParseCDDBRecord(ReadRecord("54123116"), cddbInfo);

	cddbInfo.category = "misc";
	cddbInfo.revision = 4;

	Config	*config	   = Config::Get();
	String	 oldCache  = config->cacheDir;
	String	 delimiter = Directory::GetDirectoryDelimiter();
	String	 folder	   = GUI::Application::GetApplicationDirectory().Append("cddb-cache-test");
	String	 record	   = String(folder).Append(delimiter).Append("cddb").Append(delimiter).Append("misc").Append(delimiter).Append("54123116");

	config->cacheDir = String(folder).Append(delimiter);

	Check(CDDBCache::Get()->AddCacheEntry(cddbInfo, True), "cache write");
	Check(CDDBCache::Get()->AddCacheEntry(cddbInfo, True), "cache rewrite");
	Check(CountText(ReadFile(record), "# Revision: 4\n") == 1, "cache rewrite keeps the revision");

	/* The cache gives a record only for the TOC of the disc. Another
	 * disc can have the same disc ID.
	 */
	String	 queryString = cddbInfo.GetQueryString();
	String	 otherDisc   = String(queryString).Replace(String(" ").Append(String::FromInt(cddbInfo.trackOffsets.GetNth(1))).Append(" "), String(" ").Append(String::FromInt(cddbInfo.trackOffsets.GetNth(1) + 75)).Append(" "));

	Check(otherDisc != queryString, "cache test query for another disc");
	Check(CDDBCache::Get()->GetCacheEntry(queryString) != NIL, "cache finds the disc");
	Check(CDDBCache::Get()->GetCacheEntry(otherDisc) == NIL, "cache does not give the record to another disc");

	/* A new record with another category goes to the category of
	 * its older version, and the submit gives that category back.
	 */
	CDDBInfo	 newRecord = cddbInfo;

	newRecord.category = "rock";
	newRecord.revision = 0;

	Check(CDDBLocal(String(folder).Append(delimiter).Append("cddb").Append(delimiter)).Submit(newRecord), "submit to the cache folder");
	Check(newRecord.category == "misc" && newRecord.revision == 5, "submit gives back the category and revision");
	Check(CountText(ReadFile(record), "# Revision: 5\n") == 1, "submit raises the revision");

	CDDBCache::Get()->RemoveNthEntry(CDDBCache::Get()->GetNOfEntries() - 1);

	File(record).Delete();
	Directory(String(folder).Append(delimiter).Append("cddb").Append(delimiter).Append("misc")).Delete();
	Directory(String(folder).Append(delimiter).Append("cddb")).Delete();
	Directory(folder).Delete();

	config->cacheDir = oldCache;
}

/* A local database that cannot be written stops a submit only if the
 * remote database is off. With the remote database on, the record still
 * goes to the submit queue (or the server).
 */
static Void CheckSubmitWithLocalError(AS::MetadataComponent *component, const RecordData &record)
{
	Config	*config	 = Config::Get();
	String	 blocker = GUI::Application::GetApplicationDirectory().Append("cddb-local-blocked");

	{
		OutStream	 out(STREAM_FILE, blocker, OS_REPLACE);

		out.OutputString("not a folder");
	}

	/* The cache folder holds saved test records, and a submit writes
	 * to the cache and the queue there, so use another folder.
	 */
	String	 delimiter = Directory::GetDirectoryDelimiter();
	String	 cacheDir  = config->cacheDir;
	String	 scratch   = GUI::Application::GetApplicationDirectory().Append("cddb-submit-cache");

	config->cacheDir = String(scratch).Append(delimiter);

	config->SetStringValue("freedb", "Directory", blocker);
	config->SetIntValue("freedb", "EnableLocalCDDB", True);
	config->SetIntValue("freedb", "EnableRemoteCDDB", False);

	Check(!component->Submit(record) && component->GetErrorString() != NIL, "CDDB submit fails with a local error and no remote database");

	config->SetIntValue("freedb", "EnableRemoteCDDB", True);
	config->SetIntValue("freedb", "QueueSubmits", True);

	Int	 queued = CDDBBatch(config).GetSubmits().Length();

	Check(component->Submit(record), "CDDB submit with a local error goes on with the remote database on");
	Check(CDDBBatch(config).GetSubmits().Length() == queued + 1, "CDDB submit with a local error is queued");

	/* Remove the queued record again.
	 */
	{
		CDDBBatch	 batch(config);

		if (batch.GetSubmits().Length() > queued) batch.DeleteSubmit(batch.GetSubmits().GetLast());
	}

	config->SetIntValue("freedb", "EnableLocalCDDB", False);
	config->SetIntValue("freedb", "EnableRemoteCDDB", False);
	config->SetIntValue("freedb", "QueueSubmits", False);

	File(blocker).Delete();

	String	 cddbDir = String(scratch).Append(delimiter).Append("cddb");

	File(String(cddbDir).Append(delimiter).Append("submits.xml")).Delete();
	File(String(cddbDir).Append(delimiter).Append(record.recordID.Replace("/", delimiter))).Delete();
	Directory(String(cddbDir).Append(delimiter).Append(record.recordID.Head(record.recordID.Find("/")))).Delete();
	Directory(cddbDir).Delete();
	Directory(scratch).Delete();

	Check(!Directory(scratch).Exists(), "CDDB submit test leaves no files");

	config->cacheDir = cacheDir;
}

/* The revision and category that the local database writes apply to
 * that database only. The queue gets the record with its own revision,
 * but only while the remote database is on.
 */
static Void CheckSubmitRevisions(AS::MetadataComponent *component, const RecordData &record)
{
	Config	*config	   = Config::Get();
	String	 delimiter = Directory::GetDirectoryDelimiter();
	String	 cacheDir  = config->cacheDir;
	String	 scratch   = GUI::Application::GetApplicationDirectory().Append("cddb-submit-revisions");
	String	 localDir  = String(scratch).Append(delimiter).Append("local");
	String	 localFile = String(localDir).Append(delimiter).Append("data").Append(delimiter).Append("3404f606");

	Directory(String(localDir).Append(delimiter).Append("data")).Create();

	{
		OutStream	 out(STREAM_FILE, localFile, OS_REPLACE);

		out.OutputString(ReadRecord("3404f606").Replace("# Revision: 0\n", "# Revision: 7\n"));
	}

	config->cacheDir = String(scratch).Append(delimiter).Append("cache").Append(delimiter);

	config->SetStringValue("freedb", "Directory", String(localDir).Append(delimiter));
	config->SetIntValue("freedb", "EnableLocalCDDB", True);
	config->SetIntValue("freedb", "EnableRemoteCDDB", True);
	config->SetIntValue("freedb", "QueueSubmits", True);

	Check(component->Submit(record), "CDDB submit to the local database and the queue");
	Check(CountText(ReadFile(localFile), "# Revision: 8\n") == 1, "local database raises its own revision");

	{
		CDDBBatch	 batch(config);

		Check(batch.GetSubmits().Length() == 1 && batch.GetSubmits().GetFirst().revision == 1, "queued record keeps its own revision");

		while (batch.GetSubmits().Length() > 0) batch.DeleteSubmit(batch.GetSubmits().GetFirst());
	}

	/* Without the remote database, a submit writes the local database
	 * only and leaves the queue alone.
	 */
	config->SetIntValue("freedb", "EnableRemoteCDDB", False);

	Check(component->Submit(record), "CDDB submit to the local database only");
	Check(CDDBBatch(config).GetSubmits().Length() == 0, "CDDB submit without the remote database is not queued");

	config->SetIntValue("freedb", "EnableLocalCDDB", False);
	config->SetIntValue("freedb", "QueueSubmits", False);

	config->cacheDir = cacheDir;

	String	 cacheCDDB = String(scratch).Append(delimiter).Append("cache").Append(delimiter).Append("cddb");

	File(localFile).Delete();
	File(String(cacheCDDB).Append(delimiter).Append("submits.xml")).Delete();
	File(String(cacheCDDB).Append(delimiter).Append("data").Append(delimiter).Append("3404f606")).Delete();
	Directory(String(cacheCDDB).Append(delimiter).Append("data")).Delete();
	Directory(cacheCDDB).Delete();
	Directory(String(scratch).Append(delimiter).Append("cache")).Delete();
	Directory(String(localDir).Append(delimiter).Append("data")).Delete();
	Directory(localDir).Delete();
	Directory(scratch).Delete();

	Check(!Directory(scratch).Exists(), "submit revision test leaves no files");
}

/* A record of an inexact match goes to the cache with the revision -1.
 * A later query that finds it in the cache gives an inexact match too,
 * so that an exact match of another provider comes first.
 */
static Void CheckCachedFuzzyRecord(AS::MetadataComponent *component)
{
	Config	*config	   = Config::Get();
	String	 delimiter = Directory::GetDirectoryDelimiter();
	String	 cacheDir  = config->cacheDir;
	String	 scratch   = GUI::Application::GetApplicationDirectory().Append("cddb-fuzzy-cache");
	String	 dataDir   = String(scratch).Append(delimiter).Append("cddb").Append(delimiter).Append("data");
	String	 file	   = String(dataDir).Append(delimiter).Append("54123116");

	Directory(dataDir).Create();

	{
		OutStream	 out(STREAM_FILE, file, OS_REPLACE);

		out.OutputString(ReadRecord("54123116").Replace("# Revision: 2\n", "# Revision: -1\n"));
	}

	config->cacheDir = String(scratch).Append(delimiter);

	RecordData		 known;
	Array<MetadataMatch>	 matches;

	known.disc.offsets = offsetsArIS;

	Check(component->Query(known, matches) == METADATA_QUERY_RESULT_FUZZY, "CDDB query gives a cached inexact record as inexact");
	Check(matches.Length() == 1 && matches.GetFirst().fuzzy, "cached inexact record: match is inexact");

	RecordData	 record;

	Check(component->Read("data/54123116", record) && record.tracks.Length() == 22, "cached inexact record: read");

	config->cacheDir = cacheDir;

	File(file).Delete();
	Directory(dataDir).Delete();
	Directory(String(scratch).Append(delimiter).Append("cddb")).Delete();
	Directory(scratch).Delete();

	Check(!Directory(scratch).Exists(), "cached inexact record test leaves no files");
}

static Void CheckComponent()
{
	Config		*config = Config::Get();

	config->SetIntValue("freedb", "EnableCDDBCache", True);
	config->SetIntValue("freedb", "EnableLocalCDDB", False);
	config->SetIntValue("freedb", "EnableRemoteCDDB", False);

	AS::Registry		&boca	   = AS::Registry::Get();
	AS::MetadataComponent	*component = (AS::MetadataComponent *) boca.CreateComponentByID("cddb-metadata");

	Check(component != NIL, "CDDB component exists");

	if (component == NIL) return;

	component->SetConfiguration(config);

	Check(component->GetType() == COMPONENT_TYPE_METADATA, "CDDB component type");
	Check(component->GetQueryKeys() == METADATA_QUERY_KEY_TOC, "CDDB query keys");
	Check(component->GetSubmitData() == METADATA_SUBMIT_DATA_RECORD, "CDDB submit data");
	Check(component->GetSubmitMethod() == METADATA_SUBMIT_BY_PROVIDER, "CDDB submit method");

	/* A disc in the cache.
	 */
	RecordData		 known;
	Array<MetadataMatch>	 matches;

	known.disc.offsets = offsets49HH;

	Check(component->Query(known, matches) == METADATA_QUERY_RESULT_SINGLE, "CDDB query finds the cached disc");
	Check(matches.Length() == 1, "CDDB query returns one match");

	if (matches.Length() == 1)
	{
		Check(matches.GetFirst().recordID == "data/3404f606", "CDDB match record ID");
		Check(matches.GetFirst().title == "(data) Ettella Diamant / Ettella Diamant", "CDDB match title");
	}

	RecordData	 record;

	Check(component->Read("data/3404f606", record), "CDDB read");
	Check(record.provider == "cddb-metadata" && record.recordID == "data/3404f606", "CDDB record identity");
	Check(record.disc.album == "Ettella Diamant" && record.disc.year == 2004, "CDDB record disc fields");
	Check(record.tracks.Length() == 6, "CDDB record tracks");

	if (record.tracks.Length() == 6) Check(record.tracks.GetNth(5).title == "Smog" && record.tracks.GetNth(5).track == 6, "CDDB record track 6");

	/* A disc that is nowhere.
	 */
	RecordData	 unknown;

	unknown.disc.offsets = offsetsLwHl;

	Check(component->Query(unknown, matches) == METADATA_QUERY_RESULT_NONE, "CDDB query for an unknown disc");
	Check(matches.Length() == 0, "no matches for an unknown disc");

	CheckCachedFuzzyRecord(component);
	CheckSubmitWithLocalError(component, record);
	CheckSubmitRevisions(component, record);

	boca.DeleteComponent(component);
}

/* Records name cover art in comment lines. They must survive the local
 * cache and the conversion, but not be part of a submit.
 */
static const char	*release1 = "8763f781-57b1-4c84-90da-5cb7180873da";
static const char	*release2 = "95ade33a-58ff-4466-9d12-239dcdba0ccc";

static Void CheckCoverArtRecord()
{
	String	 record = "# xmcd\n# \n# Track frame offsets:\n#     150\n#     18645\n# \n# Disc length: 505\n# \n# Revision: 3\n# Submitted via: CDex 1.51\n"
			  "# Cover: https://coverartarchive.org/release/8763f781-57b1-4c84-90da-5cb7180873da/38592060423-500.jpg\n"
			  "# Artid: 8763f781-57b1-4c84-90da-5cb7180873da\n"
			  "# Cover: https://coverartarchive.org/release/8763f781-57b1-4c84-90da-5cb7180873da/38592060423-500.jpg\n"
			  "# Artid: 95ADE33A-58FF-4466-9D12-239DCDBA0CCC\n"
			  "# Cover: http://example.com/image.jpg?a=b\n"
			  "# Artid: ../../other\n"
			  "# \nDISCID=0c01f702\nDTITLE=Artist / Album\nDYEAR=2005\nDGENRE=Rock\nTTITLE0=One\nTTITLE1=Two\nEXTD=\nEXTT0=\nEXTT1=\nPLAYORDER=\n";
	String	 expected = String(release1).Append("/38592060423|").Append(release2);

	CDDBInfo	 cddbInfo;

	Check(CDDBRecords::ParseCDDBRecord(record, cddbInfo), "cover art: parse record");
	Check(Join(cddbInfo.coverArt) == expected, "cover art: IDs in record");
	Check(cddbInfo.trackOffsets.Length() == 2 && cddbInfo.dTitle == "Album" && cddbInfo.revision == 3, "cover art: other fields of record");

	/* Copy and reset.
	 */
	CDDBInfo	 copy;

	copy = cddbInfo;
	copy = cddbInfo;

	Check(Join(copy.coverArt) == expected, "cover art: copy");

	copy.Reset();

	Check(copy.coverArt.Length() == 0, "cover art: reset");

	/* Local files have the lines, submits do not.
	 */
	CDDBInfo	 local;

	CDDBRecords::ParseCDDBRecord(CDDBRecords::FormatCDDBRecord(cddbInfo, True), local);

	Check(Join(local.coverArt) == expected, "cover art: local record");

	String	 submit = CDDBRecords::FormatCDDBRecord(cddbInfo);

	Check(!submit.Contains("Cover") && !submit.Contains("Artid"), "cover art: not in submits");

	/* Conversion.
	 */
	RecordData	 data;
	Info		 disc;

	disc.offsets = "2+96+48D5+9402";

	CDDBConvert::ToRecordData(cddbInfo, disc, data);

	Check(Join(CDDBConvert::GetCoverArt(data)) == expected, "cover art: IDs from conversion");

	CDDBConvert::FromRecordData(data, copy);

	Check(Join(copy.coverArt) == expected, "cover art: conversion back");
}

/* The listing of a release at the Cover Art Archive.
 */
static Void CheckCoverArtListing()
{
	String::InputFormat	 inputFormat("UTF-8");

	InStream		 in(STREAM_FILE, GetDataPath("coverart/release.json"), IS_READ);
	Buffer<UnsignedByte>	 buffer(in.Size());

	in.InputData(buffer, buffer.Size());

	JSON			 listing;
	Array<MetadataPicture>	 pictures;

	Check(JSON::Parse(buffer, listing), "cover art: parse JSON");
	Array<String>		 types;

	types.Add("Front");
	types.Add("Booklet");

	Check(CDDBCoverArt::ParseListing(listing, release1, types, pictures), "cover art: parse listing");
	Check(pictures.Length() == 5, "cover art: number of pictures");

	if (pictures.Length() == 5)
	{
		/* The preferred front cover is second in the file.
		 */
		Check(pictures.GetNth(0).type == 3 && pictures.GetNth(0).pictureID == String(release1).Append("/38592060423"), "cover art: front cover with numeric ID");
		Check(pictures.GetNth(0).sizes.Length() == 3 && pictures.GetNth(0).GetBestSize(1000) == 1200, "cover art: sizes");
		Check(pictures.GetNth(1).type == 5 && pictures.GetNth(1).description == "Seite 1 \"\u00FC\"", "cover art: booklet with comment");
		Check(pictures.GetNth(2).type == 4 && pictures.GetNth(2).pictureID.EndsWith("/829521843"), "cover art: back cover with string ID");
		Check(pictures.GetNth(2).sizes.Length() == 2 && pictures.GetNth(2).GetBestSize(1200) == METADATA_PICTURE_SIZE_ORIGINAL, "cover art: old size names");
		Check(pictures.GetNth(3).type == 6 && pictures.GetNth(4).type == 0, "cover art: medium and other type");
		Check(pictures.GetNth(4).description == "Obi", "cover art: type name as description");

		/* The back cover has the type Front too, but is not the front cover.
		 */
		Check(pictures.GetNth(0).selected && pictures.GetNth(1).selected, "cover art: selected types");
		Check(!pictures.GetNth(2).selected && !pictures.GetNth(3).selected && !pictures.GetNth(4).selected, "cover art: types not selected");
	}

	types.Add("Poster");

	Check(CDDBCoverArt::CountSelectedTypes(listing, types) == 2, "cover art: count selected types");

	types.Add("Back");
	types.Add("Obi");

	Check(CDDBCoverArt::CountSelectedTypes(listing, types) == 4, "cover art: count more selected types");

	/* Images with special types.
	 */
	struct
	{
		const char	*image;
		const char	*types;
		Bool		 selected;
	} images[] =
	{
		{ "\"front\": true,  \"types\": [\"Front\"]",			"Front,Back",		True  },
		{ "\"front\": true,  \"types\": [\"Front\"]",			"",			False },
		{ "\"front\": true,  \"types\": [\"Front\", \"Watermark\"]",	"Front",		True  },
		{ "\"front\": false, \"types\": [\"Front\", \"Watermark\"]",	"Front",		True  },
		{ "\"front\": false, \"types\": [\"Medium\", \"Watermark\"]",	"Medium",		False },
		{ "\"front\": false, \"types\": [\"Front\", \"Watermark\"]",	"Medium,Watermark",	True  },
		{ "\"front\": false, \"types\": [\"Raw/Unedited\", \"Obi\"]",	"Obi",			False },
		{ "\"front\": false, \"types\": [\"Raw/Unedited\"]",		"Raw/Unedited",		True  },
		{ "\"front\": false, \"types\": [\"Back\", \"Spine\"]",		" Spine ",		True  },
		{ "\"front\": false, \"types\": []",				"Other",		True  },
		{ "\"front\": false, \"types\": [\"New type\"]",		"Other",		True  },
		{ "\"front\": false, \"types\": [\"New type\"]",		"Front",		False }
	};

	for (Int i = 0; i < (Int) (sizeof(images) / sizeof(images[0])); i++)
	{
		const Array<String>	&names = String(images[i].types).Explode(",");

		types.RemoveAll();
		pictures.RemoveAll();

		foreach (const String &name, names) types.Add(name.Trim());

		JSON	 single;

		Check(JSON::Parse(String("{\"images\": [{\"id\": 1, ").Append(images[i].image).Append("}]}"), single) &&
		      CDDBCoverArt::ParseListing(single, release1, types, pictures) && pictures.Length() == 1 && pictures.GetFirst().selected == images[i].selected, String("cover art: selection ").Append(String::FromInt(i)));
	}

	/* A release with several scans of its covers.
	 */
	const char	*covers = "{\"images\": ["
				  "{\"id\": 1, \"types\": [\"Front\", \"Booklet\"]}, "
				  "{\"id\": 2, \"types\": [\"Front\", \"Booklet\"], \"front\": true}, "
				  "{\"id\": 3, \"types\": [\"Front\", \"Booklet\", \"Obi\", \"Matrix/Runout\"]}, "
				  "{\"id\": 4, \"types\": [\"Front\", \"Back\", \"Obi\", \"Spine\"], \"back\": true}, "
				  "{\"id\": 5, \"types\": [\"Back\", \"Other\", \"Raw/Unedited\"]}, "
				  "{\"id\": 6, \"types\": [\"Booklet\"]}, {\"id\": 7, \"types\": [\"Booklet\"]}, {\"id\": 8, \"types\": [\"Medium\"]}]}";

	/* The expected pictures as image ID and picture type.
	 */
	struct
	{
		const char	*types;
		const char	*expected;
		Int		 numTypes;
	} selections[] =
	{
		{ "Front,Back",		"2:3 4:4",		2 },
		{ "Back",		"4:4",			1 },
		{ "Front,Back,Booklet",	"2:3 4:4 6:5 7:5",	3 },
		{ "Booklet",		"2:3 6:5 7:5",		1 },
		{ "Front,Obi",		"2:3 3:0 4:4",		2 },
		{ "Other",		"",			0 },
		{ "Other,Raw/Unedited",	"5:0",			2 },
		{ "Medium,Poster",	"8:6",			1 }
	};

	JSON		 release;

	Check(JSON::Parse(covers, release), "cover art: parse covers");

	for (Int i = 0; i < (Int) (sizeof(selections) / sizeof(selections[0])); i++)
	{
		const Array<String>	&names = String(selections[i].types).Explode(",");

		types.RemoveAll();
		pictures.RemoveAll();

		foreach (const String &name, names) types.Add(name);

		CDDBCoverArt::ParseListing(release, release1, types, pictures);

		Array<String>	 result;

		foreach (const MetadataPicture &picture, pictures)
		{
			if (picture.selected) result.Add(picture.pictureID.Tail(1).Append(":").Append(String::FromInt(picture.type)));

			if (picture.selected && picture.pictureID.EndsWith("/3")) Check(picture.description == "Obi", "cover art: selected type as description");
		}

		Check(pictures.Length() == 8 && pictures.GetFirst().pictureID.EndsWith("/2") && String::Implode(result, " ") == selections[i].expected, String("cover art: ").Append(selections[i].types).Append(" gives ").Append(String::Implode(result, " ")));
		Check(CDDBCoverArt::CountSelectedTypes(release, types) == selections[i].numTypes, String("cover art: number of types for ").Append(selections[i].types));
	}

	/* Without flags, the first good image is the cover.
	 */
	types.RemoveAll();
	pictures.RemoveAll();

	types.Add("Front");

	Check(JSON::Parse("{\"images\": [{\"id\": 1, \"types\": [\"Front\", \"Watermark\"]}, {\"id\": 2, \"types\": [\"Front\"]}, {\"id\": 3, \"types\": [\"Front\"]}]}", release) &&
	      CDDBCoverArt::ParseListing(release, release1, types, pictures) && pictures.Length() == 3, "cover art: listing without flags");

	if (pictures.Length() == 3) Check(pictures.GetNth(0).pictureID.EndsWith("/2") && pictures.GetNth(0).selected && !pictures.GetNth(1).selected && !pictures.GetNth(2).selected, "cover art: cover without flags");

	Check(CoverArtArchive::GetTypes().Length() == 18, "cover art: list of types");

	/* Text that is no listing.
	 */
	JSON	 other;

	Check(!JSON::Parse(Buffer<UnsignedByte>(), other), "cover art: empty JSON");
	Check(!JSON::Parse("{\"images\": [", other), "cover art: truncated JSON");
	Check(!JSON::Parse("<html>", other), "cover art: HTML instead of JSON");
	Check(JSON::Parse("{\"images\": 5}", other) && !CDDBCoverArt::ParseListing(other, release1, types, pictures), "cover art: JSON without images");

	/* IDs that would change the request path.
	 */
	String	 releaseID;
	String	 imageID;

	Check(!CDDBCoverArt::ParseID(String(release1).Append("/../1"), releaseID, imageID), "cover art: bad image ID");
	Check(!CDDBCoverArt::ParseID(String(release1).Append("/"), releaseID, imageID), "cover art: empty image ID");
	Check(!CDDBCoverArt::ParseID("8763f781/1", releaseID, imageID), "cover art: bad release ID");
}

/* The component must not send requests for a record without cover art,
 * or if the lookup is turned off.
 */
static Void CheckCoverArtComponent()
{
	Config			*config	   = Config::Get();
	AS::Registry		&boca	   = AS::Registry::Get();
	AS::MetadataComponent	*component = (AS::MetadataComponent *) boca.CreateComponentByID("cddb-metadata");

	if (component == NIL) return;

	/* Nothing listens at this address.
	 */
	config->SetStringValue("freedb", "CoverArtArchiveURL", "http://127.0.0.1:9/");
	component->SetConfiguration(config);

	RecordData		 record;
	Array<MetadataPicture>	 pictures;
	Picture			 picture;

	Check(component->CanReadPictures(), "cover art: on by default");
	Check(component->QueryPictures(record, pictures) && pictures.Length() == 0, "cover art: record without IDs");

	record.extensions.Add(String("COVERART=").Append(release2));

	Check(!component->QueryPictures(record, pictures) && component->GetErrorString() != NIL, "cover art: server not reachable");

	/* A cover named in the record is used without the listing.
	 */
	record.extensions.Add(String("COVERART=").Append(release1).Append("/38592060423"));

	Check(component->QueryPictures(record, pictures) && pictures.Length() == 1, "cover art: named cover without listing");
	Check(pictures.Length() == 1 && pictures.GetFirst().preferredSize == 500, "cover art: default size");

	/* The size is a setting of this component.
	 */
	config->SetIntValue("MusicBrainz", "AlbumArtSize", 250);
	config->SetIntValue("freedb", "AlbumArtSize", 1200);
	component->SetConfiguration(config);

	Check(component->QueryPictures(record, pictures) && pictures.Length() == 1 && pictures.GetFirst().preferredSize == 1200, "cover art: configured size");

	Check(pictures.Length() == 1 && pictures.GetFirst().selected, "cover art: front cover selected by default");

	config->SetStringValue("freedb", "AlbumArtTypes", "Back,Booklet");
	component->SetConfiguration(config);

	Check(component->QueryPictures(record, pictures) && pictures.Length() == 1 && !pictures.GetFirst().selected, "cover art: front cover not selected");

	config->SetStringValue("freedb", "AlbumArtTypes", "Front,Back");
	config->SetIntValue("freedb", "AlbumArtSize", METADATA_PICTURE_SIZE_ORIGINAL);
	component->SetConfiguration(config);

	Check(component->QueryPictures(record, pictures) && pictures.Length() == 1 && pictures.GetFirst().preferredSize == METADATA_PICTURE_SIZE_ORIGINAL, "cover art: original size");

	Check(!component->ReadPicture(String(release1).Append("/38592060423"), 250, picture), "cover art: picture not reachable");
	Check(!component->ReadPicture("other", 250, picture), "cover art: bad picture ID");

	config->SetIntValue("freedb", "EnableCoverArtLookup", False);
	component->SetConfiguration(config);

	Check(!component->CanReadPictures(), "cover art: turned off");
	Check(component->QueryPictures(record, pictures) && pictures.Length() == 0, "cover art: no pictures if turned off");

	boca.DeleteComponent(component);
}

/* Pictures in the cache need no request. The oldest ones are deleted if
 * the cache gets too large.
 */
static Void CheckCoverArtCache()
{
	Config			*config	   = Config::Get();
	AS::Registry		&boca	   = AS::Registry::Get();
	AS::MetadataComponent	*component = (AS::MetadataComponent *) boca.CreateComponentByID("cddb-metadata");

	if (component == NIL) return;

	String			 delimiter = Directory::GetDirectoryDelimiter();
	String			 scratch   = GUI::Application::GetApplicationDirectory().Append("cddb-coverart-test");
	String			 cacheDir  = config->cacheDir;

	config->cacheDir = String(scratch).Append(delimiter);

	Directory(CoverArtCache::GetDirectory()).Empty();

	/* The server of the last test, which does not answer.
	 */
	component->SetConfiguration(config);

	Buffer<UnsignedByte>	 jpeg(1000);
	Buffer<UnsignedByte>	 data;
	Picture			 picture;
	String			 pictureID = String(release1).Append("/38592060423");

	for (Int i = 0; i < jpeg.Size(); i++) jpeg[i] = i & 0xFF;

	jpeg[0] = 0xFF;
	jpeg[1] = 0xD8;

	Check(!CoverArtCache::Read(release1, "38592060423", 250, data), "cover art cache: empty");
	Check(!component->ReadPicture(pictureID, 250, picture), "cover art cache: picture not reachable");
	Check(Directory(CoverArtCache::GetDirectory()).GetFiles().Length() == 0, "cover art cache: failed download is not kept");

	Check(CoverArtCache::Write(release1, "38592060423", 250, jpeg), "cover art cache: write");
	Check(CoverArtCache::Write(release1, "38592060423", 250, jpeg), "cover art cache: write again");
	Check(Directory(CoverArtCache::GetDirectory()).GetFiles().Length() == 1, "cover art cache: one file");

	Check(component->ReadPicture(pictureID, 250, picture), "cover art cache: read without server");
	Check(picture.mime == "image/jpeg" && picture.data.Size() == jpeg.Size() && memcmp(picture.data, jpeg, jpeg.Size()) == 0, "cover art cache: same picture");
	Check(!component->ReadPicture(pictureID, 500, picture), "cover art cache: other size");
	Check(!component->ReadPicture(pictureID, METADATA_PICTURE_SIZE_ORIGINAL, picture), "cover art cache: original size");

	/* A damaged file is not used and gets replaced.
	 */
	Buffer<UnsignedByte>	 damaged(100);

	damaged.Zero();

	Check(CoverArtCache::Write(release1, "38592060423", 250, damaged) && !component->ReadPicture(pictureID, 250, picture), "cover art cache: damaged file");
	Check(CoverArtCache::Write(release1, "38592060423", 250, jpeg) && component->ReadPicture(pictureID, 250, picture), "cover art cache: replace damaged file");

	/* Four pictures of 1000 bytes with a limit of 3000 leave the two
	 * newest ones. The oldest one is not the first by name.
	 */
	static const char	*images[] = { "1", "2", "3" };
	static const Int	 years[]  = { 2012, 2010, 2011 };

	for (Int i = 0; i < 3; i++)
	{
		CoverArtCache::Write(release2, images[i], 500, jpeg);

		DateTime	 time;

		time.SetYMD(years[i], 6, 15);
		time.SetHMS(12, 0, 0);

		File(CoverArtCache::GetDirectory().Append(release2).Append("-").Append(images[i]).Append("-500")).SetWriteTime(time);
	}

	CoverArtCache::Limit(4000);

	Check(Directory(CoverArtCache::GetDirectory()).GetFiles().Length() == 4, "cover art cache: nothing deleted within the limit");

	CoverArtCache::Limit(3000);

	Check(!CoverArtCache::Read(release2, "2", 500, data) && !CoverArtCache::Read(release2, "3", 500, data), "cover art cache: oldest pictures deleted");
	Check(CoverArtCache::Read(release2, "1", 500, data) && CoverArtCache::Read(release1, "38592060423", 250, data), "cover art cache: newest pictures kept");

	CoverArtCache::Limit(0);

	Check(Directory(CoverArtCache::GetDirectory()).GetFiles().Length() == 0, "cover art cache: all deleted");

	Directory(CoverArtCache::GetDirectory()).Delete();
	Directory(scratch).Delete();

	config->cacheDir = cacheDir;

	boca.DeleteComponent(component);
}

Int smooth::Main()
{
	/* Load the fre:ac components, as fre:ac does.
	 */
	BoCA::Init("fre:ac");

	Config::Get()->SetSaveSettingsOnExit(False);

	CheckDiscIDs();
	CheckParse();
	CheckConversion();
	CheckConversionMCDI();
	CheckEXTTRoundTrip();
	CheckCache();
	CheckLocalSubmit();
	CheckCacheRewrite();
	CheckComponent();
	CheckCoverArtRecord();
	CheckCoverArtListing();
	CheckCoverArtComponent();
	CheckCoverArtCache();

	return CheckSummary();
}
