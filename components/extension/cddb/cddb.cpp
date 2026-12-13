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

#include "cddb.h"

const String &BoCA::CDDB::GetComponentSpecs()
{
	static String	 componentSpecs = "		\
							\
	  <?xml version=\"1.0\" encoding=\"UTF-8\"?>	\
	  <component>					\
	    <name>CDDB</name>				\
	    <version>1.0</version>			\
	    <id>cddb-ext</id>				\
	    <type>extension</type>			\
	    <require>cddb-metadata</require>		\
	  </component>					\
							\
	";

	return componentSpecs;
}

BoCA::CDDB::CDDB()
{
	/* Register menubar overlay handler.
	 */
	BoCA::Menu	*menu = BoCA::Menu::Get();

	menu->doMenubarOverlay.Connect(&CDDB::DoMenubarOverlay, this);
}

BoCA::CDDB::~CDDB()
{
	/* Unregister menubar overlay handler.
	 */
	BoCA::Menu	*menu = BoCA::Menu::Get();

	menu->doMenubarOverlay.Disconnect(&CDDB::DoMenubarOverlay, this);
}

Void BoCA::CDDB::CallCDDBDialog(const String &id)
{
	/* Create metadata component.
	 */
	AS::Registry		&boca	  = AS::Registry::Get(); 
	AS::MetadataComponent	*metadata = (AS::MetadataComponent *) boca.CreateComponentByID("cddb-metadata");

	if (metadata == NIL) return;

	Config	*metadataConfig = Config::Copy(GetConfiguration());

	/* Call dialog in metadata component.
	 */
	metadataConfig->SetIntValue("freedb", id, True);

	RecordData		 record;
	Array<MetadataMatch>	 matches;

	metadata->SetConfiguration(metadataConfig);
	metadata->Query(record, matches);

	boca.DeleteComponent(metadata);

	Config::Free(metadataConfig);
}

Void BoCA::CDDB::ManageCDDBCache()
{
	CallCDDBDialog("ManageCache");
}

Void BoCA::CDDB::ManageCDDBSubmits()
{
	CallCDDBDialog("ManageSubmits");
}

Void BoCA::CDDB::DoMenubarOverlay(GUI::Menu *menubar)
{
	AS::Registry		&boca = AS::Registry::Get(); 
	AS::DeviceInfoComponent	*info = boca.CreateDeviceInfoComponent();

	Config	*config = Config::Get();
	I18n	*i18n	= I18n::Get();

	i18n->SetContext("Metadata::CDDB");

	for (Int i = 0; i < menubar->Length(); i++)
	{
		MenuEntry	*menubarEntry = menubar->GetNthEntry(i);

		if (menubarEntry->GetText() != i18n->TranslateString("Database", "Menu")) continue;

		PopupMenu	*menu_database	   = menubarEntry->GetPopupMenu();
		Int		 numEntries	   = menu_database->Length();
		Bool		 hasAutoQueryEntry = (menu_database->GetNthEntry(numEntries - 1)->GetText() == i18n->TranslateString("Automatic online database queries", "Menu::Database"));

		menu_database->AddEntry();
		menu_database->AddEntry(i18n->TranslateString("Enable CDDB cache"), (Bool *) &config->GetPersistentIntValue("freedb", "EnableCDDBCache", True));
		menu_database->AddEntry(i18n->AddEllipsis(i18n->TranslateString("Manage CDDB cache entries")))->onAction.Connect(&CDDB::ManageCDDBCache, this);

		if (info != NIL && info->GetNumberOfDevices() >= 1)
		{
			menu_database->AddEntry();
			menu_database->AddEntry(i18n->AddEllipsis(i18n->TranslateString("Show queued CDDB entries")))->onAction.Connect(&CDDB::ManageCDDBSubmits, this);
		}

		if (hasAutoQueryEntry)
		{
			for (Int i = 0; i < 2; i++) menu_database->MoveEntry(numEntries - 2, menu_database->Length() - 1);
		}

		break;
	}

	if (info != NIL) boca.DeleteComponent(info);
}
