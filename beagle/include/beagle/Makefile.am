## Stuff for precompiled headers (to come with gcc 3.4).
# INCLUDES = -I$(top_srcdir)/beagle/include
# pch: $(HEADERS)
# 	$(CXX) $(DEFS) $(DEFAULT_INCLUDES) $(INCLUDES) $(AM_CPPFLAGS) $(CPPFLAGS) $(AM_CXXFLAGS) -x c++-header $(CXXFLAGS) Beagle.hpp -o Beagle.hpp.gch;
# install-data-hook:
# 	if test -f Beagle.hpp.gch; then $(INSTALL_DATA) Beagle.hpp.gch $(DESTDIR)$(includedir)/Beagle.hpp.gch; fi;
# clean-generic:
# 	if test -f Beagle.hpp.gch; then rm -f Beagle.hpp.gch; fi;

beagledir = $(includedir)/beagle
EXTRA_DIST = config.hpp.msvcpp
nodist_beagle_HEADERS = config.hpp
beagle_HEADERS = \
AbstractAllocT.hpp \
AbstractContainerAllocT.hpp \
Allocator.hpp \
AllocatorT.hpp \
AssertException.hpp \
BadCastException.hpp \
Beagle.hpp \
Bool.hpp \
BreederNode.hpp \
BreederOp.hpp \
castObjectT.hpp \
Char.hpp \
ConfigurationDumper.hpp \
ContainerAllocator.hpp \
ContainerAllocatorT.hpp \
Container.hpp \
ContainerT.hpp \
Context.hpp \
CrossoverOp.hpp \
DecimateOp.hpp \
Deme.hpp \
DemeAlloc.hpp \
DemeAllocT.hpp \
Double.hpp \
EvaluationOp.hpp \
Evolver.hpp \
Exception.hpp \
Fitness.hpp \
FitnessSimple.hpp \
FitnessSimpleMin.hpp \
FitnessMultiObj.hpp \
FitnessMultiObjMin.hpp \
Float.hpp \
GenerationalOp.hpp \
Genotype.hpp \
HallOfFame.hpp \
HierarchicalFairCompetitionOp.hpp \
IfThenElseOp.hpp \
IndividualAlloc.hpp \
IndividualAllocT.hpp \
Individual.hpp \
InitializationOp.hpp \
IntegerVector.hpp \
InternalException.hpp \
Int.hpp \
IOException.hpp \
IsEqualMapPairPredicate.hpp \
IsEqualPointerPredicate.hpp \
IsLessMapPairPredicate.hpp \
IsLessPointerPredicate.hpp \
IsMorePointerPredicate.hpp \
Logger.hpp \
LoggerXML.hpp \
Long.hpp \
macros.hpp \
Map.hpp \
Matrix.hpp \
MigrationOp.hpp \
MigrationRandomRingOp.hpp \
MilestoneReadOp.hpp \
MilestoneWriteOp.hpp \
MuCommaLambdaOp.hpp \
MuPlusLambdaOp.hpp \
MutationOp.hpp \
NPGA2Op.hpp \
NSGA2Op.hpp \
ObjectException.hpp \
Object.hpp \
Operator.hpp \
OperatorMap.hpp \
OversizeOp.hpp \
ParetoFrontHOF.hpp \
ParetoFrontCalculateOp.hpp \
Pointer.hpp \
PointerT.hpp \
Randomizer.hpp \
RandomizerMersenne.hpp \
RandomShuffleDemeOp.hpp \
Register.hpp \
RegisterReadOp.hpp \
ReplacementStrategyOp.hpp \
RunTimeException.hpp \
SelectionOp.hpp \
SelectParsimonyTournOp.hpp \
SelectRandomOp.hpp \
SelectRouletteOp.hpp \
SelectTournamentOp.hpp \
Short.hpp \
Stats.hpp \
StatsCalcFitnessMultiObjOp.hpp \
StatsCalcFitnessSimpleOp.hpp \
StatsCalculateOp.hpp \
SteadyStateOp.hpp \
String.hpp \
System.hpp \
TargetedException.hpp \
TerminationOp.hpp \
TermMaxEvalsOp.hpp \
TermMaxFitnessOp.hpp \
TermMaxGenOp.hpp \
TermMinFitnessOp.hpp \
Tokenizer.hpp \
UChar.hpp \
UInt.hpp \
ULong.hpp \
UShort.hpp \
ValidationException.hpp \
Vector.hpp \
Vivarium.hpp \
VivariumAlloc.hpp \
VivariumAllocT.hpp \
WrapperT.hpp \
XMLNode.hpp \
XMLParser.hpp \
XMLStreamer.hpp
