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

#ifndef H_BOCA_MUSICBRAINZ_NETWORK
#define H_BOCA_MUSICBRAINZ_NETWORK

#include <boca.h>
#include <smooth/net/protocols/http.h>

namespace BoCA
{
	/* HTTP requests to a MusicBrainz server.
	 *
	 * A request stops when the cancel callback, if one is given,
	 * returns True.
	 */
	class MusicBrainzNetwork
	{
		private:
			static Threads::Mutex	 mutex;
			static UnsignedInt64	 lastRequestTime;

			static Bool		 IsCanceled(Callback0<Bool> *);
		public:
			static String		 NormalizeServerURL(const String &);

			static String		 GetHost(const String &);
			static String		 GetUserAgent(const String &, const String &);

			static Bool		 IsRateLimited(const String &);

			static Bool		 Pause(Int, Callback0<Bool> *);

			static UnsignedInt64	 TicksToMilliseconds(UnsignedInt64, UnsignedInt, UnsignedInt);
			static Bool		 WaitForTurn(const String &, Callback0<Bool> * = NIL);

			static Int		 Get(const String &, Buffer<UnsignedByte> &, Callback0<Bool> * = NIL);
	};
};

#endif
