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

#include <dialogs/metadata/multimatch.h>
#include <metadata/metadatalookup.h>
#include <metadata/metadataqueue.h>

#include <config.h>

using namespace BoCA;
using namespace BoCA::AS;

/* Measurements of the ID row, for Layout and the minimum window size.
 */
static const Int	 groupMargin   = 10;	// Space between the group frame and its widgets.
static const Int	 windowMargin  = 14;	// Space between the window and the group.
static const Int	 rowSpacing    = 8;	// Space between the label, the field and the button.
static const Int	 minIDWidth    = 150;	// Smallest width of the ID field.

/* Size of the album art to download for the preview.
 */
static const Int	 artSize       = 250;

freac::MetadataMatchDlg::MetadataMatchDlg(const RecordData &iKnown, const Array<String> &providerIDs, MetadataComponent *provider, const String &providerID, const Array<MetadataMatch> &matches, Bool fuzzy, Int fallbackReason, Bool *doNotDisplayAgain)
{
	BoCA::Config	*config = BoCA::Config::Get();
	BoCA::I18n	*i18n	= BoCA::I18n::Get();

	i18n->SetContext("Metadata::Query");

	known	       = iKnown;
	idProviderIDs  = MetadataLookup::GetIDProviders(providerIDs);
	idProvider     = NIL;
	readProvider   = NIL;
	wanted	       = NIL;
	previewRunning = False;
	artProvider    = NIL;
	readingArt     = NIL;
	wantedArt      = NIL;
	artRunning     = False;
	artCanceled    = False;
	artVisible     = False;
	closing	       = False;
	shown	       = False;
	notFound       = (matches.Length() == 0);
	result	       = MATCH_CANCELED;

	Point	 wndPos	 = Point(config->GetIntValue(Config::CategorySettingsID, Config::SettingsWindowPosXID, Config::SettingsWindowPosXDefault), config->GetIntValue(Config::CategorySettingsID, Config::SettingsWindowPosYID, Config::SettingsWindowPosYDefault)) + Point(80, 80);
	Size	 wndSize = Size(config->GetIntValue(Config::CategoryDialogsID, Config::DialogsMetadataMatchSizeXID, Config::DialogsMetadataMatchSizeXDefault), config->GetIntValue(Config::CategoryDialogsID, Config::DialogsMetadataMatchSizeYID, Config::DialogsMetadataMatchSizeYDefault));

	/* Without matches, tell why: the providers found nothing, failed or
	 * could not query the disc. Then the dialog is for a manual lookup.
	 */
	String	 title = fuzzy ? "No exact matches found" : "Multiple matches found";

	if (notFound) title = fallbackReason == LOOKUP_NOT_FOUND ? "No matches found" : "Look up a release";

	mainWnd			= new Window(i18n->TranslateString(title), wndPos, wndSize);
	mainWnd->SetRightToLeft(i18n->IsActiveLanguageRightToLeft());
	mainWnd->GetMainLayer()->onChangeSize.Connect(&MetadataMatchDlg::OnChangeSize, this);
	mainWnd->doClose.Connect(&MetadataMatchDlg::CloseWindow, this);
	mainWnd->onShow.Connect(&MetadataMatchDlg::OnShow, this);

	mainWnd_titlebar	= new Titlebar(TB_CLOSEBUTTON);
	divbar			= new Divider(39, OR_HORZ | OR_BOTTOM);

	btn_cancel		= new Button(i18n->TranslateString("Cancel"), Point(175, 29), Size());
	btn_cancel->onAction.Connect(&MetadataMatchDlg::Cancel, this);
	btn_cancel->SetOrientation(OR_LOWERRIGHT);

	btn_ok			= new Button(i18n->TranslateString("OK"), Point(87, 29), Size());
	btn_ok->onAction.Connect(&MetadataMatchDlg::OK, this);
	btn_ok->SetOrientation(OR_LOWERRIGHT);

	group_match		= new GroupBox(i18n->TranslateString("Matches"), Point(7, 11), Size(370, 300));

	/* Without matches, name the disc, as the joblist can hold several.
	 */
	String	 description = MetadataQueue::GetDescription(known);

	if	(!notFound)			       text_match = new Text(i18n->AddColon(i18n->TranslateString("Select the entry that best fits your CD")), Point(11, 11));
	else if (fallbackReason == LOOKUP_ERROR)       text_match = new Text(i18n->TranslateString("The online databases could not be queried for %1.").Replace("%1", description), Point(11, 11));
	else if (fallbackReason == LOOKUP_NO_PROVIDER) text_match = new Text(i18n->TranslateString("No provider can look up %1 automatically.").Replace("%1", description), Point(11, 11));
	else					       text_match = new Text(i18n->TranslateString("No record was found for %1.").Replace("%1", description), Point(11, 11));

	list_match		= new ListBox(Point(10, 30), Size(350, 100));
	list_match->AddTab(i18n->TranslateString("Provider"), 110);
	list_match->AddTab(i18n->TranslateString("Match"));
	list_match->SetFlags(list_match->GetFlags() | LF_ALLOWRESELECT);
	list_match->onSelectEntry.Connect(&MetadataMatchDlg::SelectEntry, this);

	/* Lookup by ID.
	 */
	text_lookup		= new Text(i18n->AddColon(i18n->TranslateString("Or look up an entry by its release ID or URL")), Point(11, 140));

	text_id			= new Text(i18n->AddColon(i18n->TranslateString("ID or URL")), Point(11, 162));

	edit_id			= new EditBox(Point(10, 159), Size(250, 0));
	edit_id->onEnter.Connect(&MetadataMatchDlg::StartLookUpID, this);

	btn_lookup		= new Button(i18n->TranslateString("Look up"), Point(280, 158), Size());
	btn_lookup->SetWidth(Math::Max(btn_lookup->GetWidth(), btn_lookup->GetUnscaledTextWidth() + 20));
	btn_lookup->onAction.Connect(&MetadataMatchDlg::StartLookUpID, this);

	text_id_status		= new Text(NIL, Point(text_id->GetUnscaledTextWidth() + 18, 183));

	if (idProviderIDs.Length() == 0)
	{
		text_lookup->Deactivate();
		text_id->Deactivate();
		edit_id->Deactivate();
		btn_lookup->Deactivate();
	}

	/* Preview.
	 */
	text_preview		= new Text(i18n->AddColon(i18n->TranslateString("Preview")), Point(11, 211));

	edit_preview		= new MultiEdit(Point(10, 230), Size(350, 100), 0);
	edit_preview->Deactivate();

	text_loading_preview	= new Text(i18n->AddEllipsis(i18n->TranslateString("loading preview")), Point());
	text_loading_preview->SetFont(GUI::Font(GUI::Font::Default, 10, GUI::Font::Bold, 0, Setup::InactiveTextColor));
	text_loading_preview->Hide();

	image_art		= new Image(Bitmap(), Point(10, 230), Size(100, 100));
	image_art->Hide();

	text_loading_art	= new Text(i18n->AddEllipsis(i18n->TranslateString("loading album art")), Point());
	text_loading_art->SetFont(text_loading_preview->GetFont());
	text_loading_art->Hide();

	/* Automatic queries can turn off the dialog for discs without a record.
	 */
	if (doNotDisplayAgain != NIL)
	{
		check_display	= new CheckBox(i18n->TranslateString("Do not display this note again"), Point(7, 27), Size(240, 0), doNotDisplayAgain);
		check_display->SetOrientation(OR_LOWERLEFT);
	}
	else
	{
		check_display	= NIL;
	}

	/* Keep room for the ID field. The window frame takes 20 more pixels.
	 */
	mainWnd->SetMinimumSize(Size(Math::Max(440, windowMargin + groupMargin + text_id->GetUnscaledTextWidth() + rowSpacing + minIDWidth + rowSpacing + btn_lookup->GetWidth() + groupMargin + 20), 420));

	foreach (const MetadataMatch &match, matches)
	{
		MatchEntry	*entry = CreateEntry(provider, providerID, match);

		Threads::Lock	 lock(stateMutex);

		entries.Add(entry);
	}

	/* The "none" entry has no MatchEntry.
	 */
	if (fuzzy) list_match->AddEntry(String(ListEntry::tabDelimiter).Append(i18n->TranslateString("none")));

	group_match->Add(text_match);
	group_match->Add(list_match);
	group_match->Add(text_lookup);
	group_match->Add(text_id);
	group_match->Add(edit_id);
	group_match->Add(btn_lookup);
	group_match->Add(text_id_status);
	group_match->Add(text_preview);
	group_match->Add(edit_preview);
	group_match->Add(text_loading_preview);
	group_match->Add(image_art);
	group_match->Add(text_loading_art);

	Add(mainWnd);

	mainWnd->Add(group_match);

	mainWnd->Add(btn_ok);
	mainWnd->Add(btn_cancel);

	if (check_display != NIL) mainWnd->Add(check_display);

	mainWnd->Add(mainWnd_titlebar);
	mainWnd->Add(divbar);

	mainWnd->SetFlags(WF_NOTASKBUTTON | WF_MODAL);
	mainWnd->SetIcon(ImageLoader::Load(String(Config::Get()->resourcesPath).Append("icons/freac.png")));

	btn_ok->Deactivate();
}

freac::MetadataMatchDlg::~MetadataMatchDlg()
{
	BeginClose();
	WaitForThreads();

	foreach (MatchEntry *entry, entries) delete entry;

	foreach (MetadataComponent *provider, ownedProviders) Registry::Get().DeleteComponent(provider);

	DeleteObject(mainWnd_titlebar);
	DeleteObject(mainWnd);
	DeleteObject(divbar);

	DeleteObject(group_match);
	DeleteObject(text_match);
	DeleteObject(list_match);

	DeleteObject(text_lookup);
	DeleteObject(text_id);
	DeleteObject(edit_id);
	DeleteObject(btn_lookup);
	DeleteObject(text_id_status);

	DeleteObject(text_preview);
	DeleteObject(edit_preview);
	DeleteObject(text_loading_preview);
	DeleteObject(image_art);
	DeleteObject(text_loading_art);

	if (check_display != NIL) DeleteObject(check_display);

	DeleteObject(btn_ok);
	DeleteObject(btn_cancel);
}

const Error &freac::MetadataMatchDlg::ShowDialog()
{
	/* WaitUntilClosed shows the window. It does not show it again if
	 * it closed meanwhile.
	 */
	mainWnd->WaitUntilClosed();

	/* OK and "none" are a success, as in the result.
	 */
	if (result == MATCH_SELECTED || result == MATCH_NONE) error = Success();
	else						      error = Error();

	return error;
}

/* Select the first match when the window appears, so that the preview
 * thread does not change widgets that are being set up.
 */
Void freac::MetadataMatchDlg::OnShow()
{
	GUI::Application::Lock	 lock;

	if (shown) return;

	shown = True;

	if (list_match->Length() > 0) list_match->SelectNthEntry(0);
}

/* Add a match to the list widget and make an entry for it. The caller
 * holds the application lock, or the window is not shown yet, and does
 * not hold stateMutex, because adding a list item can paint, and some
 * backends wait for a native window lock while they paint. The caller
 * adds the entry to entries.
 */
freac::MetadataMatchDlg::MatchEntry *freac::MetadataMatchDlg::CreateEntry(MetadataComponent *provider, const String &providerID, const MetadataMatch &match)
{
	MatchEntry	*entry = new MatchEntry();

	entry->provider	  = provider;
	entry->providerID = providerID;
	entry->recordID	  = match.recordID;
	entry->state	  = ReadNone;
	entry->artState	  = ReadNone;
	entry->listEntry  = list_match->AddEntry(String(Registry::TranslateComponentName(provider->GetName(), provider->GetType())).Append(ListEntry::tabDelimiter).Append(match.title));

	return entry;
}

/* The entry of a list item, or NIL for "none". The caller holds
 * stateMutex.
 */
freac::MetadataMatchDlg::MatchEntry *freac::MetadataMatchDlg::FindEntry(const ListEntry *listEntry)
{
	if (listEntry == NIL) return NIL;

	foreach (MatchEntry *entry, entries) if (entry->listEntry == listEntry) return entry;

	return NIL;
}

/* The entry of the selected list item. The caller holds the
 * application lock.
 */
freac::MetadataMatchDlg::MatchEntry *freac::MetadataMatchDlg::GetSelectedEntry()
{
	ListEntry	*selected = list_match->GetSelectedEntry();

	Threads::Lock	 lock(stateMutex);

	return FindEntry(selected);
}

Void freac::MetadataMatchDlg::OnChangeSize(const Size &nSize)
{
	BoCA::Config	*config = BoCA::Config::Get();

	config->SetIntValue(Config::CategoryDialogsID, Config::DialogsMetadataMatchSizeXID, mainWnd->GetSize().cx);
	config->SetIntValue(Config::CategoryDialogsID, Config::DialogsMetadataMatchSizeYID, mainWnd->GetSize().cy);

	Layout();
}

/* The list takes the upper half of the space, the preview the rest.
 * The ID row and its status line are at the bottom of the group.
 */
Void freac::MetadataMatchDlg::Layout()
{
	Rect	 clientRect = Rect(mainWnd->GetMainLayer()->GetPosition(), mainWnd->GetMainLayer()->GetSize());
	Size	 clientSize = Size(clientRect.right - clientRect.left, clientRect.bottom - clientRect.top);

	group_match->SetSize(clientSize - Size(windowMargin, 58));

	Int	 width	 = group_match->GetWidth() - 2 * groupMargin;
	Int	 rowY	 = group_match->GetHeight() - 56;
	Int	 space	 = rowY - 40 - 27;
	Int	 editX	 = groupMargin + text_id->GetUnscaledTextWidth() + rowSpacing;
	Int	 buttonX = group_match->GetWidth() - groupMargin - btn_lookup->GetWidth();

	list_match->SetSize(Size(width, space / 2));

	text_lookup->SetY(27 + space / 2 + 8);
	text_id->SetY(text_lookup->GetY() + 22);

	edit_id->SetPosition(Point(editX, text_id->GetY() - 3));
	edit_id->SetWidth(buttonX - rowSpacing - editX);

	btn_lookup->SetPosition(Point(buttonX, edit_id->GetY() - 1));

	text_id_status->SetY(btn_lookup->GetY() + 25);

	text_preview->SetY(text_id_status->GetY() + 16);

	/* Album art takes a square on the right of the preview.
	 */
	Int	 previewY      = text_preview->GetY() + 19;
	Int	 previewHeight = group_match->GetHeight() - previewY - 10;
	Int	 artWidth      = artVisible ? Math::Min(previewHeight, width / 2) : 0;

	edit_preview->SetPosition(Point(10, previewY));
	edit_preview->SetSize(Size(artVisible ? width - artWidth - rowSpacing : width, previewHeight));

	if (artVisible)
	{
		image_art->SetMetrics(Point(groupMargin + width - artWidth, previewY), Size(artWidth, artWidth));

		text_loading_art->SetPosition(image_art->GetPosition() + Point((artWidth - text_loading_art->GetUnscaledTextWidth()) / 2, (artWidth - text_loading_art->GetUnscaledTextHeight()) / 2));
	}

	text_loading_preview->SetPosition(edit_preview->GetPosition() + Point((edit_preview->GetWidth() - text_loading_preview->GetUnscaledTextWidth()) / 2, (edit_preview->GetHeight() - text_loading_preview->GetUnscaledTextHeight()) / 2));
}

/* Make the preview, the loading note and OK fit the read state of an
 * entry; NIL is the "none" entry. The caller holds the application
 * lock.
 */
Void freac::MetadataMatchDlg::ShowEntry(MatchEntry *entry)
{
	ReadState	 state = ReadLoaded;
	String		 text;

	if (entry != NIL)
	{
		Threads::Lock	 lock(stateMutex);

		state = entry->state;
		text  = state == ReadLoaded ? entry->preview : entry->error;
	}

	/* Clearing the preview paints over the loading note, so hide the
	 * note first and show it again afterwards.
	 */
	text_loading_preview->Hide();

	if	(entry == NIL || state == ReadNone) edit_preview->SetText(NIL);
	else if (state == ReadLoaded)		    edit_preview->SetText(text);
	else					    edit_preview->SetText(String(BoCA::I18n::Get()->TranslateString("Unable to load preview.", "Metadata::Query")).Append("\n").Append(text));

	if (entry != NIL && state == ReadNone) text_loading_preview->Show();

	if (list_match->GetSelectedEntry() != NIL && state == ReadLoaded) btn_ok->Activate();
	else								  btn_ok->Deactivate();

	/* The record names the album art, so it is loaded after the record.
	 */
	RequestArt(state == ReadLoaded ? entry : NIL);
	ShowArt(state == ReadLoaded ? entry : NIL);
}

/* Show the album art of an entry, a note while it is loading or, if
 * there is none, use the whole width for the preview text. The caller
 * holds the application lock.
 */
Void freac::MetadataMatchDlg::ShowArt(MatchEntry *entry)
{
	ReadState	 state = ReadFailed;
	Bitmap		 art;

	if (entry != NIL)
	{
		Threads::Lock	 lock(stateMutex);

		state = entry->artState;
		art   = entry->art;
	}

	image_art->Hide();
	text_loading_art->Hide();

	if (artVisible != (state != ReadFailed))
	{
		artVisible = !artVisible;

		Layout();
	}

	if (state == ReadLoaded)
	{
		image_art->SetBitmap(art);
		image_art->Show();
	}
	else if (state == ReadNone)
	{
		text_loading_art->Show();
	}
}

/* Ask the album art thread to load the art of an entry. A download for
 * another entry is canceled. NIL only cancels. The caller holds the
 * application lock.
 */
Void freac::MetadataMatchDlg::RequestArt(MatchEntry *entry)
{
	Threads::Lock	 lock(stateMutex);

	if (closing) return;

	wantedArt = entry;

	if (artProvider != NIL && readingArt != entry) { artProvider->Cancel(); artCanceled = True; }

	if (entry == NIL || entry->artState != ReadNone || artRunning) return;

	/* Keep the lock until the thread is in the list. This can run on
	 * another worker thread, and WaitForThreads must not miss it.
	 */
	artRunning = True;

	threads.Add(NonBlocking0<>(&MetadataMatchDlg::ArtThread, this).Call());
}

/* Show the record of the selected entry, or ask the preview thread to
 * read it. A failed read is tried again, also when the user clicks the
 * selected row again. The caller holds the application lock.
 */
Void freac::MetadataMatchDlg::SelectEntry()
{
	if (closing) return;

	MatchEntry	*entry = GetSelectedEntry();
	Bool		 start = False;

	{
		Threads::Lock	 lock(stateMutex);

		if (entry != NIL && entry->state == ReadFailed) entry->state = ReadNone;

		wanted = entry;

		if (entry != NIL && entry->state == ReadNone && !previewRunning) { previewRunning = True; start = True; }
	}

	ShowEntry(entry);

	if (!start) return;

	Threads::Thread	*thread = NonBlocking0<>(&MetadataMatchDlg::PreviewThread, this).Call();

	Threads::Lock	 lock(stateMutex);

	threads.Add(thread);
}

/* Read the records that the user wants to see, one at a time, until
 * the wanted entry is read or the dialog closes. Selecting entries fast
 * only replaces the wanted entry, so there is never more than one
 * preview thread.
 */
Void freac::MetadataMatchDlg::PreviewThread()
{
	while (True)
	{
		MatchEntry		*entry;
		MetadataComponent	*provider;
		String			 providerID;
		String			 recordID;

		{
			Threads::Lock	 lock(stateMutex);

			if (closing || wanted == NIL || wanted->state != ReadNone) { previewRunning = False; return; }

			entry	   = wanted;
			provider   = entry->provider;
			providerID = entry->providerID;
			recordID   = entry->recordID;
		}

		RecordData	 data;
		Bool		 success = False;
		String		 error;

		{
			Threads::Lock	 lock(providerMutex);

			/* Check again after waiting for the provider, and register
			 * the read, so that closing cancels this provider.
			 */
			{
				Threads::Lock	 lock(stateMutex);

				if (closing) { previewRunning = False; return; }

				readProvider = provider;
			}

			provider->SetConfiguration(BoCA::Config::Get());

			success = provider->Read(recordID, data);

			if (!success) error = String(Registry::TranslateComponentName(provider->GetName(), provider->GetType())).Append(": ").Append(provider->GetErrorString());

			Threads::Lock	 stateLock(stateMutex);

			readProvider = NIL;
		}

		if (success && data.provider == NIL) data.provider = providerID;

		String	 preview = success ? GetPreviewText(data) : String();

		GUI::Application::Lock	 lock;

		Bool	 show;

		{
			Threads::Lock	 lock(stateMutex);

			/* An ID lookup can give the entry a new provider meanwhile.
			 */
			if (entry->provider == provider && entry->state == ReadNone)
			{
				if (success) { entry->record = data;  entry->preview = preview; entry->state = ReadLoaded; }
				else	     { entry->error  = error; entry->state = ReadFailed; }
			}

			show = !closing && wanted == entry;
		}

		if (show) ShowEntry(entry);
	}
}

/* Load the album art that the user wants to see, until the wanted entry
 * has it or the dialog closes. This works like PreviewThread, but does
 * not hold up reading the records.
 */
Void freac::MetadataMatchDlg::ArtThread()
{
	while (True)
	{
		MatchEntry	*entry;
		String		 providerID;
		RecordData	 data;

		{
			Threads::Lock	 lock(stateMutex);

			if (closing || wantedArt == NIL || wantedArt->artState != ReadNone) { artRunning = False; return; }

			entry	   = wantedArt;
			providerID = entry->providerID;
			data	   = entry->record;
		}

		MetadataComponent	*provider = MetadataLookup::CreateProvider(providerID);
		Bitmap			 art;
		Bool			 success  = False;
		Bool			 canceled = False;

		if (provider != NIL)
		{
			provider->SetConfiguration(BoCA::Config::Get());

			/* Register the provider, so that it can be canceled.
			 */
			{
				Threads::Lock	 lock(stateMutex);

				artCanceled = (closing || wantedArt != entry);
				canceled    = artCanceled;

				if (!canceled) { artProvider = provider; readingArt = entry; }
			}

			if (!canceled) success = ReadArt(provider, data, art);

			{
				Threads::Lock	 lock(stateMutex);

				canceled    = artCanceled;

				artProvider = NIL;
				readingArt  = NIL;
			}

			Registry::Get().DeleteComponent(provider);
		}

		GUI::Application::Lock	 appLock;

		Bool	 show;

		{
			Threads::Lock	 lock(stateMutex);

			/* A canceled download is tried again when the user
			 * selects the entry again.
			 */
			if	(success)   { entry->art = art; entry->artState = ReadLoaded; }
			else if (!canceled)		      entry->artState = ReadFailed;

			show = !closing && wantedArt == entry;
		}

		if (show) ShowArt(entry);
	}
}

/* Read a small version of the front cover, or of the first picture if
 * there is no front cover.
 */
Bool freac::MetadataMatchDlg::ReadArt(MetadataComponent *provider, const RecordData &data, Bitmap &art)
{
	Array<MetadataPicture>	 pictures;

	if (!provider->CanReadPictures() || !provider->QueryPictures(data, pictures) || pictures.Length() == 0) return False;

	Int	 index = 0;

	for (Int i = pictures.Length() - 1; i >= 0; i--) if (pictures.GetNth(i).type == 3) index = i;

	const MetadataPicture	&info = pictures.GetNth(index);
	Picture			 picture;

	if (!provider->ReadPicture(info.pictureID, info.GetBestSize(artSize), picture)) return False;

	art = picture.GetBitmap();

	return art != NIL;
}

/* One line for each track, with the track artist if it differs from
 * the disc artist. The number is the track number of the record, or the
 * position if the record has none.
 */
String freac::MetadataMatchDlg::GetPreviewText(const RecordData &data)
{
	String	 preview;

	for (Int i = 0; i < data.tracks.Length(); i++)
	{
		const Info	&info	= data.tracks.GetNth(i);
		Int		 number = info.track > 0 ? info.track : i + 1;

		if (i > 0) preview.Append("\n");

		preview.Append(number < 10 ? "0" : NIL).Append(String::FromInt(number)).Append(": ");

		if (info.artist != NIL && info.artist != data.disc.artist) preview.Append(info.artist).Append(" - ");

		preview.Append(info.title);
	}

	return preview;
}

/* Scroll the list until a list item is visible. A visible item keeps
 * the scroll position. The list scrolls only in steps, so step toward
 * the item; each step moves less than one row, so Length steps for
 * each row reach any item. The caller holds the application lock.
 */
Void freac::MetadataMatchDlg::ScrollTo(ListEntry *listEntry)
{
	if (listEntry->IsVisibleDirect()) return;

	Int	 target = -1;
	Int	 first	= -1;

	for (Int i = 0; i < list_match->Length(); i++)
	{
		ListEntry	*entry = list_match->GetNthEntry(i);

		if (entry == listEntry)				 target = i;
		if (first == -1 && entry->IsVisibleDirect()) first  = i;
	}

	if (target == -1) return;

	Bool	 down = (first == -1 || target > first);

	for (Int i = 0; i < 4 * list_match->Length() && !listEntry->IsVisibleDirect(); i++)
	{
		if (down) list_match->ScrollDown(1);
		else	  list_match->ScrollUp(1);
	}
}

/* Start to close: the closing flag keeps the threads away from the
 * widgets, and the running provider requests are canceled, each
 * provider once. This does not wait.
 */
Void freac::MetadataMatchDlg::BeginClose()
{
	GUI::Application::Lock	 appLock;
	Threads::Lock		 lock(stateMutex);

	if (closing) return;

	closing	  = True;
	wanted	  = NIL;
	wantedArt = NIL;

	if (artProvider != NIL) { artProvider->Cancel(); artCanceled = True; }

	Array<MetadataComponent *>	 providers;

	foreach (MatchEntry *entry, entries)
	{
		Bool	 listed = False;

		foreach (MetadataComponent *provider, providers) if (provider == entry->provider) listed = True;

		if (!listed) providers.Add(entry->provider);
	}

	/* Also cancel the requests in progress. The provider of a preview
	 * read can be one that no row uses any more.
	 */
	if (idProvider	 != NIL) providers.Add(idProvider);
	if (readProvider != NIL) providers.Add(readProvider);

	foreach (MetadataComponent *provider, providers) provider->Cancel();
}

/* Wait until the threads end. This runs on the lookup thread, after
 * the window closed. The threads are never stopped, because a stopped
 * thread could still hold a mutex or use a provider. A request that
 * cannot be canceled keeps this and the query dialog waiting.
 */
Void freac::MetadataMatchDlg::WaitForThreads()
{
	Array<Threads::Thread *>	 threads;

	{
		Threads::Lock	 lock(stateMutex);

		threads = this->threads;
	}

	Int	 suspendCount = GUI::Application::Lock::SuspendLock();

	foreach (Threads::Thread *thread, threads) thread->Wait();

	GUI::Application::Lock::ResumeLock(suspendCount);

	Threads::Lock	 lock(stateMutex);

	this->threads.RemoveAll();
}

/* Start an ID lookup on a worker thread. The field stays inactive until
 * the lookup ends, so the result belongs to the text in the field.
 */
Void freac::MetadataMatchDlg::StartLookUpID()
{
	String	 text = edit_id->GetText().Trim();

	if (closing || text == NIL || !btn_lookup->IsActive()) return;

	btn_lookup->Deactivate();
	edit_id->Deactivate();

	text_id_status->SetText(BoCA::I18n::Get()->AddEllipsis(BoCA::I18n::Get()->TranslateString("Looking up", "Metadata::Query")));

	Threads::Thread	*thread = NonBlocking1<String>(&MetadataMatchDlg::LookUpID, this).Call(text);

	Threads::Lock	 lock(stateMutex);

	threads.Add(thread);
}

/* Find the first ID provider that takes the text and query it. New
 * matches are added to the list. A match that is in the list already is
 * selected; if its record is not loaded, it gets the new query result,
 * because a provider reads a match only from its last query. The
 * provider then belongs to ownedProviders.
 */
Void freac::MetadataMatchDlg::LookUpID(String text)
{
	Registry		&boca	  = Registry::Get();

	MetadataComponent	*provider = NIL;
	String			 providerID;
	String			 id;

	foreach (const String &candidateID, idProviderIDs)
	{
		MetadataComponent	*candidate = MetadataLookup::CreateProvider(candidateID);

		if (candidate == NIL) continue;

		id = candidate->NormalizeRecordID(text);

		if (id != NIL)
		{
			/* Register the provider, so that a closing dialog can
			 * cancel its query.
			 */
			Threads::Lock	 lock(stateMutex);

			provider   = candidate;
			providerID = candidateID;
			idProvider = provider;

			break;
		}

		boca.DeleteComponent(candidate);
	}

	IDResult		 outcome = IDNotAccepted;
	String			 error;
	String			 providerError;
	Array<MetadataMatch>	 matches;

	if (provider != NIL)
	{
		RecordData	 query = known;

		query.disc.SetOtherInfo(INFO_METADATA_RECORDID, id);

		Int	 queryResult = METADATA_QUERY_RESULT_NONE;

		{
			Threads::Lock	 lock(providerMutex);

			/* Check for close after waiting for the provider.
			 */
			Bool	 skip;

			{
				Threads::Lock	 lock(stateMutex);

				skip = closing;
			}

			if (!skip)
			{
				provider->SetConfiguration(BoCA::Config::Get());

				queryResult = provider->Query(query, matches);
			}
		}

		if	(queryResult == METADATA_QUERY_RESULT_ERROR) { outcome = IDError; error = provider->GetErrorString(); matches.RemoveAll(); }
		else if (matches.Length() == 0)			       outcome = IDNotFound;
		else						       outcome = IDFound;

		/* The error as the lookup records it, for Cancel.
		 */
		if (outcome == IDError) providerError = String(Registry::TranslateComponentName(provider->GetName(), provider->GetType())).Append(": ").Append(error);
	}

	/* Change the list and the widgets only under the application lock,
	 * and not at all while the dialog closes.
	 */
	GUI::Application::Lock	 appLock;

	ListEntry		*first	    = NIL;
	Bool			 firstIsNew = False;
	Bool			 used	    = False;
	Bool			 close;
	Array<MetadataMatch>	 newMatches;

	/* Sort the matches into rows that exist and new ones. Only the
	 * application lock keeps other threads from adding rows meanwhile,
	 * because stateMutex is not held while widgets change.
	 */
	{
		Threads::Lock	 lock(stateMutex);

		idProvider	  = NIL;
		close		  = closing;

		/* Keep the error of the last ID lookup for Cancel.
		 */
		idError		  = providerError;
		idErrorProviderID = providerID;

		if (close) matches.RemoveAll();

		for (Int i = 0; i < matches.Length(); i++)
		{
			const MetadataMatch	&match = matches.GetNth(i);
			MatchEntry		*entry = NIL;

			foreach (MatchEntry *existing, entries) if (existing->providerID == providerID && existing->recordID == match.recordID) { entry = existing; break; }

			/* If the first result is new, it is the first new row.
			 */
			if (entry == NIL) { newMatches.Add(match); if (i == 0) firstIsNew = True; continue; }

			if (entry->state != ReadLoaded) { entry->provider = provider; entry->state = ReadNone; used = True; }

			if (i == 0) first = entry->listEntry;
		}
	}

	foreach (const MetadataMatch &match, newMatches)
	{
		MatchEntry	*entry = CreateEntry(provider, providerID, match);

		if (firstIsNew && first == NIL) first = entry->listEntry;

		Threads::Lock	 lock(stateMutex);

		entries.Add(entry);

		used = True;
	}

	if (used)
	{
		Threads::Lock	 lock(stateMutex);

		ownedProviders.Add(provider);
	}

	if (provider != NIL && !used) boca.DeleteComponent(provider);

	if (close) return;

	/* Translate here, under the application lock, because translating
	 * with a context changes the shared context of I18n.
	 */
	BoCA::I18n	*i18n = BoCA::I18n::Get();
	String		 status;

	if	(outcome == IDNotAccepted) status = i18n->TranslateString("No provider accepts this ID or URL.", "Metadata::Query");
	else if (outcome == IDNotFound)	   status = i18n->TranslateString("No release with a disc like this one was found for this ID.", "Metadata::Query");
	else if (outcome == IDError)	   status = i18n->TranslateString("Unable to look up this ID: %1", "Metadata::Query").Replace("%1", error);

	text_id_status->SetText(status);

	edit_id->Activate();
	btn_lookup->Activate();

	if (first == NIL) return;

	/* Selecting another entry emits onSelectEntry, which loads its
	 * preview. For the selected entry, load it here.
	 */
	ScrollTo(first);

	if (list_match->GetSelectedEntry() == first) SelectEntry();
	else					     list_match->SelectEntry(first);
}

Void freac::MetadataMatchDlg::OK()
{
	MatchEntry	*entry = GetSelectedEntry();

	{
		Threads::Lock	 lock(stateMutex);

		if (entry != NIL && entry->state != ReadLoaded) return;

		if (entry != NIL) { record = entry->record; result = MATCH_SELECTED; }
		else		  {			    result = MATCH_NONE;     }
	}

	mainWnd->Hide();

	BeginClose();

	mainWnd->Close();
}

/* The result of Cancel. With matches of a provider, Cancel stops the
 * lookup. Without matches, Cancel means that no record fits, unless the
 * record of the selected match could not be read or the last ID lookup
 * failed. Then the lookup records the error, so that the caller can
 * offer to repeat the query later.
 */
Int freac::MetadataMatchDlg::GetCancelResult()
{
	if (!notFound) return MATCH_CANCELED;

	MatchEntry	*entry = GetSelectedEntry();

	Threads::Lock	 lock(stateMutex);

	record = BoCA::RecordData();

	if (entry != NIL && entry->state == ReadFailed)
	{
		record.provider	= entry->providerID;
		errorString	= entry->error;

		return MATCH_ERROR;
	}

	if (idError != NIL)
	{
		record.provider	= idErrorProviderID;
		errorString	= idError;

		return MATCH_ERROR;
	}

	return MATCH_NONE;
}

Void freac::MetadataMatchDlg::Cancel()
{
	result = GetCancelResult();

	mainWnd->Hide();

	BeginClose();

	mainWnd->Close();
}

/* The title bar close button works like Cancel. OK and Cancel start to
 * close before they close the window.
 */
Bool freac::MetadataMatchDlg::CloseWindow()
{
	if (closing) return True;

	result = GetCancelResult();

	BeginClose();

	return True;
}
