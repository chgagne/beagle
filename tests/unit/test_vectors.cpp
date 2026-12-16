// Bit string, integer and real-valued vectors (Open BEAGLE 4.0, Phase 10):
// an empty genotype reads back as empty, the shuffle sequence mutation reports
// the mutations it makes, the quasi-random operators size their sequencer to
// the vector size (or refuse a longer vector), and the FloatVector model value
// is a double.

#include "doctest.h"

#include "Beagle/BitStr.hpp"
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/IntVec.hpp"
#include "Beagle/SAES.hpp"

#include <sstream>
#include <string>
#include <vector>

namespace
{

// The register entry of key inTag, as a T.
template <class T>
T& entry(Beagle::Register& ioRegister, const std::string& inTag)
{
	Beagle::Object::Handle lEntry = ioRegister[inTag];
	REQUIRE(lEntry.getPointer() != nullptr);
	return *Beagle::castHandleT<T>(lEntry);
}

// Silence the logger and seed the randomizer with 1.
void quietSeeded(Beagle::System& ioSystem)
{
	Beagle::Register& lRegister = ioSystem.getRegister();
	entry<Beagle::String>(lRegister, "lg.file.name").setWrappedValue("");
	entry<Beagle::UInt>(lRegister, "lg.console.level").setWrappedValue(0);
	// ec.rand.seed is a ULong, or a ULongArray in an OpenMP build.
	Beagle::Object::Handle lSeed = lRegister["ec.rand.seed"];
	if(Beagle::ULong* lULong = dynamic_cast<Beagle::ULong*>(lSeed.getPointer()))
		lULong->setWrappedValue(1);
	else
		entry<Beagle::ULongArray>(lRegister, "ec.rand.seed") = Beagle::ULongArray(1, 1);
}

} // namespace

TEST_CASE("IntVec::MutationShuffleSequenceOp reports the mutations it makes, with the same draws as before")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::IntVec::Package(10));
	lSystem->registerComponentParams();
	quietSeeded(*lSystem);
	lSystem->initComponents();
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	Beagle::IntVec::MutationShuffleSequenceOp lOp;
	Beagle::Individual                        lIndividual;
	Beagle::IntVec::IntegerVector::Handle     lVector = new Beagle::IntVec::IntegerVector(10);
	for(int i = 0; i < 10; ++i) (*lVector)[i] = i;
	lIndividual.push_back(lVector);

	unsigned int lChanged = 0;
	for(unsigned int lRound = 0; lRound < 20; ++lRound) {
		CAPTURE(lRound);
		const std::vector<int> lBefore = *lVector;
		const bool             lMutated = lOp.mutate(lIndividual, lContext);
		const bool             lDiffers = (lBefore != static_cast<const std::vector<int>&>(*lVector));
		CHECK(lMutated == lDiffers);
		if(lDiffers) ++lChanged;
	}
	CHECK(lChanged > 0);
	// The permutation reached with seed 1, recorded before the fix: the draws
	// and swaps are unchanged.
	CHECK(static_cast<const std::vector<int>&>(*lVector) == std::vector<int>({8, 7, 5, 4, 2, 3, 6, 0, 9, 1}));
}
TEST_CASE("IntVec::InitializationQROp sizes the quasi-random sequencer to the vector size")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::IntVec::Package(5));
	Beagle::IntVec::InitializationQROp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	quietSeeded(*lSystem);
	entry<Beagle::IntArray>(lSystem->getRegister(), "intvec.init.minvalue") = Beagle::IntArray(1, 0);
	entry<Beagle::IntArray>(lSystem->getRegister(), "intvec.init.maxvalue") = Beagle::IntArray(1, 100);
	lSystem->initComponents();
	lOp.init(*lSystem);
	Beagle::QuasiRandom::Handle lQR =
		Beagle::castHandleT<Beagle::QuasiRandom>(lSystem->getComponent("QuasiRandom"));
	CHECK(lQR->getDimensionality() == 5);

	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Individual lIndividual;
	lOp.initIndividual(lIndividual, lContext);
	const Beagle::IntVec::IntegerVector& lVector =
		Beagle::castObjectT<const Beagle::IntVec::IntegerVector&>(*lIndividual[0]);
	REQUIRE(lVector.size() == 5);
	for(int lValue : lVector) {
		CHECK(lValue >= 0);
		CHECK(lValue <= 100);
	}
}
