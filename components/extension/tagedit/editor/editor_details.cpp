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

#include "editor_details.h"
#include "../utilities.h"

using namespace smooth::IO;
using namespace smooth::GUI::Dialogs;

/* Convert a localized number entered in an edit field to the form
 * used in tags. Keep the original value if the field was not changed
 * to preserve values that are not plain numbers, e.g. full dates.
 */
static String GetNumberValue(const String &text, const String &original)
{
	if (text == BoCA::I18n::LocalizeNumberString(original)) return original;
	if (text.Trim() == NIL)					return NIL;

	return String::FromFloat(BoCA::I18n::ParseLocalizedFloat(text));
}

BoCA::LayerTagDetails::LayerTagDetails() : Editor("Details")
{
	group_details		= new GroupBox(NIL, Point(7, 10), Size(400, 174));

	text_albumartist	= new Text(NIL, Point(9, 13));
	text_band		= new Text(NIL, text_albumartist->GetPosition() + Point(0, 27));
	text_conductor		= new Text(NIL, text_band->GetPosition() + Point(0, 27));
	text_composer		= new Text(NIL, text_conductor->GetPosition() + Point(0, 27));
	text_textwriter		= new Text(NIL, text_composer->GetPosition() + Point(0, 27));
	text_remix		= new Text(NIL, text_textwriter->GetPosition() + Point(0, 27));

	edit_albumartist	= new MultiValueEditBox(INFO_ALBUMARTIST, text_albumartist, text_albumartist->GetPosition() + Point(7, -3), Size(300, 0));
	edit_albumartist->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_albumartist->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_band		= new MultiValueEditBox(INFO_BAND, text_band, text_band->GetPosition() + Point(7, -3), Size(300, 0));
	edit_band->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_band->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_conductor		= new MultiValueEditBox(INFO_CONDUCTOR, text_conductor, text_conductor->GetPosition() + Point(7, -3), Size(300, 0));
	edit_conductor->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_conductor->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_composer		= new MultiValueEditBox(INFO_COMPOSER, text_composer, text_composer->GetPosition() + Point(7, -3), Size(300, 0));
	edit_composer->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_composer->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_textwriter		= new MultiValueEditBox(INFO_LYRICIST, text_textwriter, text_textwriter->GetPosition() + Point(7, -3), Size(300, 0));
	edit_textwriter->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_textwriter->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_remix		= new MultiValueEditBox(INFO_REMIXER, text_remix, text_remix->GetPosition() + Point(7, -3), Size(300, 0));
	edit_remix->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_remix->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	group_details->Add(text_albumartist);
	group_details->Add(edit_albumartist);
	group_details->Add(text_band);
	group_details->Add(edit_band);
	group_details->Add(text_conductor);
	group_details->Add(edit_conductor);
	group_details->Add(text_composer);
	group_details->Add(edit_composer);
	group_details->Add(text_textwriter);
	group_details->Add(edit_textwriter);
	group_details->Add(text_remix);
	group_details->Add(edit_remix);

	Add(group_details);

	group_original		= new GroupBox(NIL, Point(7, 10), Size(400, 120));

	text_oartist		= new Text(NIL, Point(9, 13));
	text_oalbum		= new Text(NIL, text_oartist->GetPosition() + Point(0, 27));
	text_otextwriter	= new Text(NIL, text_oalbum->GetPosition() + Point(0, 27));
	text_oyear		= new Text(NIL, text_otextwriter->GetPosition() + Point(0, 27));

	edit_oartist		= new MultiValueEditBox(INFO_ORIG_ARTIST, text_oartist, text_oartist->GetPosition() + Point(7, -3), Size(300, 0));
	edit_oartist->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_oartist->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_oalbum		= new MultiValueEditBox(INFO_ORIG_ALBUM, text_oalbum, text_oalbum->GetPosition() + Point(7, -3), Size(300, 0));
	edit_oalbum->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_oalbum->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_otextwriter	= new MultiValueEditBox(INFO_ORIG_LYRICIST, text_otextwriter, text_otextwriter->GetPosition() + Point(7, -3), Size(300, 0));
	edit_otextwriter->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_otextwriter->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	edit_oyear		= new EditBox(text_oyear->GetPosition() + Point(7, -3), Size(50, 0), 4);
	edit_oyear->SetFlags(EDB_NUMERIC);
	edit_oyear->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);

	group_original->Add(text_oartist);
	group_original->Add(edit_oartist);
	group_original->Add(text_oalbum);
	group_original->Add(edit_oalbum);
	group_original->Add(text_otextwriter);
	group_original->Add(edit_otextwriter);
	group_original->Add(text_oyear);
	group_original->Add(edit_oyear);

	Add(group_original);

	group_musical		= new GroupBox(NIL, Point(7, 145), Size(400, 39));

	text_initialkey		= new Text(NIL, Point(9, 13));

	edit_initialkey		= new MultiValueEditBox(INFO_INITIALKEY, text_initialkey, text_initialkey->GetPosition() + Point(7, -3), Size(50, 0));
	edit_initialkey->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);
	edit_initialkey->onRequestValueList.Connect(&LayerTagDetails::OnRequestValueList, this);

	text_tempo		= new Text(NIL, Point(9, 13));
	text_tempo->SetOrientation(OR_UPPERRIGHT);

	edit_tempo		= new EditBox(text_tempo->GetPosition() + Point(7, -3), Size(40, 0), 5);
	edit_tempo->SetFlags(EDB_NUMERIC);
	edit_tempo->SetOrientation(OR_UPPERRIGHT);
	edit_tempo->onInput.Connect(&LayerTagDetails::OnModifyTrack, this);

	text_tempo_bpm		= new Text(NIL, Point(9, 13));
	text_tempo_bpm->SetOrientation(OR_UPPERRIGHT);

	group_musical->Add(text_initialkey);
	group_musical->Add(edit_initialkey);

	group_musical->Add(text_tempo);
	group_musical->Add(edit_tempo);
	group_musical->Add(text_tempo_bpm);

	Add(group_musical);

	allowTrackRemoveByDeleteKey.Connect(&LayerTagDetails::AllowTrackRemoveByDeleteKey, this);

	onChangeSize.Connect(&LayerTagDetails::OnChangeSize, this);

	Settings::Get()->onChangeLanguageSettings.Connect(&LayerTagDetails::OnChangeLanguageSettings, this);

	/* Initially deactivate all input fields.
	 */
	OnSelectNone();
}

BoCA::LayerTagDetails::~LayerTagDetails()
{
	Settings::Get()->onChangeLanguageSettings.Disconnect(&LayerTagDetails::OnChangeLanguageSettings, this);

	DeleteObject(group_details);
	DeleteObject(text_albumartist);
	DeleteObject(edit_albumartist);
	DeleteObject(text_band);
	DeleteObject(edit_band);
	DeleteObject(text_conductor);
	DeleteObject(edit_conductor);
	DeleteObject(text_composer);
	DeleteObject(edit_composer);
	DeleteObject(text_textwriter);
	DeleteObject(edit_textwriter);
	DeleteObject(text_remix);
	DeleteObject(edit_remix);

	DeleteObject(group_original);
	DeleteObject(text_oartist);
	DeleteObject(edit_oartist);
	DeleteObject(text_oalbum);
	DeleteObject(edit_oalbum);
	DeleteObject(text_otextwriter);
	DeleteObject(edit_otextwriter);
	DeleteObject(text_oyear);
	DeleteObject(edit_oyear);

	DeleteObject(group_musical);
	DeleteObject(text_initialkey);
	DeleteObject(edit_initialkey);
	DeleteObject(text_tempo);
	DeleteObject(edit_tempo);
	DeleteObject(text_tempo_bpm);
}

/* Called when layer size changes.
 * ----
 */
Void BoCA::LayerTagDetails::OnChangeSize(const Size &nSize)
{
	Rect	 clientRect = Rect(GetPosition(), GetSize());
	Size	 clientSize = Size(clientRect.right - clientRect.left, clientRect.bottom - clientRect.top);

	group_details->SetWidth((clientSize.cx - 23) / 2);

	Int	 maxTextSize = Math::Max(Math::Max(Math::Max(text_band->GetUnscaledTextWidth(), text_conductor->GetUnscaledTextWidth()), Math::Max(text_remix->GetUnscaledTextWidth(), text_albumartist->GetUnscaledTextWidth())), Math::Max(text_composer->GetUnscaledTextWidth(), text_textwriter->GetUnscaledTextWidth()));
	Int	 maxTextSize2 = Math::Max(Math::Max(Math::Max(text_oartist->GetUnscaledTextWidth(), text_oalbum->GetUnscaledTextWidth()), Math::Max(text_otextwriter->GetUnscaledTextWidth(), text_oyear->GetUnscaledTextWidth())), text_initialkey->GetUnscaledTextWidth());

	edit_albumartist->SetWidth(group_details->GetWidth() - 26 - maxTextSize);
	edit_band->SetWidth(group_details->GetWidth() - 26 - maxTextSize);
	edit_conductor->SetWidth(group_details->GetWidth() - 26 - maxTextSize);
	edit_composer->SetWidth(group_details->GetWidth() - 26 - maxTextSize);
	edit_textwriter->SetWidth(group_details->GetWidth() - 26 - maxTextSize);
	edit_remix->SetWidth(group_details->GetWidth() - 26 - maxTextSize);

	group_original->SetX((clientSize.cx / 2) + 4);
	group_original->SetWidth((clientSize.cx - 24) / 2 + (clientSize.cx % 2));

	edit_oartist->SetWidth(group_original->GetWidth() - 26 - maxTextSize2);
	edit_oalbum->SetWidth(group_original->GetWidth() - 26 - maxTextSize2);
	edit_otextwriter->SetWidth(group_original->GetWidth() - 26 - maxTextSize2);

	group_musical->SetX((clientSize.cx / 2) + 4);
	group_musical->SetWidth((clientSize.cx - 24) / 2 + (clientSize.cx % 2));

	edit_initialkey->SetWidth(group_musical->GetWidth() - edit_initialkey->GetX() - text_tempo->GetX() - 8);
}

/* Called when application language is changed.
 * ----
 */
Void BoCA::LayerTagDetails::OnChangeLanguageSettings()
{
	I18n	*i18n = I18n::Get();

	i18n->SetContext("Extensions::Tag Editor::Details");

	SetText(i18n->TranslateString("Details"));

	/* Hide all affected widgets prior to changing
	 * labels to avoid flickering.
	 */
	Bool	 prevVisible = IsVisible();

	if (prevVisible) Hide();

	group_details->SetText(i18n->TranslateString("Detailed information"));

	text_albumartist->SetText(i18n->AddColon(i18n->TranslateString("Album artist")));
	text_band->SetText(i18n->AddColon(i18n->TranslateString("Band / orchestra")));
	text_conductor->SetText(i18n->AddColon(i18n->TranslateString("Conductor")));
	text_composer->SetText(i18n->AddColon(i18n->TranslateString("Composer")));
	text_textwriter->SetText(i18n->AddColon(i18n->TranslateString("Lyrics writer")));
	text_remix->SetText(i18n->AddColon(i18n->TranslateString("Modified / remixed by")));

	Int	 maxTextSize = Math::Max(Math::Max(Math::Max(text_band->GetUnscaledTextWidth(), text_conductor->GetUnscaledTextWidth()), Math::Max(text_remix->GetUnscaledTextWidth(), text_albumartist->GetUnscaledTextWidth())), Math::Max(text_composer->GetUnscaledTextWidth(), text_textwriter->GetUnscaledTextWidth()));

	edit_albumartist->SetX(text_albumartist->GetX() + maxTextSize + 7);
	edit_band->SetX(text_band->GetX() + maxTextSize + 7);
	edit_conductor->SetX(text_conductor->GetX() + maxTextSize + 7);
	edit_composer->SetX(text_composer->GetX() + maxTextSize + 7);
	edit_textwriter->SetX(text_textwriter->GetX() + maxTextSize + 7);
	edit_remix->SetX(text_remix->GetX() + maxTextSize + 7);

	group_original->SetText(i18n->TranslateString("Original information"));

	text_oartist->SetText(i18n->AddColon(i18n->TranslateString("Original artist")));
	text_oalbum->SetText(i18n->AddColon(i18n->TranslateString("Original album")));
	text_otextwriter->SetText(i18n->AddColon(i18n->TranslateString("Original lyrics writer")));
	text_oyear->SetText(i18n->AddColon(i18n->TranslateString("Original release year")));

	group_musical->SetText(i18n->TranslateString("Musical key/tempo"));

	text_initialkey->SetText(i18n->AddColon(i18n->TranslateString("Initial key")));
	text_tempo->SetText(i18n->AddColon(i18n->TranslateString("Tempo")));
	text_tempo_bpm->SetText(i18n->TranslateString("BPM"));

	Int	 maxTextSize2 = Math::Max(Math::Max(Math::Max(text_oartist->GetUnscaledTextWidth(), text_oalbum->GetUnscaledTextWidth()), Math::Max(text_otextwriter->GetUnscaledTextWidth(), text_oyear->GetUnscaledTextWidth())), text_initialkey->GetUnscaledTextWidth());

	edit_oartist->SetX(text_oartist->GetX() + maxTextSize2 + 7);
	edit_oalbum->SetX(text_oalbum->GetX() + maxTextSize2 + 7);
	edit_otextwriter->SetX(text_otextwriter->GetX() + maxTextSize2 + 7);
	edit_oyear->SetX(text_oyear->GetX() + maxTextSize2 + 7);

	edit_initialkey->SetX(text_initialkey->GetX() + maxTextSize2 + 7);

	text_tempo_bpm->SetX(text_tempo_bpm->GetUnscaledTextWidth() + 9);
	edit_tempo->SetX(text_tempo_bpm->GetX() + edit_tempo->GetWidth() + 7);
	text_tempo->SetX(edit_tempo->GetX() + text_tempo->GetUnscaledTextWidth() + 7);

	/* OnChangeSize will correct sizes of any other widgets.
	 */
	OnChangeSize(GetSize());

	/* Show all widgets again.
	 */
	if (prevVisible) Show();
}

EditBox *BoCA::LayerTagDetails::GetActiveEditBox()
{
	if	(edit_albumartist->IsFocussed()) return edit_albumartist;
	else if	(edit_band->IsFocussed())	 return edit_band;
	else if	(edit_conductor->IsFocussed())	 return edit_conductor;
	else if	(edit_composer->IsFocussed())	 return edit_composer;
	else if	(edit_textwriter->IsFocussed())	 return edit_textwriter;
	else if	(edit_remix->IsFocussed())	 return edit_remix;

	else if	(edit_oartist->IsFocussed())	 return edit_oartist;
	else if	(edit_oalbum->IsFocussed())	 return edit_oalbum;
	else if	(edit_otextwriter->IsFocussed()) return edit_otextwriter;
	else if	(edit_oyear->IsFocussed())	 return edit_oyear;

	else if	(edit_initialkey->IsFocussed())	 return edit_initialkey;
	else if	(edit_tempo->IsFocussed())	 return edit_tempo;

	return NIL;
}

Bool BoCA::LayerTagDetails::AllowTrackRemoveByDeleteKey()
{
	if (IsVisible() && GetActiveEditBox() != NIL) return False;

	return True;
}

/* Called when a track is selected from the list.
 * ----
 * Copy new info to track and update input fields.
 */
Void BoCA::LayerTagDetails::OnSelectTrack(const Track &nTrack)
{
	if (ignoreSelect || &nTrack == &track) return;

	Surface	*surface = (IsVisible() ? GetDrawSurface() : NIL);

	if (surface) surface->StartPaint(GetVisibleArea());

	OnSelectNone();

	track = nTrack;

	group_details->Activate();

	text_albumartist->Activate();
	edit_albumartist->Activate();

	group_original->Activate();
	group_musical->Activate();

	text_initialkey->Activate();
	edit_initialkey->Activate();

	text_tempo->Activate();
	edit_tempo->Activate();
	text_tempo_bpm->Activate();

	const Info	&info = track.GetInfo();

	foreach (const String &pair, info.other)
	{
		String	 key   = pair.Head(pair.Find(":"));
		String	 value = pair.Tail(pair.Length() - pair.Find(":") - 1);

		if	(key == INFO_ORIG_YEAR)	    edit_oyear->SetText(I18n::LocalizeNumberString(value));
		else if	(key == INFO_BPM)	    edit_tempo->SetText(I18n::LocalizeNumberString(value));
	}

	edit_albumartist->SetValues(Info::GetOtherInfoList(&info, INFO_ALBUMARTIST));
	edit_band->SetValues(Info::GetOtherInfoList(&info, INFO_BAND));
	edit_conductor->SetValues(Info::GetOtherInfoList(&info, INFO_CONDUCTOR));
	edit_composer->SetValues(Info::GetOtherInfoList(&info, INFO_COMPOSER));
	edit_textwriter->SetValues(Info::GetOtherInfoList(&info, INFO_LYRICIST));
	edit_remix->SetValues(Info::GetOtherInfoList(&info, INFO_REMIXER));
	edit_oartist->SetValues(Info::GetOtherInfoList(&info, INFO_ORIG_ARTIST));
	edit_oalbum->SetValues(Info::GetOtherInfoList(&info, INFO_ORIG_ALBUM));
	edit_otextwriter->SetValues(Info::GetOtherInfoList(&info, INFO_ORIG_LYRICIST));

	edit_initialkey->SetValues(Info::GetOtherInfoList(&info, INFO_INITIALKEY));

	EditBox	*activeEditBox = GetActiveEditBox();

	if (activeEditBox != NIL)
	{
		activeEditBox->SetFocus();
		activeEditBox->MarkAll();
	}

	if (surface) surface->EndPaint();
}

/* Called when an album is selected from the list.
 * ----
 * Copy new info to track and update input fields.
 */
Void BoCA::LayerTagDetails::OnSelectAlbum(const Track &nTrack)
{
	if (ignoreSelect || &nTrack == &track) return;

	Surface	*surface = (IsVisible() ? GetDrawSurface() : NIL);

	if (surface) surface->StartPaint(GetVisibleArea());

	OnSelectNone();

	track = nTrack;

	group_details->Activate();

	text_albumartist->Deactivate();
	edit_albumartist->Deactivate();

	group_original->Activate();
	group_musical->Deactivate();

	text_initialkey->Deactivate();
	edit_initialkey->Deactivate();

	text_tempo->Deactivate();
	edit_tempo->Deactivate();
	text_tempo_bpm->Deactivate();

	const Info	&info = track.GetInfo();

	foreach (const String &pair, info.other)
	{
		String	 key   = pair.Head(pair.Find(":"));
		String	 value = pair.Tail(pair.Length() - pair.Find(":") - 1);

		if	(key == INFO_ORIG_YEAR)	    edit_oyear->SetText(I18n::LocalizeNumberString(value));
	}

	edit_albumartist->SetValues(Info::GetOtherInfoList(&info, INFO_ALBUMARTIST));
	edit_band->SetValues(Info::GetOtherInfoList(&info, INFO_BAND));
	edit_conductor->SetValues(Info::GetOtherInfoList(&info, INFO_CONDUCTOR));
	edit_composer->SetValues(Info::GetOtherInfoList(&info, INFO_COMPOSER));
	edit_textwriter->SetValues(Info::GetOtherInfoList(&info, INFO_LYRICIST));
	edit_remix->SetValues(Info::GetOtherInfoList(&info, INFO_REMIXER));
	edit_oartist->SetValues(Info::GetOtherInfoList(&info, INFO_ORIG_ARTIST));
	edit_oalbum->SetValues(Info::GetOtherInfoList(&info, INFO_ORIG_ALBUM));
	edit_otextwriter->SetValues(Info::GetOtherInfoList(&info, INFO_ORIG_LYRICIST));

	EditBox	*activeEditBox = GetActiveEditBox();

	if (activeEditBox != NIL)
	{
		activeEditBox->SetFocus();
		activeEditBox->MarkAll();
	}

	if (surface) surface->EndPaint();
}

/* Called when the last track is removed from the list.
 * ----
 * Clear and deactivate all input fields.
 */
Void BoCA::LayerTagDetails::OnSelectNone()
{
	Surface	*surface = (IsVisible() ? GetDrawSurface() : NIL);

	if (surface) surface->StartPaint(GetVisibleArea());

	edit_albumartist->SetValues(Array<String>());
	edit_band->SetValues(Array<String>());
	edit_conductor->SetValues(Array<String>());
	edit_composer->SetValues(Array<String>());
	edit_textwriter->SetValues(Array<String>());
	edit_remix->SetValues(Array<String>());

	edit_oartist->SetValues(Array<String>());
	edit_oalbum->SetValues(Array<String>());
	edit_otextwriter->SetValues(Array<String>());
	edit_oyear->SetText(NIL);

	edit_initialkey->SetValues(Array<String>());
	edit_tempo->SetText(NIL);

	group_details->Deactivate();
	group_original->Deactivate();
	group_musical->Deactivate();

	if (surface) surface->EndPaint();

	track = NIL;
}

/* Called when a track is modified.
 * ----
 * Write updated info back to track and emit onModifyTrack.
 */
Void BoCA::LayerTagDetails::OnModifyTrack()
{
	Info	 info = track.GetInfo();

	if (!edit_albumartist->IsReadOnly()) info.SetOtherInfo(INFO_ALBUMARTIST,  edit_albumartist->GetText());
	if (!edit_band->IsReadOnly())	     info.SetOtherInfo(INFO_BAND,	  edit_band->GetText());
	if (!edit_conductor->IsReadOnly())   info.SetOtherInfo(INFO_CONDUCTOR,    edit_conductor->GetText());
	if (!edit_composer->IsReadOnly())    info.SetOtherInfo(INFO_COMPOSER,     edit_composer->GetText());
	if (!edit_textwriter->IsReadOnly())  info.SetOtherInfo(INFO_LYRICIST,     edit_textwriter->GetText());
	if (!edit_remix->IsReadOnly())	     info.SetOtherInfo(INFO_REMIXER,	  edit_remix->GetText());

	if (!edit_oartist->IsReadOnly())     info.SetOtherInfo(INFO_ORIG_ARTIST,  edit_oartist->GetText());
	if (!edit_oalbum->IsReadOnly())	     info.SetOtherInfo(INFO_ORIG_ALBUM,   edit_oalbum->GetText());
	if (!edit_otextwriter->IsReadOnly()) info.SetOtherInfo(INFO_ORIG_LYRICIST, edit_otextwriter->GetText());
	info.SetOtherInfo(INFO_ORIG_YEAR,     GetNumberValue(edit_oyear->GetText(), info.GetOtherInfo(INFO_ORIG_YEAR)));

	if (!edit_initialkey->IsReadOnly())  info.SetOtherInfo(INFO_INITIALKEY,   edit_initialkey->GetText());
	info.SetOtherInfo(INFO_BPM,	      GetNumberValue(edit_tempo->GetText(), info.GetOtherInfo(INFO_BPM)));

	track.SetInfo(info);

	/* Prevent re-selecting entry and emit onModifyTrack signal.
	 */
	ignoreSelect = True;

	onModifyTrack.Emit(track);

	ignoreSelect = False;
}
