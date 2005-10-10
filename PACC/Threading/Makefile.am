paccthreadingdir = $(includedir)/Threading
paccthreading_HEADERS = \
Condition.hpp \
Exception.hpp \
Mutex.hpp \
Semaphore.hpp \
Task.hpp \
Thread.hpp \
ThreadPool.hpp
lib_LTLIBRARIES = libpacc-threading.la
INCLUDES = -I$(top_srcdir)/PACC
libpacc_threading_la_LIBADD  = $(top_srcdir)/PACC/Util/libpacc-util.la
libpacc_threading_la_LDFLAGS = -no-undefined -release @PACC_VERSION@
libpacc_threading_la_SOURCES = \
Condition.cpp \
Exception.cpp \
Mutex.cpp \
Semaphore.cpp \
Thread.cpp \
ThreadPool.cpp

