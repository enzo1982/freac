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

#include "coverartcache.h"

using namespace smooth::IO;

Threads::Mutex	 BoCA::CoverArtCache::mutex;

/* The size of all files, or -1 if they were not counted yet.
 */
Int64		 BoCA::CoverArtCache::totalSize	= -1;

const Int64	 BoCA::CoverArtCache::MaxSize	= 256 * 1024 * 1024;

/* The folder of the cache, with a trailing delimiter.
 */
String BoCA::CoverArtCache::GetDirectory()
{
	return String(Config::Get()->cacheDir).Append("coverart").Append(Directory::GetDirectoryDelimiter());
}

String BoCA::CoverArtCache::GetFileName(const String &releaseID, const String &imageID, Int size)
{
	String	 fileName = GetDirectory().Append(releaseID).Append("-").Append(imageID);

	if (size != METADATA_PICTURE_SIZE_ORIGINAL) fileName.Append("-").Append(String::FromInt(size));

	return fileName;
}

/* Get a picture from the cache. The IDs become part of a file name, so
 * they must be checked before. Returns False if the picture is not there.
 */
Bool BoCA::CoverArtCache::Read(const String &releaseID, const String &imageID, Int size, Buffer<UnsignedByte> &data)
{
	Threads::Lock	 lock(mutex);

	File		 file(GetFileName(releaseID, imageID, size));

	if (!file.Exists()) return False;

	InStream	 in(STREAM_FILE, file, IS_READ);

	if (in.GetLastError() != IO_ERROR_OK || in.Size() <= 0) return False;

	Int		 bytes = in.Size();

	data.Resize(bytes);

	return in.InputData(data, bytes) == bytes;
}

/* Add a picture to the cache. This replaces a file that is damaged.
 */
Bool BoCA::CoverArtCache::Write(const String &releaseID, const String &imageID, Int size, const Buffer<UnsignedByte> &data)
{
	if (data.Size() == 0) return False;

	Threads::Lock	 lock(mutex);

	File		 file(GetFileName(releaseID, imageID, size));

	Directory(GetDirectory()).Create();

	/* Write to a temporary file first, so that the cache never has an
	 * incomplete picture. Another component or another instance can
	 * write the same picture, so the name must be unique.
	 */
	File		 temp(String(file).Append(".").Append(Number((Int64) GUI::Application::GetCurrentProcessID()).ToHexString()).Append("-").Append(Number((Int64) Threads::Thread::GetCurrentThreadID()).ToHexString()).Append(".tmp"));
	OutStream	*out = new OutStream(STREAM_FILE, temp, OS_REPLACE);

	if (out->GetLastError() == IO_ERROR_OK) out->OutputData(data, data.Size());

	delete out;

	/* The size is wrong if the disk is full.
	 */
	Bool		 complete = temp.GetFileSize() == data.Size();

	if (complete && file.Exists()) file.Delete();

	/* The move fails if someone else is using the file or added it in
	 * the meantime.
	 */
	if (!complete || temp.Move(file) != Success())
	{
		temp.Delete();

		return complete && file.Exists();
	}

	if (totalSize >= 0) totalSize += data.Size();

	if (totalSize < 0 || totalSize > MaxSize) Limit(MaxSize);

	return True;
}

/* Delete the oldest files if the cache is larger than the given size.
 * This makes some more room, so that it is not necessary for every new
 * picture.
 */
Void BoCA::CoverArtCache::Limit(Int64 maxSize)
{
	Threads::Lock		 lock(mutex);

	Directory		 directory(GetDirectory());
	const Array<File>	&files = directory.GetFiles();
	Array<Int64>		 sizes;

	totalSize = 0;

	foreach (const File &file, files)
	{
		/* The size is not valid if another instance is writing to
		 * the file.
		 */
		Int64	 size = file.GetFileSize();

		if (size < 0 || size >= 0xFFFFFFFFLL) size = 0;

		sizes.Add(size);

		totalSize += size;
	}

	if (totalSize <= maxSize) return;

	/* Sort by time, oldest first.
	 */
	Array<Int64>		 times;
	Array<Int>		 order;

	for (Int i = 0; i < files.Length(); i++)
	{
		DateTime	 written = files.GetNth(i).GetWriteTime();
		Int64		 time	 = ((written.GetYear() * 12 + written.GetMonth()) * 31 + written.GetDay()) * Int64(86400) +
					    (written.GetHour() * 60 + written.GetMinute()) * 60 + written.GetSecond();
		Int		 position = times.Length();

		while (position > 0 && times.GetNth(position - 1) > time) position--;

		times.InsertAtPos(position, time);
		order.InsertAtPos(position, i);
	}

	for (Int i = 0; i < order.Length() && totalSize > maxSize / 4 * 3; i++)
	{
		File	 file = files.GetNth(order.GetNth(i));

		if (file.Delete() == Success()) totalSize -= sizes.GetNth(order.GetNth(i));
	}
}
