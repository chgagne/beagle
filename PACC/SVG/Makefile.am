paccsvgdir = $(includedir)/SVG
paccsvg_HEADERS = \
Canvas.hpp \
Frame.hpp \
Group.hpp \
Path.hpp \
Primitives.hpp \
Styles.hpp \
Transforms.hpp \
Types.hpp
lib_LTLIBRARIES = libpacc-svg.la
INCLUDES = -I$(top_srcdir)/PACC
libpacc_svg_la_LIBADD  = \
$(top_srcdir)/PACC/Socket/libpacc-socket.la \
$(top_srcdir)/PACC/Threading/libpacc-threading.la \
$(top_srcdir)/PACC/XML/libpacc-xml.la \
$(top_srcdir)/PACC/Util/libpacc-util.la
libpacc_svg_la_LDFLAGS = -no-undefined -release @PACC_VERSION@
libpacc_svg_la_SOURCES = \
Canvas.cpp \
Styles.cpp \
Types.cpp

