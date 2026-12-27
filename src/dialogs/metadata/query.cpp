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

#include <dialogs/metadata/query.h>
#include <dialogs/metadata/multimatch.h>

#include <metadata/metadataqueue.h>

#include <config.h>

using namespace smooth::GUI::Dialogs;

using namespace BoCA;

freac::MetadataQueryDlg::MetadataQueryDlg(const RecordData &iKnown, const Array<String> &iProviders, Bool offerNotFound, Bool *iDoNotDisplayAgain)
{
	BoCA::Config	*config = BoCA::Config::Get();
	BoCA::I18n	*i18n	= BoCA::I18n::Get();

	i18n->SetContext("Metadata::Query");

	known	    = iKnown;
	providers   = iProviders;

	result	    = LOOKUP_NOT_FOUND;
	canceled    = False;
	finished    = False;
	selecting   = False;
	queryThread = NIL;

	notFoundShown	  = False;
	doNotDisplayAgain = iDoNotDisplayAgain;

	lookup.selectMatch.Connect(&MetadataQueryDlg::SelectMatch, this);
	lookup.onQueryProvider.Connect(&MetadataQueryDlg::ShowProvider, this);
	lookup.onReadAlbumArt.Connect(&MetadataQueryDlg::ShowAlbumArt, this);

	lookup.SetOfferNotFound(offerNotFound);

	/* Console mode has no progress window.
	 */
	mainWnd		 = NIL;
	mainWnd_titlebar = NIL;

	text_status	 = NIL;
	prog_status	 = NIL;
	btn_cancel	 = NIL;

	if (config->GetIntValue(Config::CategorySettingsID, Config::SettingsEnableConsoleID, Config::SettingsEnableConsoleDefault)) return;

	mainWnd		 = new Window(i18n->TranslateString("Online database query"), Point(config->GetIntValue(Config::CategorySettingsID, Config::SettingsWindowPosXID, Config::SettingsWindowPosXDefault), config->GetIntValue(Config::CategorySettingsID, Config::SettingsWindowPosYID, Config::SettingsWindowPosYDefault)) + Point(40, 40), Size(310, 84));
	mainWnd->SetRightToLeft(i18n->IsActiveLanguageRightToLeft());

	mainWnd_titlebar = new Titlebar(TB_CLOSEBUTTON);

	text_status	 = new Text(NIL, Point(7, 5));
	prog_status	 = new Progressbar(Point(7, 24), Size(200, 0), OR_HORZ, PB_NOTEXT, 0, 100, 0);

	btn_cancel	 = new Button(i18n->TranslateString("Cancel"), Point(215, 23), Size());
	btn_cancel->onAction.Connect(&MetadataQueryDlg::Cancel, this);

	Add(mainWnd);

	mainWnd->Add(btn_cancel);
	mainWnd->Add(text_status);
	mainWnd->Add(prog_status);
	mainWnd->Add(mainWnd_titlebar);

	mainWnd->doClose.Connect(&MetadataQueryDlg::CloseWindow, this);
	mainWnd->onShow.Connect(&MetadataQueryDlg::StartLookup, this);

	mainWnd->SetFlags(mainWnd->GetFlags() | WF_NOTASKBUTTON | WF_MODAL);
	mainWnd->SetIcon(ImageLoader::Load(String(Config::Get()->resourcesPath).Append("icons/freac.png")));
}

freac::MetadataQueryDlg::~MetadataQueryDlg()
{
	if (mainWnd == NIL) return;

	DeleteObject(text_status);
	DeleteObject(prog_status);
	DeleteObject(btn_cancel);

	DeleteObject(mainWnd_titlebar);
	DeleteObject(mainWnd);
}

Void freac::MetadataQueryDlg::SetFailedProviders(const Array<String> &providers)
{
	lookup.SetFailedProviders(providers);
}

const Error &freac::MetadataQueryDlg::ShowDialog()
{
	/* In GUI mode, WaitUntilClosed shows the window, and showing it
	 * starts the lookup thread. Console mode starts it here.
	 */
	if (mainWnd != NIL) mainWnd->WaitUntilClosed();
	else		    StartLookup();

	/* After a cancel, this waits until the provider stops its request.
	 * That is not immediate while the request waits for a connection or
	 * in a CDDBP session. The wait runs after the window is gone, so that
	 * neither Cancel nor CloseWindow keeps the window open, and without
	 * the application lock, which the thread can need meanwhile.
	 */
	Threads::Thread	*thread;

	{
		Threads::Lock	 lock(stateMutex);

		thread = queryThread;

		/* A window that closed before it was shown started no
		 * lookup.
		 */
		if (thread == NIL) canceled = True;
	}

	Int	 suspendCount = GUI::Application::Lock::SuspendLock();

	if (thread != NIL) thread->Wait();

	GUI::Application::Lock::ResumeLock(suspendCount);

	errors		= lookup.GetErrors();
	failedProviders = lookup.GetFailedProviders();

	/* A Cancel that arrived after the thread already had a result
	 * must still win, or Lookup's outcome would override it.
	 */
	if (canceled) result = LOOKUP_CANCELED;

	if (result == LOOKUP_FOUND) error = Success();
	else			    error = Error();

	return error;
}

/* Start the lookup thread once, when the window appears. Before that,
 * the window cannot close behind the back of the thread, and a fast
 * thread cannot close the window before it is shown. Under stateMutex,
 * so that StopLookup and CloseWindow see either no thread or one that
 * they can stop.
 */
Void freac::MetadataQueryDlg::StartLookup()
{
	Threads::Lock	 lock(stateMutex);

	if (queryThread != NIL || canceled) return;

	queryThread = NonBlocking0<>(&MetadataQueryDlg::QueryThread, this).Call();
}

/* The lookup thread. It closes the window only if the user did not
 * cancel. After a cancel, the window is closed already, and ShowDialog
 * waits for this thread on the main thread. Window::Close waits for the
 * main thread on some backends, for example Cocoa, so a call here would
 * deadlock. The mutex makes sure that either this thread or StopLookup
 * wins.
 */
Int freac::MetadataQueryDlg::QueryThread()
{
	result = lookup.Lookup(known, providers, record);

	stateMutex.Lock();

	Bool	 closeWindow = !canceled;

	finished = True;

	stateMutex.Release();

	if (closeWindow && mainWnd != NIL) mainWnd->Close();

	return Success();
}

/* Called on the lookup thread when the user must choose a match. The
 * progress window stays, and Cancel and CloseWindow refuse, while the
 * match window is open. The match dialog waits for its threads only
 * after that, so that the progress window can be canceled meanwhile.
 */
Int freac::MetadataQueryDlg::SelectMatch(BoCA::AS::MetadataComponent *provider, const String &providerID, const Array<MetadataMatch> &matches, Bool fuzzy, RecordData &selected, String &error)
{
	if (mainWnd == NIL) return MATCH_FIRST;

	Bool	*notFoundDisplay = NIL;

	if (!BeginSelect(matches.Length() == 0, notFoundDisplay)) return MATCH_CANCELED;

	MetadataMatchDlg	 dlg(known, providers, provider, providerID, matches, fuzzy, matches.Length() == 0 ? lookup.GetFallbackReason() : LOOKUP_FOUND, notFoundDisplay);

	dlg.ShowDialog();

	Int	 choice = dlg.GetResult();

	if (choice == MATCH_SELECTED || choice == MATCH_ERROR) selected = dlg.GetRecord();
	if (choice == MATCH_ERROR)			       error	= dlg.GetErrorString();

	EndSelect();

	dlg.WaitForThreads();

	return choice;
}

/* Called before the match dialog opens. While the match dialog is
 * open, StopLookup and CloseWindow refuse, so that the window stays and
 * the main thread keeps processing events for the dialog.
 */
Bool freac::MetadataQueryDlg::BeginSelect(Bool noMatches, Bool *&notFoundDisplay)
{
	Threads::Lock	 lock(stateMutex);

	if (canceled) return False;

	selecting = True;

	/* Without matches, no provider found a record.
	 */
	if (noMatches) notFoundShown = True;

	notFoundDisplay = noMatches ? doNotDisplayAgain : NIL;

	return True;
}

Void freac::MetadataQueryDlg::EndSelect()
{
	Threads::Lock	 lock(stateMutex);

	selecting = False;
}

Void freac::MetadataQueryDlg::Cancel()
{
	if (!StopLookup()) return;

	if (mainWnd != NIL) mainWnd->Close();
}

/* Tells the lookup to stop. Returns False if the lookup already
 * finished or was canceled before. Closing the window in Cancel
 * triggers CloseWindow, which calls StopLookup again; the canceled
 * flag makes that second call do nothing.
 */
Bool freac::MetadataQueryDlg::StopLookup()
{
	Threads::Lock	 lock(stateMutex);

	if (queryThread == NIL || finished || canceled || selecting) return False;

	canceled = True;

	lookup.Cancel();

	return True;
}

/* Called when the titlebar close button (or the window manager's
 * close action) is used, and when the lookup thread closes the window
 * after Lookup finished. Depending on the GUI backend, it runs on the
 * thread that requested the close or on the thread that owns the
 * window, so StopLookup uses the finished flag, not the current thread,
 * to tell the two apart. The window closes at once; ShowDialog waits for the
 * lookup thread after that.
 */
Bool freac::MetadataQueryDlg::CloseWindow()
{
	/* Keep the window while the match dialog is open. Decide and stop
	 * under one lock, so that the match dialog cannot open in between.
	 * The mutex is recursive, so StopLookup can take it again.
	 */
	Threads::Lock	 lock(stateMutex);

	/* Without a thread, the window closes before it was shown, and
	 * no lookup starts after that.
	 */
	if (queryThread == NIL) { canceled = True; return True; }

	if (selecting) return False;

	StopLookup();

	return True;
}

/* Called on the lookup thread before a provider is queried.
 */
Void freac::MetadataQueryDlg::ShowProvider(const String &providerName)
{
	if (mainWnd == NIL) return;

	GUI::Application::Lock	 appLock;

	ShowStatus(BoCA::I18n::Get()->TranslateString("Querying %1", "Metadata::Query").Replace("%1", providerName));
}

/* Called on the lookup thread before the album art of a record is read.
 */
Void freac::MetadataQueryDlg::ShowAlbumArt()
{
	if (mainWnd == NIL) return;

	GUI::Application::Lock	 appLock;

	ShowStatus(BoCA::I18n::Get()->TranslateString("Downloading album art", "Metadata::Query"));
}

/* Translate and change the widgets under the application lock, which the
 * window needs to close, and not after a cancel.
 */
Void freac::MetadataQueryDlg::ShowStatus(const String &status)
{
	GUI::Application::Lock	 appLock;

	{
		Threads::Lock	 lock(stateMutex);

		if (canceled) return;
	}

	text_status->SetText(BoCA::I18n::Get()->AddEllipsis(status));
	prog_status->SetValue(50);
}

/* Look up the disc of a track with all enabled providers. Offers the
 * queue after an error and shows a note if no record was found.
 */
Int freac::MetadataQueryDlg::QueryDisc(const Track &track, Bool autoQuery, RecordData &record)
{
	BoCA::Config	*config	 = BoCA::Config::Get();
	BoCA::I18n	*i18n	 = BoCA::I18n::Get();

	Bool		 console  = config->GetIntValue(Config::CategorySettingsID, Config::SettingsEnableConsoleID, Config::SettingsEnableConsoleDefault);

	RecordData	 known	   = MetadataLookup::GetKnownData(track);
	Array<String>	 providers = MetadataLookup::GetProviders();

	Int		 result;
	Array<String>	 errors;

	Bool		 notFoundShown	   = False;
	Bool		 doNotDisplayAgain = !config->GetIntValue(Config::CategoryMetadataID, Config::MetadataDisplayNotFoundID, Config::MetadataDisplayNotFoundDefault);

	/* Each lookup asks the providers. A record found earlier in this
	 * session is not reused, so that changes to the provider settings
	 * and to the CDDB cache apply. The CDDB provider has its own cache.
	 */
	if (providers.Length() == 0)
	{
		/* Do not create the dialog at all, or the progress window
		 * would flash open and closed for nothing.
		 */
		result = LOOKUP_NO_PROVIDER;
	}
	else
	{
		/* An automatic query opens the dialog for a disc without a
		 * record only if the user did not turn the note off.
		 */
		Bool	 offerNotFound = !console && (!autoQuery || !doNotDisplayAgain);

		MetadataQueryDlg dlg(known, providers, offerNotFound, autoQuery ? &doNotDisplayAgain : NIL);

		dlg.ShowDialog();

		result	      = dlg.GetResult();
		notFoundShown = dlg.IsNotFoundShown();

		if (notFoundShown && autoQuery) config->SetIntValue(Config::CategoryMetadataID, Config::MetadataDisplayNotFoundID, !doNotDisplayAgain);

		if (result == LOOKUP_FOUND) record = dlg.GetRecord();
		if (result == LOOKUP_ERROR) errors = dlg.GetErrors();

		if (result == LOOKUP_FOUND) MetadataLookup::CacheRecord(record);
		if (result == LOOKUP_FOUND) MetadataQueue().RemoveQuery(known);
	}

	/* In console mode, print lookup errors instead of showing dialogs.
	 */
	if (console && result == LOOKUP_ERROR) BoCA::Utilities::ErrorMessage(String::Implode(errors, "\n"));

	if (console || result == LOOKUP_FOUND || result == LOOKUP_CANCELED) return result;

	i18n->SetContext("Metadata::Query");

	if (result == LOOKUP_ERROR)
	{
		OfferQueryLater(errors, known);
	}
	else if (result == LOOKUP_NOT_FOUND && !notFoundShown)
	{
		String	 note = MetadataQueue::GetDescription(known);

		note.Append("\n\n").Append(i18n->TranslateString("No record for this disc was found in the online databases."));

		if (autoQuery)
		{
			if (!doNotDisplayAgain)
			{
				MessageDlg	 messageBox(note, i18n->TranslateString("Info", "Messages"), Message::Buttons::Ok, Message::Icon::Information, i18n->TranslateString("Do not display this note again"), &doNotDisplayAgain);

				messageBox.ShowDialog();

				config->SetIntValue(Config::CategoryMetadataID, Config::MetadataDisplayNotFoundID, !doNotDisplayAgain);
			}
		}
		else
		{
			BoCA::Utilities::InfoMessage(note);
		}
	}
	else if (result == LOOKUP_NO_PROVIDER && !autoQuery && !notFoundShown)
	{
		ShowNoProviderError();
	}

	return result;
}

Void freac::MetadataQueryDlg::OfferQueryLater(const Array<String> &errors, const RecordData &known)
{
	Array<RecordData>	 discs;

	discs.Add(known);

	OfferQueryLater(errors, discs);
}

Void freac::MetadataQueryDlg::OfferQueryLater(const Array<String> &errors, const Array<RecordData> &discs)
{
	BoCA::I18n	*i18n = BoCA::I18n::Get();

	String		 text = String::Implode(errors, "\n").Append("\n\n");

	if (discs.Length() > 1) text.Append(i18n->TranslateString("Would you like to perform the remaining queries again later?", "Metadata::Query"));
	else			text.Append(i18n->TranslateString("Would you like to perform this query again later?", "Metadata::Query"));

	if (QuickMessage(text, i18n->TranslateString("Error", "Metadata::Query"), Message::Buttons::YesNo, Message::Icon::Error) != Message::Button::Yes) return;

	if (MetadataQueue().AddQueries(discs) < 0) ShowQueueError();
}

Void freac::MetadataQueryDlg::ShowQueueError()
{
	BoCA::Utilities::ErrorMessage(BoCA::I18n::Get()->TranslateString("Unable to save the queue of metadata queries.", "Metadata::Queue"));
}

Void freac::MetadataQueryDlg::ShowNoProviderError()
{
	BoCA::Utilities::ErrorMessage(BoCA::I18n::Get()->TranslateString("No metadata provider is enabled. Please enable one on the Metadata lookup page of the configuration dialog.", "Metadata::Query"));
}
