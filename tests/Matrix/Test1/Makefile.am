noinst_PROGRAMS      = matrix_test1
INCLUDES             = -I. -I$(top_srcdir)/PACC -I$(top_srcdir)/beagle/include
matrix_test1_LDADD   = $(top_srcdir)/PACC/Math/libpacc-math.la \
                       $(top_srcdir)/PACC/Threading/libpacc-threading.la \
                       $(top_srcdir)/PACC/Util/libpacc-util.la \
                       $(top_srcdir)/PACC/XML/libpacc-xml.la \
                       $(top_srcdir)/beagle/src/libbeagle.la
matrix_test1_SOURCES = matrix_test1.cpp
