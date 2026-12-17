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

#include <dialogs/config/config_metadata.h>
#include <dialogs/config/configcomponent.h>

#include <metadata/metadatalookup.h>

#include <config.h>

using namespace BoCA::AS;

freac::ConfigureMetadata::ConfigureMetadata()
{
	BoCA::Config	*config	= BoCA::Config::Get();
	BoCA::I18n	*i18n	= BoCA::I18n::Get();

	i18n->SetContext("Configuration::Metadata");

	autoQuery	= config->GetIntValue(Config::CategoryMetadataID, Config::MetadataAutoQueryID, Config::MetadataAutoQueryDefault);
	autoSelect	= config->GetIntValue(Config::CategoryMetadataID, Config::MetadataAutoSelectID, Config::MetadataAutoSelectDefault);
	overwriteCDText	= config->GetIntValue(Config::CategoryMetadataID, Config::MetadataOverwriteCDTextID, Config::MetadataOverwriteCDTextDefault);
	displayNotFound	= config->GetIntValue(Config::CategoryMetadataID, Config::MetadataDisplayNotFoundID, Config::MetadataDisplayNotFoundDefault);

	/* Providers, queried from top to bottom.
	 */
	group_providers	= new GroupBox(i18n->TranslateString("Metadata providers"), Point(7, 11), Size(552, 104));

	list_providers	= new ListBox(Point(10, 12), Size(444, 82));
	list_providers->SetFlags(LF_ALLOWREORDER | LF_MULTICHECKBOX);
	list_providers->onSelectEntry.Connect(&ConfigureMetadata::OnSelectProvider, this);
	list_providers->onChangeEntryOrder.Connect(&ConfigureMetadata::OnSelectProvider, this);

	button_up	= new Button(i18n->TranslateString("Up"), Point(90, 12), Size());
	button_up->SetOrientation(OR_UPPERRIGHT);
	button_up->Deactivate();
	button_up->onAction.Connect(&ConfigureMetadata::ProviderMoveUp, this);

	button_down	= new Button(i18n->TranslateString("Down"), Point(90, 42), Size());
	button_down->SetOrientation(OR_UPPERRIGHT);
	button_down->Deactivate();
	button_down->onAction.Connect(&ConfigureMetadata::ProviderMoveDown, this);

	button_config	= new Button(i18n->TranslateString("Configure provider"), Point(90, 72), Size());
	button_config->SetOrientation(OR_UPPERRIGHT);
	button_config->Deactivate();
	button_config->onAction.Connect(&ConfigureMetadata::ConfigureProvider, this);

	Int	 maxTextSize = Math::Max(button_config->GetUnscaledTextWidth(), Math::Max(button_up->GetUnscaledTextWidth(), button_down->GetUnscaledTextWidth()));

	button_up->SetWidth(Math::Max(button_up->GetWidth(), maxTextSize + 14));
	button_up->SetX(button_up->GetWidth() + 10);

	button_down->SetWidth(Math::Max(button_down->GetWidth(), maxTextSize + 14));
	button_down->SetX(button_down->GetWidth() + 10);

	button_config->SetWidth(Math::Max(button_config->GetWidth(), maxTextSize + 14));
	button_config->SetX(button_config->GetWidth() + 10);

	list_providers->SetWidth(524 - button_config->GetWidth());

	group_providers->Add(list_providers);
	group_providers->Add(button_up);
	group_providers->Add(button_down);
	group_providers->Add(button_config);

	/* Options.
	 */
	group_options	= new GroupBox(i18n->TranslateString("Options"), Point(7, 127), Size(552, 117));

	check_autoquery	    = new CheckBox(i18n->TranslateString("Query online databases automatically"), Point(10, 14), Size(group_options->GetWidth() - 20, 0), &autoQuery);
	check_autoselect    = new CheckBox(i18n->TranslateString("Always select first entry"), Point(10, 39), Size(group_options->GetWidth() - 20, 0), &autoSelect);
	check_cdtext	    = new CheckBox(i18n->TranslateString("Prefer online data over CD-Text"), Point(10, 64), Size(group_options->GetWidth() - 20, 0), &overwriteCDText);
	check_notfound	    = new CheckBox(i18n->TranslateString("Show a note when no record is found"), Point(10, 89), Size(group_options->GetWidth() - 20, 0), &displayNotFound);

	group_options->Add(check_autoquery);
	group_options->Add(check_autoselect);
	group_options->Add(check_cdtext);
	group_options->Add(check_notfound);

	FillProviderList();

	Add(group_providers);
	Add(group_options);

	SetSize(Size(566, 251));
}

freac::ConfigureMetadata::~ConfigureMetadata()
{
	DeleteObject(group_providers);
	DeleteObject(list_providers);
	DeleteObject(button_up);
	DeleteObject(button_down);
	DeleteObject(button_config);

	DeleteObject(group_options);
	DeleteObject(check_autoquery);
	DeleteObject(check_autoselect);
	DeleteObject(check_cdtext);
	DeleteObject(check_notfound);
}

/* Enabled providers first, in their order, then the others. The
 * provider IDs are kept by the handles of the list entries, which
 * stay the same when the entries are moved.
 */
Void freac::ConfigureMetadata::FillProviderList()
{
	Registry		&boca	 = Registry::Get();

	const Array<String>	&enabled = MetadataLookup::GetProviders();
	Array<Bool>		 listed;

	for (Int i = 0; i < boca.GetNumberOfComponents(); i++) listed.Add(False);

	foreach (const String &id, enabled)
	{
		for (Int i = 0; i < boca.GetNumberOfComponents(); i++)
		{
			if (boca.GetComponentType(i) != BoCA::COMPONENT_TYPE_METADATA || boca.GetComponentID(i) != id || listed.GetNth(i)) continue;

			providerIDs.Add(id, list_providers->AddEntry(Registry::TranslateComponentName(boca.GetComponentName(i), boca.GetComponentType(i)), True)->GetHandle());
			listed.SetNth(i, True);
		}
	}

	for (Int i = 0; i < boca.GetNumberOfComponents(); i++)
	{
		if (boca.GetComponentType(i) != BoCA::COMPONENT_TYPE_METADATA || listed.GetNth(i)) continue;

		providerIDs.Add(boca.GetComponentID(i), list_providers->AddEntry(Registry::TranslateComponentName(boca.GetComponentName(i), boca.GetComponentType(i)), False)->GetHandle());
	}
}

String freac::ConfigureMetadata::GetSelectedProvider() const
{
	ListEntry	*entry = list_providers->GetSelectedEntry();

	if (entry != NIL) return providerIDs.Get(entry->GetHandle());

	return NIL;
}

Void freac::ConfigureMetadata::OnSelectProvider()
{
	if (list_providers->GetSelectedEntryNumber() <= 0)				   button_up->Deactivate();
	else										   button_up->Activate();

	if (list_providers->GetSelectedEntryNumber() == list_providers->Length() - 1 ||
	    list_providers->GetSelectedEntryNumber() < 0)				   button_down->Deactivate();
	else										   button_down->Activate();

	if (list_providers->GetSelectedEntryNumber() >= 0)				   button_config->Activate();
}

Void freac::ConfigureMetadata::ConfigureProvider()
{
	Registry	&boca	   = Registry::Get();
	Component	*component = boca.CreateComponentByID(GetSelectedProvider());

	if (component != NIL)
	{
		ConfigComponentDialog(component).ShowDialog();

		boca.DeleteComponent(component);
	}
}

Void freac::ConfigureMetadata::ProviderMoveUp()
{
	list_providers->MoveEntry(list_providers->GetSelectedEntryNumber(), list_providers->GetSelectedEntryNumber() - 1);
	list_providers->Paint(SP_UPDATE);

	OnSelectProvider();
}

Void freac::ConfigureMetadata::ProviderMoveDown()
{
	list_providers->MoveEntry(list_providers->GetSelectedEntryNumber(), list_providers->GetSelectedEntryNumber() + 1);
	list_providers->Paint(SP_UPDATE);

	OnSelectProvider();
}

Int freac::ConfigureMetadata::SaveSettings()
{
	BoCA::Config	*config = BoCA::Config::Get();

	/* Save the checked providers in list order.
	 */
	Array<String>	 providers;

	for (Int i = 0; i < list_providers->Length(); i++)
	{
		ListEntry	*entry = list_providers->GetNthEntry(i);

		if (entry->IsMarked()) providers.Add(providerIDs.Get(entry->GetHandle()));
	}

	/* Keep enabled providers that are not installed now, for example
	 * after a failed update, at their old place in the order. The list
	 * does not show them, so the user cannot have turned them off.
	 */
	Registry		&boca	 = Registry::Get();
	const Array<String>	&old	 = config->GetStringValue(Config::CategoryMetadataID, Config::MetadataProvidersID, Config::MetadataProvidersDefault).Explode(",");

	for (Int i = 0; i < old.Length(); i++)
	{
		String	 id = old.GetNth(i).Trim();

		if (id == NIL || boca.ComponentExists(id)) continue;

		providers.InsertAtPos(Math::Min(i, providers.Length()), id);
	}

	config->SetStringValue(Config::CategoryMetadataID, Config::MetadataProvidersID, String::Implode(providers, ","));

	config->SetIntValue(Config::CategoryMetadataID, Config::MetadataAutoQueryID, autoQuery);
	config->SetIntValue(Config::CategoryMetadataID, Config::MetadataAutoSelectID, autoSelect);
	config->SetIntValue(Config::CategoryMetadataID, Config::MetadataOverwriteCDTextID, overwriteCDText);
	config->SetIntValue(Config::CategoryMetadataID, Config::MetadataDisplayNotFoundID, displayNotFound);

	return Success();
}
