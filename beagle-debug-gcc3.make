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
  debug = 1
endif
ifeq (,$(optimize))
  optimize = 0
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
BEAGLE_PATH = /gel/usr/cgagne/beagle/beagle-0.16.1/beagle

#
# Open Beagle version number.
#
BEAGLE_VERSION = 0.16.1-debug

#
# Make compilation flags.
#
MAKE        = gmake
PERL        = perl
AR          = ar
CC          = gcc3
CXX         = g++3
GPP         = g++3
CFLAGS      = -pipe -Wall -Woverloaded-virtual -Wno-conversion -DBeagle_UseRTTI=1 -DBeagle_UseSGISTL=0
DCFLAGS     = -g3 -O0 -DBeagle_NoDebug=0
OCFLAGS     = -g0 -O3 -mcpu=i686 -march=i686 -DNDEBUG -DBeagle_NoDebug=1
ARFLAGS     = ruv
PIC         = -fPIC
SOFLAGS     = -shared
STATICFLAGS = -static
LDFLAGS     = -lbeagle-GA-$(BEAGLE_VERSION) -lbeagle-$(BEAGLE_VERSION)
CPPFLAGS    = -I$(BEAGLE_PATH)/include -I$(BEAGLE_PATH)/GA/include
LIBSFLAGS   = -L$(BEAGLE_PATH)/lib -I$(BEAGLE_PATH)/GA/lib


