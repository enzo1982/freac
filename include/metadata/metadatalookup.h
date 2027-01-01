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

#ifndef H_FREAC_METADATALOOKUP
#define H_FREAC_METADATALOOKUP

#include <smooth.h>
#include <boca.h>

using namespace smooth;

namespace freac
{
	/* Results of a metadata lookup.
	 */
	const Int	 LOOKUP_FOUND		= 0;
	const Int	 LOOKUP_NOT_FOUND	= 1;
	const Int	 LOOKUP_ERROR		= 2;
	const Int	 LOOKUP_CANCELED	= 3;
	const Int	 LOOKUP_NO_PROVIDER	= 4;

	/* CD frames per second, for TOC offsets.
	 */
	const Int	 FRAMES_PER_SECOND	= 75;

	/* Results of the selectMatch callback.
	 */
	const Int	 MATCH_SELECTED		=  0;
	const Int	 MATCH_NONE		= -1;
	const Int	 MATCH_CANCELED		= -2;
	const Int	 MATCH_FIRST		= -3;
	const Int	 MATCH_ERROR		= -4;

	/* Looks up the metadata of one disc with the enabled metadata providers,
	 * in the order that the user set. This part has no user interface; call
	 * Lookup only from a worker thread.
	 */
	class MetadataLookup
	{
		private:
			Array<String>			 errors;
			Array<String>			 failedProviders;

			Bool				 autoSelect;
			Bool				 offerNotFound;

			Int				 fallbackReason;

			/* Cancel sets cancel on another thread; read it with IsCanceled.
			 * activeProviderMutex also protects errors and failedProviders.
			 */
			Bool				 cancel;

			Threads::Mutex			 activeProviderMutex;
			BoCA::AS::MetadataComponent	*activeProvider;

			Void				 SetActiveProvider(BoCA::AS::MetadataComponent *);
			Bool				 IsCanceled();
			static String			 GetProviderName(const String &);

			Bool				 IsFailedProvider(const String &);
			Void				 RecordProviderError(BoCA::AS::MetadataComponent *, const String &, BoCA::Protocol *);
			Void				 RecordError(const String &, const String &, BoCA::Protocol *);

			Int				 QueryProvider(BoCA::AS::MetadataComponent *, const String &, const BoCA::RecordData &, Array<BoCA::MetadataMatch> &, Bool &, BoCA::Protocol *);
			Int				 ReadRecord(BoCA::AS::MetadataComponent *, const String &, const String &, BoCA::RecordData &, BoCA::Protocol *);
			Int				 AcceptRecord(const String &, BoCA::RecordData &, BoCA::Protocol *);
			Void				 ReadDetails(BoCA::RecordData &, BoCA::Protocol *);
			Void				 ReadAlbumArt(BoCA::RecordData &, BoCA::Protocol *);
		public:
			/* Creates a metadata provider; NIL if the component is missing
			 * or no metadata provider. Free it with DeleteComponent.
			 */
			static BoCA::AS::MetadataComponent *CreateProvider(const String &);

			static BoCA::RecordData		 GetKnownData(const BoCA::Track &);
			static Array<String>		 GetProviders();
			static Int			 GetAvailableKeys(const BoCA::RecordData &);
			static Array<String>		 GetIDProviders(const Array<String> &);

			static String			 GetDiscKey(const BoCA::Info &);
			static Bool			 IsSameDisc(const String &, const String &);
			static Bool			 IsSameQueuedDisc(const String &, const String &);
			static Int			 GetTOCIndex(const BoCA::Track &);

			/* Apply a record to a track or to the joblist tracks of its disc.
			 * With merge, the track keeps its provider fields and record ID;
			 * use this for records that the user edited from the track data.
			 */
			static Bool			 ApplyRecord(BoCA::Track &, const BoCA::RecordData &, Bool merge = False);
			static Int			 ApplyToJoblist(const BoCA::RecordData &, Bool, Bool merge = False);

			/* Records that were found or chosen in this session, so that
			 * the conversion log can name the record of a disc.
			 */
			static Bool			 GetCachedRecord(const BoCA::RecordData &, BoCA::RecordData &);
			static Void			 CacheRecord(const BoCA::RecordData &);
			static Void			 RemoveCachedRecord(const BoCA::RecordData &);

			/* True if a joblist track belongs to the disc, and the known
			 * data of the disc from that track.
			 */
			static Bool			 IsInJoblist(const BoCA::RecordData &);
			static Bool			 GetJoblistKnownData(const BoCA::RecordData &, BoCA::RecordData &);

							 MetadataLookup();
							~MetadataLookup();

			/* Looks up known with providerIDs and, if it finds a match, fills
			 * record and returns LOOKUP_FOUND; record is valid only in that
			 * case. Call Lookup only once for each MetadataLookup object.
			 */
			Int				 Lookup(const BoCA::RecordData &, const Array<String> &, BoCA::RecordData &);

			/* Stops Lookup from another thread, also the running request of a
			 * provider. A Cancel before Lookup starts makes Lookup return
			 * LOOKUP_CANCELED at once.
			 */
			Void				 Cancel();

			/* The errors of the latest Lookup call. These copy under a lock,
			 * because a canceled Lookup can still run on its thread.
			 */
			Array<String>			 GetErrors();

			Array<String>			 GetFailedProviders();
			Void				 SetFailedProviders(const Array<String> &);

			/* Makes Lookup open the match dialog without matches when no
			 * provider found a record, so that the user can look up a
			 * record by its ID. Off by default.
			 */
			Void				 SetOfferNotFound(Bool offer)		{ offerNotFound = offer; }

			/* Why Lookup opens the match dialog without matches: the
			 * providers found nothing (LOOKUP_NOT_FOUND), failed
			 * (LOOKUP_ERROR) or could not query the disc
			 * (LOOKUP_NO_PROVIDER). Valid in selectMatch.
			 */
			Int				 GetFallbackReason() const		{ return fallbackReason; }
		callbacks:
			/* Asks the user to choose a match for a query result of a provider.
			 * With MATCH_SELECTED, the record argument holds the record of the
			 * chosen match. MATCH_NONE makes Lookup go on with the next provider,
			 * MATCH_CANCELED makes Lookup return LOOKUP_CANCELED. MATCH_FIRST, for
			 * console mode, makes Lookup read the first match. MATCH_ERROR
			 * means that the record of the chosen match could not be read;
			 * then record.provider names the provider and the last argument
			 * holds the error. With NIL as the
			 * provider and no matches, no provider found a record, and the user
			 * can still look up a record by its ID.
			 */
			Callback6<Int, BoCA::AS::MetadataComponent *, const String &, const Array<BoCA::MetadataMatch> &, Bool, BoCA::RecordData &, String &>	 selectMatch;
		signals:
			Signal1<Void, const String &>							 onQueryProvider;
			Signal0<Void>									 onReadAlbumArt;
	};
};

#endif
