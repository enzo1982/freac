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

#ifndef H_BOCA_COVERARTCONFIG
#define H_BOCA_COVERARTCONFIG

#include <smooth.h>
#include <boca.h>

using namespace smooth;
using namespace smooth::GUI;

namespace BoCA
{
	/* The album art settings, shown as part of the configuration layers
	 * of the metadata components.
	 *
	 * The settings are saved in the configuration category of the
	 * component, so each component has its own.
	 */
	class ConfigureCoverArt : public Layer
	{
		private:
			String			 configID;

			GroupBox		*group_albumart;
			CheckBox		*check_lookup;
			Text			*text_url;
			EditBox			*edit_url;
			List			*list_url;
			Text			*text_size;
			ComboBox		*combo_size;
			Text			*text_types;
			ListBox			*list_types;

			Bool			 enableLookup;

			Array<Int>		 sizes;
		slots:
			Void			 ToggleLookup();
		public:
			static const String	 EnableLookupID;
			static const Bool	 EnableLookupDefault;

			static const String	 URLID;
			static const String	 URLDefault;

			static const String	 SizeID;
			static const Int	 SizeDefault;

			/* The types of album art to download, as Cover Art
			 * Archive type names separated by commas.
			 */
			static const String	 TypesID;
			static const String	 TypesDefault;

						 ConfigureCoverArt(const String &);
						~ConfigureCoverArt();

			/* Called for every change of position or size. Fits
			 * the widgets to the new size.
			 */
			Int			 SetMetrics(const Point &, const Size &);

			Int			 SaveSettings();
	};
};

#endif
