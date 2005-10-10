paccsocketdir = $(includedir)/Socket
paccsocket_HEADERS = \
Address.hpp \
Cafe.hpp \
ConnectedUDP.hpp \
Exception.hpp \
Port.hpp \
TCP.hpp \
TCPServer.hpp \
UDP.hpp \
UDPServer.hpp
lib_LTLIBRARIES = libpacc-socket.la
INCLUDES = -I$(top_srcdir)/PACC
libpacc_socket_la_LIBADD  = \
$(top_srcdir)/PACC/Threading/libpacc-threading.la \
$(top_srcdir)/PACC/Util/libpacc-util.la
libpacc_socket_la_LDFLAGS = -no-undefined -release @PACC_VERSION@
libpacc_socket_la_SOURCES = \
Address.cpp \
Cafe.cpp \
ConnectedUDP.cpp \
Exception.cpp \
Port.cpp \
TCP.cpp \
TCPServer.cpp \
UDP.cpp \
UDPServer.cpp

