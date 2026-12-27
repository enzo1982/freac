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

#ifndef H_FREAC_METADATA_MULTIMATCH
#define H_FREAC_METADATA_MULTIMATCH

#include <smooth.h>
#include <boca.h>

using namespace smooth;
using namespace smooth::GUI;

namespace freac
{
	/* Lets the user choose one of the matches of a metadata query. The
	 * dialog reads the record of the selected match on a worker thread
	 * and shows its tracks as a preview. The user can also paste the ID
	 * or URL of a release to add it to the list. Without matches, the
	 * dialog tells that no record was found.
	 *
	 * ShowDialog and the destructor run on the lookup thread, the slots
	 * on the GUI thread. Worker threads change widgets only under the
	 * application lock. stateMutex protects the entries and the state
	 * that the threads share; it is never held during provider calls,
	 * which providerMutex serializes, or while widgets change. The lock
	 * order is the application lock or providerMutex, then stateMutex.
	 */
	class MetadataMatchDlg : public Dialogs::Dialog
	{
		private:
			enum ReadState { ReadNone, ReadLoaded, ReadFailed };

			/* One entry of the match list. The provider belongs to the
			 * lookup or to ownedProviders.
			 */
			struct MatchEntry
			{
				ListEntry			*listEntry;
				BoCA::AS::MetadataComponent	*provider;
				String				 providerID;
				String				 recordID;
				ReadState			 state;
				BoCA::RecordData		 record;
				String				 preview;
				String				 error;
				ReadState			 artState;
				Bitmap				 art;
			};

			/* Results of an ID lookup.
			 */
			enum IDResult { IDFound, IDNotAccepted, IDNotFound, IDError };

			GroupBox			*group_match;
			Text				*text_match;
			ListBox				*list_match;

			Text				*text_lookup;
			Text				*text_id;
			EditBox				*edit_id;
			Button				*btn_lookup;
			Text				*text_id_status;

			Text				*text_preview;
			MultiEdit			*edit_preview;
			Text				*text_loading_preview;

			Image				*image_art;
			Text				*text_loading_art;

			CheckBox			*check_display;

			Divider				*divbar;

			Window				*mainWnd;
			Titlebar			*mainWnd_titlebar;

			Button				*btn_cancel;
			Button				*btn_ok;

			BoCA::RecordData		 known;
			Array<String>			 idProviderIDs;

			Threads::Mutex			 stateMutex;
			Threads::Mutex			 providerMutex;

			Array<MatchEntry *>		 entries;
			Array<BoCA::AS::MetadataComponent *> ownedProviders;
			BoCA::AS::MetadataComponent	*idProvider;
			BoCA::AS::MetadataComponent	*readProvider;

			MatchEntry			*wanted;
			Bool				 previewRunning;

			/* The album art thread uses its own provider object for
			 * each entry, so that a download can be canceled when the
			 * user selects another entry.
			 */
			BoCA::AS::MetadataComponent	*artProvider;
			MatchEntry			*readingArt;
			MatchEntry			*wantedArt;
			Bool				 artRunning;
			Bool				 artCanceled;
			Bool				 artVisible;

			Bool				 closing;
			Bool				 notFound;
			Bool				 shown;

			String				 idError;
			String				 idErrorProviderID;

			Array<Threads::Thread *>	 threads;

			Int				 result;
			BoCA::RecordData		 record;
			String				 errorString;

			MatchEntry			*CreateEntry(BoCA::AS::MetadataComponent *, const String &, const BoCA::MetadataMatch &);
			MatchEntry			*FindEntry(const ListEntry *);
			MatchEntry			*GetSelectedEntry();

			Void				 ShowEntry(MatchEntry *);
			static String			 GetPreviewText(const BoCA::RecordData &);
			Void				 ScrollTo(ListEntry *);

			Void				 RequestArt(MatchEntry *);
			Void				 ShowArt(MatchEntry *);
			static Bool			 ReadArt(BoCA::AS::MetadataComponent *, const BoCA::RecordData &, Bitmap &);

			Void				 PreviewThread();
			Void				 ArtThread();
			Void				 LookUpID(String);

			Void				 BeginClose();

			Int				 GetCancelResult();

			Void				 Layout();
		public:
							 MetadataMatchDlg(const BoCA::RecordData &, const Array<String> &, BoCA::AS::MetadataComponent *, const String &, const Array<BoCA::MetadataMatch> &, Bool, Int, Bool *);
							~MetadataMatchDlg();

			const Error			&ShowDialog();

			/* Wait for the worker threads after ShowDialog. This can take
			 * until a provider request ends; the destructor waits too.
			 */
			Void				 WaitForThreads();
		accessors:
			Int				 GetResult() const	{ return result; }
			const BoCA::RecordData		&GetRecord() const	{ return record; }
			const String			&GetErrorString() const	{ return errorString; }
		slots:
			Void				 OnShow();
			Void				 OnChangeSize(const Size &);
			Void				 SelectEntry();
			Void				 StartLookUpID();

			Void				 OK();
			Void				 Cancel();
			Bool				 CloseWindow();
	};
};

#endif
