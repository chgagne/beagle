# |---------------------------------------------------------------------------|
# |
# | Laboratoire de vision et systemes numeriques
# | Departement de genie electrique et genie informatique
# | Universite Laval, Quebec, Canada
# |
# | Make variables to compile Open Beagle.
# | 
# | Created by: Christian Gagne
# |
# |---------------------------------------------------------------------------|
#
# Compilations profile: debug, optimize, static, shared.
#

#
# Default values of the compilation profile.
#
ifeq (,$(debug))
  debug = 0
endif
ifeq (,$(optimize))
  optimize = 1
endif
ifeq (,$(static))
  static = 1
endif
ifeq (,$(shared))
  shared = 0
endif

#
# Open Beagle path.
#
ifeq (,$(BEAGLE_PATH))
  BEAGLE_PATH = /home/cgagne/sandbox/openbeagle/openbeagle/beagle
endif

#
# Open Beagle version number.
#
ifeq (,$(BEAGLE_VERSION))
  BEAGLE_VERSION = 0.16.2
endif

#
# Make compilation flags.
#
MAKE        = gmake
PERL        = perl
AR          = ar
CC          = gcc
CXX         = g++
GPP         = g++
CFLAGS      = -pipe -Wall -Wno-conversion -D_GNU_SOURCE \
              -DBeagle_UseRTTI=1 -DBeagle_UseSGISTL=1 -DBeagle_UseGCCEXT=1 \
              -DBeagle_Path=\"$(BEAGLE_PATH)\" -DBeagle_Version=\"$(BEAGLE_VERSION)\"
DCFLAGS     = -g3 -O0 -DBeagle_NoDebug=0
OCFLAGS     = -g0 -O3 -mcpu=i686 -march=i686 -DNDEBUG -DBeagle_NoDebug=1
ARFLAGS     = ruv
PIC         = -fPIC
SOFLAGS     = -shared
STATICFLAGS = -static
LDFLAGS     = -lbeagle-GP-$(BEAGLE_VERSION) -lbeagle-GA-$(BEAGLE_VERSION) \
              -lbeagle-$(BEAGLE_VERSION)
CPPFLAGS    = -I$(BEAGLE_PATH)/include -I$(BEAGLE_PATH)/GA/include \
              -I$(BEAGLE_PATH)/GP/include
LIBSFLAGS   = -L$(BEAGLE_PATH)/lib -L$(BEAGLE_PATH)/GA/lib \
              -L$(BEAGLE_PATH)/GP/lib


