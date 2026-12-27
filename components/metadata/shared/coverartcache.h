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

#ifndef H_BOCA_COVERARTCACHE
#define H_BOCA_COVERARTCACHE

#include <boca.h>

namespace BoCA
{
	/* Album art from the Cover Art Archive that was downloaded before,
	 * kept in <cacheDir>/coverart. The metadata components share these
	 * files.
	 *
	 * An image at the archive never changes, a new version gets a new
	 * ID. So the files are valid forever and are deleted only to limit
	 * the size of the folder.
	 */
	class CoverArtCache
	{
		private:
			static Threads::Mutex		 mutex;
			static Int64			 totalSize;

			static String			 GetFileName(const String &, const String &, Int);
		public:
			static const Int64		 MaxSize;

			static String			 GetDirectory();

			static Bool			 Read(const String &, const String &, Int, Buffer<UnsignedByte> &);
			static Bool			 Write(const String &, const String &, Int, const Buffer<UnsignedByte> &);

			static Void			 Limit(Int64);
	};
};

#endif
