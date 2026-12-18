/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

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

#include <iostream>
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

// Write inGenotype, then read it back into outGenotype.
void roundTrip(const Beagle::Genotype& inGenotype, Beagle::Genotype& outGenotype, Beagle::Context& ioContext)
{
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		inGenotype.write(lStreamer, false);
	}
	std::istringstream    lISS(lOSS.str());
	Beagle::XML::Document lDocument(lISS);
	outGenotype.readWithContext(lDocument.getFirstDataTag(), ioContext);
}

} // namespace

TEST_CASE("An empty bit string, integer, float or SA-ES vector reads back as empty")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);

	Beagle::BitStr::BitString lBits(3, true);
	roundTrip(Beagle::BitStr::BitString(), lBits, lContext);
	CHECK(lBits.empty());

	Beagle::IntVec::IntegerVector lInts(3, 7);
	roundTrip(Beagle::IntVec::IntegerVector(), lInts, lContext);
	CHECK(lInts.empty());

	Beagle::FltVec::FloatVector lFloats(3, 0.5);
	roundTrip(Beagle::FltVec::FloatVector(), lFloats, lContext);
	CHECK(lFloats.empty());

	Beagle::SAES::PairVector lPairs(3);
	roundTrip(Beagle::SAES::PairVector(), lPairs, lContext);
	CHECK(lPairs.empty());

	// A non-empty vector still reads back.
	Beagle::FltVec::FloatVector lRead;
	roundTrip(Beagle::FltVec::FloatVector(2, 0.25), lRead, lContext);
	CHECK(lRead == std::vector<double>({0.25, 0.25}));
}

TEST_CASE("FloatVector keeps a double model value")
{
	Beagle::FltVec::FloatVector lVector(2, 0.1);
	CHECK(lVector[0] == 0.1);
	CHECK(lVector[1] == 0.1);
}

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

TEST_CASE("FltVec::MutationGaussianQROp refuses a vector longer than the quasi-random dimensionality")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::FltVec::Package(2));
	Beagle::FltVec::InitGaussianOp       lInitOp;
	Beagle::FltVec::MutationGaussianQROp lOp;
	lSystem->registerComponentParams();
	lInitOp.registerParams(*lSystem);
	lOp.registerParams(*lSystem);
	quietSeeded(*lSystem);
	entry<Beagle::Float>(lSystem->getRegister(), "fltvec.mutgauss.floatpb").setWrappedValue(1.0f);
	lSystem->initComponents();
	lOp.init(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	Beagle::Individual lIndividual;
	lIndividual.push_back(new Beagle::FltVec::FloatVector(2, 0.0));
	CHECK_NOTHROW(lOp.mutate(lIndividual, lContext));

	lIndividual[0] = new Beagle::FltVec::FloatVector(6, 0.0);
	try {
		lOp.mutate(lIndividual, lContext);
		FAIL("mutate did not throw");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(inException.getMessage().find("dimensionality") != std::string::npos);
	}
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("Container, HallOfFame and vector swap bounds assertions reject indices of an empty container (Debug)")
{
	// size()-1 wrapped to the largest value on an empty container, so the
	// assertions accepted every index (ledger R2-1).
	Beagle::Container lContainer;
	CHECK_THROWS_AS(lContainer[0], Beagle::AssertException);
	const Beagle::Container& lConstContainer = lContainer;
	CHECK_THROWS_AS(lConstContainer[0], Beagle::AssertException);

	Beagle::HallOfFame lHallOfFame;
	CHECK_THROWS_AS(lHallOfFame[0], Beagle::AssertException);
	const Beagle::HallOfFame& lConstHallOfFame = lHallOfFame;
	CHECK_THROWS_AS(lConstHallOfFame[0], Beagle::AssertException);

	Beagle::BitStr::BitString lBitString;
	CHECK_THROWS_AS(lBitString.swap(0, 0), Beagle::AssertException);
	Beagle::IntVec::IntegerVector lIntegerVector;
	CHECK_THROWS_AS(lIntegerVector.swap(0, 0), Beagle::AssertException);
	Beagle::FltVec::FloatVector lFloatVector;
	CHECK_THROWS_AS(lFloatVector.swap(0, 0), Beagle::AssertException);
	Beagle::SAES::PairVector lPairVector;
	CHECK_THROWS_AS(lPairVector.swap(0, 0), Beagle::AssertException);
}
#endif // BEAGLE_NDEBUG

TEST_CASE("IntegerVector::readWithContext names the integer vector when the content is not text")
{
	// The message said "float vector" (ledger R2-3).
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);

	std::istringstream            lISS("<Genotype><X/></Genotype>");
	Beagle::XML::Document         lDocument(lISS);
	Beagle::IntVec::IntegerVector lInts;
	try {
		lInts.readWithContext(lDocument.getFirstDataTag(), lContext);
		FAIL("no exception");
	} catch(Beagle::IOException& inException) {
		CHECK(inException.getMessage().find("integer vector") != std::string::npos);
	}
}

TEST_CASE("BitString, FloatVector and IntegerVector read genotypes written with the 3.x type names")
{
	// Ruling D5: the 3.x and 4.0.0-alpha2 releases wrote the types GA-BitString,
	// GA-FloatVector and GA-IntegerVector (branch legacy, GA/*::writeContent).
	// The factory maps them to the 4.0 allocators; read must accept them too.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(1));
	lSystem->addPackage(new Beagle::FltVec::Package(1));
	lSystem->addPackage(new Beagle::IntVec::Package(1));
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	const Beagle::Factory& lFactory = lSystem->getFactory();

	auto lRead = [&](const std::string& inType, const std::string& inXML) {
		Beagle::Genotype::Alloc::Handle lAlloc =
			Beagle::castHandleT<Beagle::Genotype::Alloc>(lFactory.getAllocator(inType));
		REQUIRE((lAlloc != NULL));
		Beagle::Genotype::Handle lGenotype = Beagle::castHandleT<Beagle::Genotype>(lAlloc->allocate());
		std::istringstream       lISS(inXML);
		Beagle::XML::Document    lDocument(lISS);
		lGenotype->readWithContext(lDocument.getFirstDataTag(), lContext);
		return lGenotype;
	};

	Beagle::Genotype::Handle lBits = lRead("GA-BitString", "<Genotype type=\"GA-BitString\" size=\"4\">0110</Genotype>");
	CHECK(lBits->getType() == "BitStr-BitString");
	CHECK(Beagle::castObjectT<const Beagle::BitStr::BitString&>(*lBits) == std::vector<bool>({false, true, true, false}));

	Beagle::Genotype::Handle lFloats = lRead("GA-FloatVector", "<Genotype type=\"GA-FloatVector\" size=\"3\">0.5;-1.25;3</Genotype>");
	CHECK(lFloats->getType() == "FltVec-FloatVector");
	CHECK(Beagle::castObjectT<const Beagle::FltVec::FloatVector&>(*lFloats) == std::vector<double>({0.5, -1.25, 3.0}));

	Beagle::Genotype::Handle lInts = lRead("GA-IntegerVector", "<Genotype type=\"GA-IntegerVector\" size=\"3\">4;0;-7</Genotype>");
	CHECK(lInts->getType() == "IntVec-IntegerVector");
	CHECK(Beagle::castObjectT<const Beagle::IntVec::IntegerVector&>(*lInts) == std::vector<int>({4, 0, -7}));

	// Writing keeps the 4.0 names.
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lBits->write(lStreamer, false);
	}
	CHECK(lOSS.str().find("type=\"BitStr-BitString\"") != std::string::npos);

	// Another type is still refused.
	CHECK_THROWS_AS(lRead("BitStr-BitString", "<Genotype type=\"GA-FloatVector\">0</Genotype>"), Beagle::IOException);
}

namespace
{

// Read inXML into ioGenotype.
void readXML(Beagle::Genotype& ioGenotype, const std::string& inXML, Beagle::Context& ioContext)
{
	std::istringstream    lISS(inXML);
	Beagle::XML::Document lDocument(lISS);
	ioGenotype.readWithContext(lDocument.getFirstDataTag(), ioContext);
}

} // namespace

TEST_CASE("IntegerVector and FloatVector read refuses malformed content")
{
	// [IntVec] [BitStr-FltVec] The reading was lenient: '1;2;' gave an extra
	// INT_MAX (DBL_MAX), '1;x;3' gave 1, 0 and stopped.
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);

	Beagle::IntVec::IntegerVector lInts;
	CHECK_THROWS_AS(readXML(lInts, "<Genotype>1;2;</Genotype>", lContext), Beagle::IOException);
	CHECK_THROWS_AS(readXML(lInts, "<Genotype>1;x;3</Genotype>", lContext), Beagle::IOException);
	CHECK_THROWS_AS(readXML(lInts, "<Genotype>1;2.5</Genotype>", lContext), Beagle::IOException);
	readXML(lInts, "<Genotype>4;0;-7</Genotype>", lContext);
	CHECK(lInts == std::vector<int>({4, 0, -7}));
	readXML(lInts, "<Genotype>4 0 -7 </Genotype>", lContext);
	CHECK(lInts == std::vector<int>({4, 0, -7}));
	readXML(lInts, "<Genotype> 4, 0, -7</Genotype>", lContext);
	CHECK(lInts == std::vector<int>({4, 0, -7}));

	Beagle::FltVec::FloatVector lFloats;
	CHECK_THROWS_AS(readXML(lFloats, "<Genotype>0.5;1;</Genotype>", lContext), Beagle::IOException);
	CHECK_THROWS_AS(readXML(lFloats, "<Genotype>0.5;x;3</Genotype>", lContext), Beagle::IOException);
	readXML(lFloats, "<Genotype>0.5;-1.25;3e-2</Genotype>", lContext);
	CHECK(lFloats == std::vector<double>({0.5, -1.25, 3e-2}));
	readXML(lFloats, "<Genotype>0.5 -1.25 3 </Genotype>", lContext);
	CHECK(lFloats == std::vector<double>({0.5, -1.25, 3.0}));
}

TEST_CASE("FltVec initialization checks the vector size and the quasi-random dimensionality in every build")
{
	// [BitStr-FltVec] fltvec.init.vectorsize = 0 threw in Debug builds only;
	// InitUniformQROp and InitGaussianQROp checked the dimensionality of the
	// QuasiRandom component with a Debug assert, and Release read past it.
	SUBCASE("vector size 0")
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addPackage(new Beagle::FltVec::Package(0));
		Beagle::FltVec::InitUniformOp  lUniform;
		Beagle::FltVec::InitGaussianOp lGaussian;
		lSystem->registerComponentParams();
		lUniform.registerParams(*lSystem);
		lGaussian.registerParams(*lSystem);
		quietSeeded(*lSystem);
		lSystem->initComponents();
		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual lIndividual;
		CHECK_THROWS_AS(lUniform.initIndividual(lIndividual, lContext), Beagle::ValidationException);
		CHECK_THROWS_AS(lGaussian.initIndividual(lIndividual, lContext), Beagle::ValidationException);
	}
	SUBCASE("quasi-random dimensionality smaller than the vector size")
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addPackage(new Beagle::FltVec::Package(2));
		Beagle::FltVec::InitUniformQROp  lUniform;
		Beagle::FltVec::InitGaussianQROp lGaussian;
		lSystem->registerComponentParams();
		lUniform.registerParams(*lSystem);
		lGaussian.registerParams(*lSystem);
		quietSeeded(*lSystem);
		lSystem->initComponents();
		lUniform.init(*lSystem);
		lGaussian.init(*lSystem);
		entry<Beagle::UInt>(lSystem->getRegister(), "fltvec.init.vectorsize").setWrappedValue(6);
		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual lIndividual;
		CHECK_THROWS_AS(lUniform.initIndividual(lIndividual, lContext), Beagle::RunTimeException);
		CHECK_THROWS_AS(lGaussian.initIndividual(lIndividual, lContext), Beagle::RunTimeException);
	}
}

TEST_CASE("FltVec operators refuse empty bound arrays and a negative deviation")
{
	// [BitStr-FltVec] An empty bound array was read with back() (undefined
	// behaviour); a negative Gaussian deviation was a Debug assert only.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::FltVec::Package(2));
	Beagle::FltVec::InitUniformOp      lInit;
	Beagle::FltVec::MutationGaussianOp lMutation;
	Beagle::FltVec::CrossoverBlendOp   lBlend;
	Beagle::FltVec::CrossoverSBXOp     lSBX;
	lSystem->registerComponentParams();
	lInit.registerParams(*lSystem);
	lMutation.registerParams(*lSystem);
	lBlend.registerParams(*lSystem);
	lSBX.registerParams(*lSystem);
	quietSeeded(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	entry<Beagle::Float>(lRegister, "fltvec.mutgauss.floatpb").setWrappedValue(1.0f);
	lSystem->initComponents();
	lInit.init(*lSystem);
	lMutation.init(*lSystem);
	lBlend.init(*lSystem);
	lSBX.init(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Context lContext2;
	lContext2.setSystemHandle(lSystem);
	auto lPair = [](Beagle::Individual& outIndiv1, Beagle::Individual& outIndiv2) {
		outIndiv1.clear();
		outIndiv2.clear();
		outIndiv1.push_back(new Beagle::FltVec::FloatVector(2, 0.25));
		outIndiv2.push_back(new Beagle::FltVec::FloatVector(2, 0.75));
	};
	Beagle::Individual lIndiv1, lIndiv2;

	entry<Beagle::DoubleArray>(lRegister, "fltvec.mutgauss.sigma") = Beagle::DoubleArray(1, -0.5);
	lPair(lIndiv1, lIndiv2);
	CHECK_THROWS_AS(lMutation.mutate(lIndiv1, lContext), Beagle::ValidationException);
	entry<Beagle::DoubleArray>(lRegister, "fltvec.mutgauss.sigma") = Beagle::DoubleArray();
	CHECK_THROWS_AS(lMutation.mutate(lIndiv1, lContext), Beagle::ValidationException);
	entry<Beagle::DoubleArray>(lRegister, "fltvec.mutgauss.sigma") = Beagle::DoubleArray(1, 0.1);

	entry<Beagle::DoubleArray>(lRegister, "fltvec.initunif.maxvalue") = Beagle::DoubleArray();
	CHECK_THROWS_AS(lInit.initIndividual(lIndiv1, lContext), Beagle::ValidationException);

	entry<Beagle::DoubleArray>(lRegister, "fltvec.float.maxvalue") = Beagle::DoubleArray();
	lPair(lIndiv1, lIndiv2);
	CHECK_THROWS_AS(lMutation.mutate(lIndiv1, lContext), Beagle::ValidationException);
	CHECK_THROWS_AS(lBlend.mate(lIndiv1, lContext, lIndiv2, lContext2), Beagle::ValidationException);
	CHECK_THROWS_AS(lSBX.mate(lIndiv1, lContext, lIndiv2, lContext2), Beagle::ValidationException);
}

namespace
{

// Moves the randomizer to just before its next uniform draw r that a float
// rounds down (float(r) < r), and returns r.
double nextDrawRoundedDown(Beagle::Randomizer& ioRandomizer)
{
	for(;;) {
		const std::string lState = ioRandomizer.getState();
		const double      lDraw = ioRandomizer.rollUniform();
		if(double(float(lDraw)) < lDraw) {
			ioRandomizer.setState(lState);
			return lDraw;
		}
	}
}

// Mutates a vector of one 0.0 with value probability float(r), r the next
// draw, chosen so that float(r) < r; returns the mutated value.
template <class MutationOp>
double mutateAtRoundedDownDraw()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::FltVec::Package(1));
	Beagle::FltVec::InitGaussianOp lInitOp;
	MutationOp                     lOp;
	lSystem->registerComponentParams();
	lInitOp.registerParams(*lSystem);
	lOp.registerParams(*lSystem);
	quietSeeded(*lSystem);
	lSystem->initComponents();
	lOp.init(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	const double lDraw = nextDrawRoundedDown(lSystem->getRandomizer());
	entry<Beagle::Float>(lSystem->getRegister(), "fltvec.mutgauss.floatpb").setWrappedValue(float(lDraw));
	Beagle::Individual lIndividual;
	lIndividual.push_back(new Beagle::FltVec::FloatVector(1, 0.0));
	lOp.mutate(lIndividual, lContext);
	return Beagle::castObjectT<const Beagle::FltVec::FloatVector&>(*lIndividual[0])[0];
}

} // namespace

TEST_CASE("FltVec Gaussian mutations compare the uniform draw in double with the value probability")
{
	// [Ruling B8] The draw was held in a float: a draw r just above the
	// probability p could round down to p and mutate the value, though r > p.
	// With p = float(r) < r, the value is not mutated.
	CHECK(mutateAtRoundedDownDraw<Beagle::FltVec::MutationGaussianOp>() == 0.0);
	CHECK(mutateAtRoundedDownDraw<Beagle::FltVec::MutationGaussianQROp>() == 0.0);
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("FltVec Gaussian mutations log the outcome of each genotype (Debug)")
{
	// [FltVec round 2] The flag was not reset per genotype: once a genotype was
	// mutated, every later one was logged as mutated. The first genotype is
	// mutated, the second is not: for the QR mutation, two draws r1 <= 0.5 < r2
	// with a probability of 0.5 per value (it draws nothing else); for the
	// other one, a probability of 1 and an empty second vector. Verbose logs
	// are compiled in Debug only.
	auto lLog = [](Beagle::FltVec::MutationGaussianOp& ioOp, float inProba, unsigned int inSecondSize) {
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addPackage(new Beagle::FltVec::Package(1));
		Beagle::FltVec::InitGaussianOp lInitOp;
		lSystem->registerComponentParams();
		lInitOp.registerParams(*lSystem);
		ioOp.registerParams(*lSystem);
		quietSeeded(*lSystem);
		entry<Beagle::UInt>(lSystem->getRegister(), "lg.console.level").setWrappedValue(Beagle::Logger::eVerbose);
		entry<Beagle::Float>(lSystem->getRegister(), "fltvec.mutgauss.floatpb").setWrappedValue(inProba);
		std::ostringstream lCapture;
		std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
		bool               lMutated = false;
		try {
			lSystem->initComponents();
			ioOp.init(*lSystem);
			Beagle::Context lContext;
			lContext.setSystemHandle(lSystem);
			// Move to two draws r1 <= 0.5 < r2.
			Beagle::Randomizer& lRandomizer = lSystem->getRandomizer();
			for(;;) {
				const std::string lState = lRandomizer.getState();
				const double      lFirst = lRandomizer.rollUniform();
				const double      lSecond = lRandomizer.rollUniform();
				lRandomizer.setState(lState);
				if((lFirst <= 0.5) && (lSecond > 0.5)) break;
				lRandomizer.rollUniform();
			}
			Beagle::Individual lIndividual;
			lIndividual.push_back(new Beagle::FltVec::FloatVector(1, 0.0));
			lIndividual.push_back(new Beagle::FltVec::FloatVector(inSecondSize, 0.0));
			lMutated = ioOp.mutate(lIndividual, lContext);
			lSystem->getLogger().terminate();
		} catch(...) {
			std::cout.rdbuf(lOldBuf);
			throw;
		}
		std::cout.rdbuf(lOldBuf);
		REQUIRE(lMutated);
		return lCapture.str();
	};
	Beagle::FltVec::MutationGaussianOp   lOp;
	Beagle::FltVec::MutationGaussianQROp lQROp;
	for(const std::string& lOut : {lLog(lOp, 1.0f, 0), lLog(lQROp, 0.5f, 1)}) {
		INFO(lOut);
		const std::string::size_type lSecond = lOut.find("2nd");
		REQUIRE(lSecond != std::string::npos);
		CHECK(lOut.find("has not been mutated", lSecond) != std::string::npos);
	}
}
#endif // BEAGLE_NDEBUG
