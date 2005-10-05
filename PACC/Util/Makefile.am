paccutildir = $(includedir)/Util
paccutil_HEADERS = \
Assert.hpp \
Date.hpp \
MTRand.hpp \
Randomizer.hpp \
RandomPermutation.hpp \
SignalHandler.hpp \
StringFunc.hpp \
Timer.hpp \
Tokenizer.hpp
lib_LTLIBRARIES = libpacc-util.la
INCLUDES = -I$(top_srcdir)/PACC
libpacc_util_la_LDFLAGS = -no-undefined -release @PACC_VERSION@
libpacc_util_la_SOURCES = \
Date.cpp \
Randomizer.cpp \
SignalHandler.cpp \
Timer.cpp \
Tokenizer.cpp

