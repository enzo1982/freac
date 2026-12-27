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

#include "coverartarchive.h"
#include "coverartcache.h"

Threads::Mutex	 BoCA::CoverArtArchive::mutex;
Array<String>	 BoCA::CoverArtArchive::listingURLs;
Array<JSON>	 BoCA::CoverArtArchive::listings;

const String	 BoCA::CoverArtArchive::DefaultServer	= "https://coverartarchive.org";

static const char	*ReleasePath	 = "/release/";

/* The archive can be slow to answer. A single request that takes longer
 * than this is given up, so that it does not hold up the conversion.
 */
static const Int	 RequestTimeout	 = 30000;	// Milliseconds.

/* Picture types, as in ID3v2 tags.
 */
static const Int	 TypeOther	 = 0;
static const Int	 TypeFrontCover	 = 3;
static const Int	 TypeBackCover	 = 4;
static const Int	 TypeBooklet	 = 5;
static const Int	 TypeMedium	 = 6;

BoCA::CoverArtArchive::CoverArtArchive(const String &iServer, const String &iProtocolName, Callback0<Bool> *iCancel)
{
	server	     = iServer.Trim();
	protocolName = iProtocolName;
	cancel	     = iCancel;

	startTime    = 0;

	if (server == NIL) server = DefaultServer;

	while (server.EndsWith("/")) server = server.Head(server.Length() - 1);
}

BoCA::CoverArtArchive::~CoverArtArchive()
{
}

/* The name and version of the application, such as freac/1.1.7, with
 * the address of its web site.
 */
String BoCA::CoverArtArchive::GetUserAgent()
{
	String	 name	 = Application::Get()->getClientName.Call();
	String	 version = Application::Get()->getClientVersion.Call();

	if (name == NIL)	     name    = "fre:ac";

	if (version.Contains(" "))   version = version.Head(version.Find(" "));
	if (version.StartsWith("v")) version = version.Tail(version.Length() - 1);
	if (version == NIL)	     version = "unknown";

	return name.Replace(":", NIL).Replace(" ", NIL).Append("/").Append(version).Append(" ( https://www.freac.org/ )");
}

static Bool IsReleaseID(const String &id)
{
	if (id.Length() != 36) return False;

	for (Int i = 0; i < id.Length(); i++)
	{
		if (i == 8 || i == 13 || i == 18 || i == 23)
		{
			if (id[i] != '-') return False;
		}
		else if (!((id[i] >= '0' && id[i] <= '9') || (id[i] >= 'a' && id[i] <= 'f')))
		{
			return False;
		}
	}

	return True;
}

static Bool IsImageID(const String &id)
{
	if (id == NIL || id.Length() > 20) return False;

	for (Int i = 0; i < id.Length(); i++) if (id[i] < '0' || id[i] > '9') return False;

	return True;
}

/* Split an ID into release and image. The image is NIL if the ID has
 * none. Returns False if the ID is not valid.
 */
Bool BoCA::CoverArtArchive::ParseID(const String &id, String &releaseID, String &imageID)
{
	Int	 slash = id.Find("/");

	releaseID = (slash >= 0 ? id.Head(slash) : id).ToLower();
	imageID	  = slash >= 0 ? id.Tail(id.Length() - slash - 1) : String();

	return IsReleaseID(releaseID) && (slash < 0 || IsImageID(imageID));
}

static Bool Contains(const Array<String> &list, const String &value)
{
	foreach (const String &entry, list) if (entry == value) return True;

	return False;
}

const Array<String> &BoCA::CoverArtArchive::GetTypes()
{
	static const char	*names[] = { "Front", "Back", "Booklet", "Medium", "Tray", "Obi", "Spine", "Track", "Liner", "Sticker", "Poster",
					     "Matrix/Runout", "Top", "Bottom", "Panel", "Watermark", "Raw/Unedited", "Other", NIL };

	static Array<String>	 types;

	Threads::Lock	 lock(mutex);

	if (types.Length() == 0) for (Int i = 0; names[i] != NIL; i++) types.Add(names[i]);

	return types;
}

Void BoCA::CoverArtArchive::SelectTypes(const String &names)
{
	types.RemoveAll();

	const Array<String>	&list = names.Explode(",");

	foreach (const String &name, list) if (name.Trim() != NIL) types.Add(name.Trim());
}

Bool BoCA::CoverArtArchive::IsTypeSelected(const String &type) const
{
	return Contains(types, type);
}

static Bool HasType(const JSON &image, const String &type)
{
	const JSON	&list = image.Get("types");

	for (Int i = 0; i < list.Length(); i++) if (list.GetNth(i).GetString() == type) return True;

	return False;
}

/* Find the front or back cover of a release. That is the image with the
 * given flag, which the archive sets for the preferred one. If there is
 * none, it is the first image of that type, if possible one that is not
 * of lower quality. Returns -1 if there is no such image.
 */
static Int FindCover(const JSON &images, const String &flag, const String &type)
{
	Int	 first = -1;
	Int	 good  = -1;

	for (Int i = 0; i < images.Length(); i++)
	{
		const JSON	&image = images.GetNth(i);

		if (image.Get(flag).GetBoolean()) return i;

		if (!HasType(image, type)) continue;

		if (first < 0)									   first = i;
		if (good < 0 && !HasType(image, "Watermark") && !HasType(image, "Raw/Unedited")) good  = i;
	}

	return good >= 0 ? good : first;
}

/* Get the names of the types that an image counts as. An image without a
 * type that we know counts as Other.
 *
 * Only one image counts as Front and one as Back, as a release often has
 * several scans of its covers. Another image with one of these types does
 * not count as Booklet either, as the front cover of a CD usually is the
 * first page of the booklet too. It can be left without any type.
 */
static Void GetTypeNames(const JSON &image, Bool isFront, Bool isBack, Array<String> &names)
{
	Bool	 isExtra = !isFront && !isBack && (HasType(image, "Front") || HasType(image, "Back"));
	Bool	 isKnown = False;

	if (isFront) names.Add("Front");
	if (isBack)  names.Add("Back");

	foreach (const String &type, BoCA::CoverArtArchive::GetTypes())
	{
		if (!HasType(image, type)) continue;

		isKnown = True;

		if (type != "Front" && type != "Back" && !(isExtra && type == "Booklet")) names.Add(type);
	}

	if (!isKnown && names.Length() == 0) names.Add("Other");
}

/* Check if the user wants an image with the given types. One of them must
 * be selected.
 *
 * Watermark and Raw/Unedited do not say what an image shows, but that it
 * is of lower quality, often next to a better one. Such an image is only
 * used if that type is selected, unless it is the front or back cover.
 */
static Bool IsImageSelected(const Array<String> &names, const Array<String> &selected)
{
	Bool	 found = False;

	foreach (const String &name, names)
	{
		if (!Contains(selected, name)) continue;

		if (name == "Front" || name == "Back") return True;

		found = True;
	}

	foreach (const String &name, names)
	{
		if ((name == "Watermark" || name == "Raw/Unedited") && !Contains(selected, name)) return False;
	}

	return found;
}

/* Get the picture type for the types of an image. An image can have
 * several types, so check the most important ones first.
 */
static Int GetPictureType(const Array<String> &names)
{
	if (Contains(names, "Front"))	return TypeFrontCover;
	if (Contains(names, "Back"))	return TypeBackCover;
	if (Contains(names, "Booklet")) return TypeBooklet;
	if (Contains(names, "Medium"))	return TypeMedium;

	return TypeOther;
}

/* Convert the listing of a release to a list of pictures. The preferred
 * front cover comes first, the others keep their order. Pictures with
 * other types than the given ones are marked as not selected. Returns
 * False if this is not a listing.
 */
Bool BoCA::CoverArtArchive::ParseListing(const JSON &listing, const String &releaseID, const Array<String> &selected, Array<MetadataPicture> &pictures)
{
	const JSON	&images = listing.Get("images");

	if (!images.IsArray()) return False;

	Int	 front = FindCover(images, "front", "Front");
	Int	 back  = FindCover(images, "back", "Back");

	for (Int i = 0; i < images.Length(); i++)
	{
		const JSON	&image = images.GetNth(i);
		const JSON	&id    = image.Get("id");

		/* The ID is a number in some listings and a string in others.
		 */
		String		 imageID = id.IsNumber() ? Number((Int64) id.GetNumber()).ToIntString() : id.GetString();

		if (!IsImageID(imageID)) continue;

		Array<String>	 names;

		GetTypeNames(image, i == front, i == back, names);

		MetadataPicture	 picture;

		picture.pictureID   = String(releaseID).Append("/").Append(imageID);
		picture.type	    = GetPictureType(names);
		picture.description = image.Get("comment").GetString();
		picture.selected    = IsImageSelected(names, selected);

		/* Tags have no matching type for an obi or a poster, for
		 * example, so keep the name in the description, if possible
		 * that of a selected type.
		 */
		if (picture.type == TypeOther && picture.description == NIL)
		{
			String	 typeName = names.GetFirst();

			for (Int j = names.Length() - 1; j >= 0; j--) if (Contains(selected, names.GetNth(j))) typeName = names.GetNth(j);

			if (typeName != "Other") picture.description = typeName;
		}

		/* Older listings have only the names small and large.
		 */
		const JSON	&thumbnails = image.Get("thumbnails");

		if (thumbnails.Has("250") || thumbnails.Has("small")) picture.sizes.Add(250);
		if (thumbnails.Has("500") || thumbnails.Has("large")) picture.sizes.Add(500);
		if (thumbnails.Has("1200"))			      picture.sizes.Add(1200);

		if (i == front) pictures.InsertAtPos(0, picture);
		else		pictures.Add(picture);
	}

	return True;
}

/* Count how many of the selected types the images of a listing have.
 */
Int BoCA::CoverArtArchive::CountSelectedTypes(const JSON &listing, const Array<String> &selected)
{
	const JSON	&images = listing.Get("images");
	Int		 front	= FindCover(images, "front", "Front");
	Int		 back	= FindCover(images, "back", "Back");
	Array<String>	 found;

	for (Int i = 0; i < images.Length(); i++)
	{
		Array<String>	 names;

		GetTypeNames(images.GetNth(i), i == front, i == back, names);

		if (!IsImageSelected(names, selected)) continue;

		foreach (const String &name, names) if (Contains(selected, name) && !Contains(found, name)) found.Add(name);
	}

	return found.Length();
}

/* Set the preferred size of pictures to the best one for the size that
 * the user chose.
 */
Void BoCA::CoverArtArchive::SetPreferredSize(Array<MetadataPicture> &pictures, Int size)
{
	for (Int i = 0; i < pictures.Length(); i++)
	{
		MetadataPicture	&picture = pictures.GetNthReference(i);

		picture.preferredSize = picture.GetBestSize(size);
	}
}

/* The MIME type of image data, or NIL if it is no supported image. The
 * original of a booklet can be a PDF file, for example.
 */
String BoCA::CoverArtArchive::GetMIMEType(const Buffer<UnsignedByte> &data)
{
	if (data.Size() < 16) return NIL;

	if (data[0] == 0xFF && data[1] == 0xD8) return "image/jpeg";

	if (data[0] == 0x89 && data[1] == 'P' && data[2] == 'N' && data[3] == 'G') return "image/png";

	return NIL;
}

/* Called while a request runs. Stop it on cancel or timeout.
 */
Bool BoCA::CoverArtArchive::IsStopped()
{
	return IsCanceled() || S::System::System::Clock() - startTime > (UnsignedInt64) RequestTimeout;
}

/* Send a request. Returns the HTTP status or 0 if there was no answer.
 */
Int BoCA::CoverArtArchive::Get(const String &path, Buffer<UnsignedByte> &result)
{
	if (IsCanceled()) return 0;

	Protocol	*protocol = Protocol::Get(protocolName);
	String		 url	  = String(server).Append(path);

	protocol->Write(String("Cover art: GET ").Append(url));

	Net::Protocols::HTTP	 http(url);

	/* The archive asks clients for their name and version.
	 */
	http.SetHeaderField("User-Agent", GetUserAgent());

	SetupRequest(http);

	/* The protocol connects a constant False; replace it.
	 */
	http.doCancelDownload.DisconnectAll();
	http.doCancelDownload.Connect(&CoverArtArchive::IsStopped, this);

	startTime = S::System::System::Clock();

	if (http.DownloadToBuffer(result) == Error())
	{
		if (IsCanceled()) protocol->Write(String("Cover art: Canceled ").Append(url));
		else		  protocol->Write(String("Cover art: Error downloading ").Append(url), MessageTypeWarning);

		return 0;
	}

	Int	 status = http.GetResponseHeaderField("Status-Code").ToInt();

	protocol->Write(String("Cover art: Status ").Append(String::FromInt(status)));

	return status;
}

/* Get the listing of a release. Listings are kept, as they are needed
 * for the preview and again when the match is used. Returns the HTTP
 * status, 0 if there was no usable answer.
 */
Int BoCA::CoverArtArchive::GetListing(const String &releaseID, JSON &listing)
{
	String	 path = String(ReleasePath).Append(releaseID);
	String	 url  = String(server).Append(path);

	{
		Threads::Lock	 lock(mutex);

		for (Int i = 0; i < listingURLs.Length(); i++)
		{
			if (listingURLs.GetNth(i) != url) continue;

			listing = listings.GetNth(i);

			return 200;
		}
	}

	Buffer<UnsignedByte>	 buffer;
	Int			 status = Get(path, buffer);

	if (status != 200) return status;

	if (!JSON::Parse(buffer, listing) || !listing.Get("images").IsArray()) return 0;

	Threads::Lock	 lock(mutex);

	listingURLs.Add(url);
	listings.Add(listing);

	return status;
}

/* List the pictures of a release. Returns the HTTP status, which is 404
 * if the release has no pictures, or 0 if there was no usable answer.
 */
Int BoCA::CoverArtArchive::QueryRelease(const String &releaseID, Array<MetadataPicture> &pictures)
{
	if (!IsReleaseID(releaseID)) return 0;

	JSON	 listing;
	Int	 status = GetListing(releaseID, listing);

	if (status == 200) ParseListing(listing, releaseID, types, pictures);

	return status;
}

/* Get a picture from the cache or download it. If the original is not
 * an image that tags can hold, use the largest scaled version, which is
 * always a JPEG.
 */
Bool BoCA::CoverArtArchive::ReadPicture(const String &pictureID, Int size, Picture &picture)
{
	String	 releaseID;
	String	 imageID;

	if (!ParseID(pictureID, releaseID, imageID) || imageID == NIL) return False;

	String			 path = String(ReleasePath).Append(releaseID).Append("/").Append(imageID);
	Buffer<UnsignedByte>	 buffer;

	if (size != METADATA_PICTURE_SIZE_ORIGINAL) path.Append("-").Append(String::FromInt(size));

	if (CoverArtCache::Read(releaseID, imageID, size, buffer) && GetMIMEType(buffer) != NIL)
	{
		Protocol::Get(protocolName)->Write(String("Cover art: Cached ").Append(server).Append(path));

		picture.mime = GetMIMEType(buffer);
		picture.data = buffer;

		return True;
	}

	if (Get(path, buffer) != 200) return False;

	if (GetMIMEType(buffer) == NIL)
	{
		if (size != METADATA_PICTURE_SIZE_ORIGINAL || !ReadPicture(pictureID, 1200, picture)) return False;

		/* Keep the scaled version as the original, too, so that the
		 * unusable original is not downloaded again.
		 */
		CoverArtCache::Write(releaseID, imageID, size, picture.data);

		return True;
	}

	CoverArtCache::Write(releaseID, imageID, size, buffer);

	picture.mime = GetMIMEType(buffer);
	picture.data = buffer;

	return True;
}
