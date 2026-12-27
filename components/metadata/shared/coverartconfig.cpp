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

#include "coverartconfig.h"
#include "coverartarchive.h"

const String	 BoCA::ConfigureCoverArt::EnableLookupID	= "EnableCoverArtLookup";
const Bool	 BoCA::ConfigureCoverArt::EnableLookupDefault	= True;

const String	 BoCA::ConfigureCoverArt::URLID			= "CoverArtArchiveURL";
const String	 BoCA::ConfigureCoverArt::URLDefault		= "https://coverartarchive.org";

const String	 BoCA::ConfigureCoverArt::SizeID		= "AlbumArtSize";
const Int	 BoCA::ConfigureCoverArt::SizeDefault		= 500;

const String	 BoCA::ConfigureCoverArt::TypesID		= "AlbumArtTypes";
const String	 BoCA::ConfigureCoverArt::TypesDefault		= "Front,Back";

/* Sizes of album art that the user can choose, in the order of the list.
 */
static const Int	 albumArtSizes[]  = { 250, 500, 1200, BoCA::METADATA_PICTURE_SIZE_ORIGINAL };
static const Int	 numAlbumArtSizes = 4;

BoCA::ConfigureCoverArt::ConfigureCoverArt(const String &iConfigID)
{
	/* The context is given with each string, so that the one of the
	 * calling layer stays set.
	 */
	static const char	*context = "Metadata::Album art::Configuration";

	const Config	*config = Config::Get();
	I18n		*i18n	= I18n::Get();

	configID	= iConfigID;
	enableLookup	= config->GetIntValue(configID, EnableLookupID, EnableLookupDefault);

	group_albumart	= new GroupBox(i18n->TranslateString("Album art", context), Point(0, 0), Size(400, 186));

	check_lookup	= new CheckBox(i18n->TranslateString("Enable Cover Art Archive lookup", context), Point(10, 14), Size(380, 0), &enableLookup);
	check_lookup->onAction.Connect(&ConfigureCoverArt::ToggleLookup, this);

	text_url	= new Text(i18n->AddColon(i18n->TranslateString("Cover Art Archive URL", context)), Point(9, 42));
	edit_url	= new EditBox(config->GetStringValue(configID, URLID, URLDefault), Point(9, 39), Size(100, 0), 0);

	list_url	= new List();
	list_url->AddEntry(URLDefault);

	edit_url->SetDropDownList(list_url);

	text_size	= new Text(i18n->AddColon(i18n->TranslateString("Album art size", context)), Point(9, 69));
	combo_size	= new ComboBox(Point(9, 66), Size(100, 0));

	/* A size that was set by hand gets its own entry, so that it is
	 * shown and not lost when saving.
	 */
	Int	 currentSize = config->GetIntValue(configID, SizeID, SizeDefault);
	Bool	 sizeListed  = False;

	for (Int i = 0; i < numAlbumArtSizes; i++)
	{
		if (albumArtSizes[i] == currentSize) sizeListed = True;

		sizes.Add(albumArtSizes[i]);
	}

	if (!sizeListed) sizes.Add(currentSize);

	for (Int i = 0; i < sizes.Length(); i++)
	{
		if (sizes.GetNth(i) == METADATA_PICTURE_SIZE_ORIGINAL) combo_size->AddEntry(i18n->TranslateString("Original size", context));
		else						       combo_size->AddEntry(i18n->TranslateString("%1 pixels", context).Replace("%1", I18n::LocalizeNumber(sizes.GetNth(i))));

		if (sizes.GetNth(i) == currentSize) combo_size->SelectNthEntry(i);
	}

	text_types	= new Text(i18n->AddColon(i18n->TranslateString("Album art types", context)), Point(9, 96));

	list_types	= new ListBox(Point(9, 93), Size(100, 83));
	list_types->SetFlags(LF_MULTICHECKBOX);

	CoverArtArchive	 archive(NIL, NIL);

	archive.SelectTypes(config->GetStringValue(configID, TypesID, TypesDefault));

	foreach (const String &type, CoverArtArchive::GetTypes()) list_types->AddEntry(i18n->TranslateString(type, String(context).Append("::Types")), archive.IsTypeSelected(type));

	group_albumart->Add(check_lookup);
	group_albumart->Add(text_url);
	group_albumart->Add(edit_url);
	group_albumart->Add(text_size);
	group_albumart->Add(combo_size);
	group_albumart->Add(text_types);
	group_albumart->Add(list_types);

	Add(group_albumart);

	ToggleLookup();

	SetSize(group_albumart->GetSize());
}

BoCA::ConfigureCoverArt::~ConfigureCoverArt()
{
	DeleteObject(group_albumart);
	DeleteObject(check_lookup);
	DeleteObject(text_url);
	DeleteObject(edit_url);
	DeleteObject(list_url);
	DeleteObject(text_size);
	DeleteObject(combo_size);
	DeleteObject(text_types);
	DeleteObject(list_types);
}

Int BoCA::ConfigureCoverArt::SetMetrics(const Point &nPos, const Size &nSize)
{
	Int	 maxTextSize = Math::Max(text_url->GetUnscaledTextWidth(), Math::Max(text_size->GetUnscaledTextWidth(), text_types->GetUnscaledTextWidth()));

	group_albumart->SetSize(nSize);

	check_lookup->SetWidth(nSize.cx - 20);

	edit_url->SetMetrics(Point(maxTextSize + 17, edit_url->GetY()), Size(nSize.cx - maxTextSize - 27, edit_url->GetHeight()));
	combo_size->SetMetrics(Point(maxTextSize + 17, combo_size->GetY()), Size(nSize.cx - maxTextSize - 27, combo_size->GetHeight()));
	list_types->SetMetrics(Point(maxTextSize + 17, list_types->GetY()), Size(nSize.cx - maxTextSize - 27, nSize.cy - list_types->GetY() - 10));

	return Layer::SetMetrics(nPos, nSize);
}

Void BoCA::ConfigureCoverArt::ToggleLookup()
{
	if (enableLookup)
	{
		text_url->Activate();
		edit_url->Activate();
		text_size->Activate();
		combo_size->Activate();
		text_types->Activate();
		list_types->Activate();
	}
	else
	{
		text_url->Deactivate();
		edit_url->Deactivate();
		text_size->Deactivate();
		combo_size->Deactivate();
		text_types->Deactivate();
		list_types->Deactivate();
	}
}

Int BoCA::ConfigureCoverArt::SaveSettings()
{
	Config	*config = Config::Get();

	config->SetIntValue(configID, EnableLookupID, enableLookup);
	config->SetStringValue(configID, URLID, edit_url->GetText().Trim());

	config->SetIntValue(configID, SizeID, sizes.GetNth(combo_size->GetSelectedEntryNumber()));

	/* The list has the types in the order of the archive.
	 */
	const Array<String>	&types = CoverArtArchive::GetTypes();
	Array<String>		 selected;

	for (Int i = 0; i < types.Length(); i++) if (list_types->GetNthEntry(i)->IsMarked()) selected.Add(types.GetNth(i));

	config->SetStringValue(configID, TypesID, String::Implode(selected, ","));

	return Success();
}
