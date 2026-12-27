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

#ifndef H_BOCA_COVERARTARCHIVE
#define H_BOCA_COVERARTARCHIVE

#include <boca.h>
#include <smooth/net/protocols/http.h>

namespace BoCA
{
	/* Album art from the Cover Art Archive, which has the pictures for
	 * MusicBrainz releases. The metadata components share this code.
	 *
	 * A picture ID is a MusicBrainz release ID and an image ID,
	 * separated by a slash.
	 *
	 * A request stops when the cancel callback, if one is given,
	 * returns True.
	 */
	class CoverArtArchive
	{
		private:
			static Threads::Mutex		 mutex;
			static Array<String>		 listingURLs;
			static Array<JSON>		 listings;

			String				 server;
			String				 protocolName;
			Callback0<Bool>			*cancel;

			UnsignedInt64			 startTime;

			static String			 GetUserAgent();

			Int				 Get(const String &, Buffer<UnsignedByte> &);
		protected:
			Array<String>			 types;

			Int				 GetListing(const String &, JSON &);

			/* Change a request before it is sent, to set a proxy
			 * for example.
			 */
			virtual Void			 SetupRequest(Net::Protocols::HTTP &) { }
		public:
			static const String		 DefaultServer;

							 CoverArtArchive(const String &, const String &, Callback0<Bool> * = NIL);
			virtual				~CoverArtArchive();

			static Bool			 ParseID(const String &, String &, String &);

			/* The names of all types that an image can have.
			 */
			static const Array<String>	&GetTypes();

			static Bool			 ParseListing(const JSON &, const String &, const Array<String> &, Array<MetadataPicture> &);
			static Int			 CountSelectedTypes(const JSON &, const Array<String> &);
			static Void			 SetPreferredSize(Array<MetadataPicture> &, Int);
			static String			 GetMIMEType(const Buffer<UnsignedByte> &);

			/* Set the types of the pictures to select, as names
			 * separated by commas.
			 */
			Void				 SelectTypes(const String &);
			Bool				 IsTypeSelected(const String &) const;

			Int				 QueryRelease(const String &, Array<MetadataPicture> &);
			Bool				 ReadPicture(const String &, Int, Picture &);
		slots:
			Bool				 IsCanceled()	{ return cancel != NIL && cancel->Call(); }
			Bool				 IsStopped();
	};
};

#endif
