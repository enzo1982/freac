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

#include <boca.h>

#include "musicbrainz/discid.h"

BoCA_BEGIN_COMPONENT(MusicBrainz)

namespace BoCA
{
	class MusicBrainz : public CS::MetadataComponent
	{
		private:
			ConfigLayer		*configLayer;

			RecordData		 known;

			MusicBrainzTOC		 toc;
			Bool			 haveTOC;

			MusicBrainzTOC		 dataFirstTOC;		// For the records in dataFirstRecords.
			Array<String>		 dataFirstRecords;

			XML::Document		*response;

			String			 GetServer() const;

			Void			 SetStatusError(Int);
			Bool			 ReadWebsite(const String &, const String &, String &);
		public:
			static const String	&GetComponentSpecs();

						 MusicBrainz();
						~MusicBrainz();

			ConfigLayer		*GetConfigurationLayer();

			Int			 GetQueryKeys() const;

			Int			 Query(const RecordData &, Array<MetadataMatch> &);
			Bool			 Read(const String &, RecordData &);
			Bool			 ReadDetails(RecordData &);

			String			 NormalizeRecordID(const String &);

			Int			 GetSubmitData() const;
			Int			 GetSubmitMethod() const;
			Bool			 Submit(const RecordData &);

			Bool			 CanReadPictures() const;
			Bool			 QueryPictures(const RecordData &, Array<MetadataPicture> &);
			Bool			 ReadPicture(const String &, Int, Picture &);
	};
};

BoCA_DEFINE_METADATA_COMPONENT(MusicBrainz)

BoCA_END_COMPONENT(MusicBrainz)
