########## fre:ac component makefile ##########

# Change these variables to fit your project:
TARGET	  = musicbrainz
TYPE	  = metadata

FREAC_PATH = ../../..

# Enter object files here:
OBJECTS	  = musicbrainz/discid.o musicbrainz/network.o musicbrainz/parser.o
OBJECTS	 += config.o musicbrainz.o

# Enter additional defines here:
DEFINE	  =

# Enter additional library dependencies here:
LIBS	  =

# Enter addition commands for targets all and clean here:
ifneq ("$(SRCDIR)","$(CURDIR)")
	ALLCMD1   = mkdir -p musicbrainz
	ALLCMD2   =
	CLEANCMD1 = rmdir musicbrainz || true
	CLEANCMD2 =
	INSTCMD1  =
	INSTCMD2  = 
	UINSTCMD1 =
	UINSTCMD2 =
endif

## Do not change anything below this line. ##

include $(dir $(firstword $(MAKEFILE_LIST)))/$(FREAC_PATH)/Makefile-commands
