lib_LTLIBRARIES = libbeagle-GA.la
INCLUDES = \
-I$(top_srcdir)/PACC \
-I$(top_srcdir)/beagle/include \
-I$(top_srcdir)/beagle/GA/include
libbeagle_GA_la_LIBADD  = \
$(top_srcdir)/beagle/src/libbeagle.la \
$(top_srcdir)/PACC/Math/libpacc-math.la \
$(top_srcdir)/PACC/XML/libpacc-xml.la \
$(top_srcdir)/PACC/Util/libpacc-util.la
libbeagle_GA_la_LDFLAGS = -no-undefined -release @VERSION@
libbeagle_GA_la_SOURCES = \
BitString.cpp \
CrossoverBlendESVecOp.cpp \
CrossoverBlendFltVecOp.cpp \
CrossoverIndicesIntVecOp.cpp \
CrossoverSBXFltVecOp.cpp \
ESVector.cpp \
EvolverBitString.cpp \
EvolverES.cpp \
EvolverFloatVector.cpp \
EvolverIntegerVector.cpp \
FloatVector.cpp \
InitBitStrOp.cpp \
InitESVecOp.cpp \
InitFltVecOp.cpp \
InitIndicesIntVecOp.cpp \
InitIntVecOp.cpp \
IntegerVector.cpp \
MutationCMAFltVecOp.cpp \
MutationESVecOp.cpp \
MutationFlipBitStrOp.cpp \
MutationGaussianFltVecOp.cpp \
MutationShuffleIntVecOp.cpp \
MutationUniformIntVecOp.cpp \
MuWCommaLambdaCMAFltVecOp.cpp

