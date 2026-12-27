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

#ifndef H_BOCA_CDDB_COVERART
#define H_BOCA_CDDB_COVERART

#include "../../shared/coverartarchive.h"

namespace BoCA
{
	/* Album art from the Cover Art Archive for the releases that GnuDB
	 * names in its records.
	 *
	 * GnuDB records are transferred without encryption, so addresses in
	 * them are never requested. Only the IDs are taken from them and the
	 * requests go to the configured server.
	 *
	 * An ID in the cover art list of a record is a MusicBrainz release
	 * ID or a picture ID.
	 */
	class CDDBCoverArt : public CoverArtArchive
	{
		private:
			const Config			*config;
		protected:
			Void				 SetupRequest(Net::Protocols::HTTP &);
		public:
							 CDDBCoverArt(const Config *, Callback0<Bool> * = NIL);

			static Bool			 ParseRecordLine(const String &, Array<String> &);
			static String			 FormatRecordLines(const String &);

			Bool				 QueryPictures(const Array<String> &, Array<MetadataPicture> &);
	};
};

#endif
