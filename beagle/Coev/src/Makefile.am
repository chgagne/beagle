lib_LTLIBRARIES         = libThreading.la libbeagle-Coev.la
INCLUDES                = -I$(top_srcdir)/beagle/include \
                          -I$(top_srcdir)/beagle/Coev/include \
                          -I$(top_srcdir)/beagle/GP/include
libThreading_la_LDFLAGS = -release @VERSION@
libThreading_la_SOURCES = \
Condition.cpp \
Exception.cpp \
Mutex.cpp \
Semaphore.cpp \
Thread.cpp

libbeagle_Coev_la_LDFLAGS = -release @VERSION@
libbeagle_Coev_la_SOURCES = EvaluationOp.cpp GPEvaluationOp.cpp TermBroadcastOp.cpp
