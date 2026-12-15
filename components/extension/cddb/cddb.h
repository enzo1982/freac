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

#include <boca.h>

BoCA_BEGIN_COMPONENT(CDDB)

namespace BoCA
{
	class CDDB : public CS::ExtensionComponent
	{
		private:
			Void			 CallCDDBDialog(const String &);
		public:
			static const String	&GetComponentSpecs();

						 CDDB();
						~CDDB();
		slots:
			Void			 ManageCDDBCache();
			Void			 ManageCDDBSubmits();

			Void			 DoMenubarOverlay(GUI::Menu *);

	};
};

BoCA_DEFINE_EXTENSION_COMPONENT(CDDB)

BoCA_END_COMPONENT(CDDB)
