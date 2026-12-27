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

#ifndef H_FREAC_METADATA_QUERY
#define H_FREAC_METADATA_QUERY

#include <smooth.h>
#include <boca.h>

#include <metadata/metadatalookup.h>

using namespace smooth;
using namespace smooth::GUI;

namespace freac
{
	/* Runs a metadata lookup on a worker thread behind a progress window.
	 * ShowDialog waits for the thread, also after a cancel, because a
	 * stopped thread could still hold a mutex or use a provider.
	 */
	class MetadataQueryDlg : public Dialogs::Dialog
	{
		private:
			Window			*mainWnd;
			Titlebar		*mainWnd_titlebar;

			Text			*text_status;
			Progressbar		*prog_status;
			Button			*btn_cancel;

			MetadataLookup		 lookup;

			BoCA::RecordData	 known;
			Array<String>		 providers;

			BoCA::RecordData	 record;
			Int			 result;

			Array<String>		 errors;
			Array<String>		 failedProviders;

			Bool			 canceled;
			Bool			 finished;
			Bool			 selecting;
			Bool			 notFoundShown;

			Bool			*doNotDisplayAgain;

			Threads::Mutex		 stateMutex;

			Threads::Thread		*queryThread;

			Void			 StartLookup();
			Int			 QueryThread();

			Bool			 BeginSelect(Bool, Bool *&);
			Void			 EndSelect();
		public:
			static Int		 QueryDisc(const BoCA::Track &, Bool, BoCA::RecordData &);

			/* Show the errors of a lookup and offer to queue the discs. With more
			 * than one disc, the question is about the remaining queries.
			 */
			static Void		 OfferQueryLater(const Array<String> &, const BoCA::RecordData &);
			static Void		 OfferQueryLater(const Array<String> &, const Array<BoCA::RecordData> &);

			static Void		 ShowNoProviderError();
			static Void		 ShowQueueError();

			/* With offerNotFound, the match dialog opens if no record is
			 * found. A non-NIL doNotDisplayAgain adds a checkbox to it.
			 */
						 MetadataQueryDlg(const BoCA::RecordData &, const Array<String> &, Bool, Bool *);
						~MetadataQueryDlg();

			const Error		&ShowDialog();
		accessors:
			Int				 GetResult() const	{ return result; }
			const BoCA::RecordData		&GetRecord() const	{ return record; }

			Bool				 IsCanceled() const	{ return canceled; }
			Bool				 IsNotFoundShown() const	{ return notFoundShown; }

			/* The errors and failed providers of the lookup, valid after
			 * ShowDialog. Set the failed providers before ShowDialog.
			 */
			const Array<String>		&GetErrors() const		{ return errors; }
			const Array<String>		&GetFailedProviders() const	{ return failedProviders; }
			Void				 SetFailedProviders(const Array<String> &);
		slots:
			Int			 SelectMatch(BoCA::AS::MetadataComponent *, const String &, const Array<BoCA::MetadataMatch> &, Bool, BoCA::RecordData &, String &);
			Void			 ShowProvider(const String &);
			Void			 ShowAlbumArt();

			Bool			 CloseWindow();

			Void			 Cancel();
		private:
			Bool			 StopLookup();
			Void			 ShowStatus(const String &);
	};
};

#endif
