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

// IntVec variation operators checked against their reference algorithm or
// their documented contract (Phase 10 rulings 3f, 3g, 3h, 4i).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <iostream>
#include <random>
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

// Goldberg and Lingle's PMX, written from the definition: child 1 takes
// parent 2's section [a, b]; each other position keeps parent 1's value,
// following the mapping parent 2 -> parent 1 over the section while the value
// is in parent 2's section.
std::vector<int> referencePMX(const std::vector<int>& inP1, const std::vector<int>& inP2, unsigned int a, unsigned int b)
{
	std::vector<int> lChild(inP1);
	for(unsigned int j = a; j <= b; ++j) lChild[j] = inP2[j];
	for(unsigned int k = 0; k < inP1.size(); ++k) {
		if((k >= a) && (k <= b)) continue;
		int lValue = inP1[k];
		for(;;) {
			auto lIt = std::find(inP2.begin() + a, inP2.begin() + b + 1, lValue);
			if(lIt == inP2.begin() + b + 1) break;
			lValue = inP1[lIt - inP2.begin()];
		}
		lChild[k] = lValue;
	}
	return lChild;
}

struct IntVecSystem
{
	Beagle::System::Handle mSystem;
	Beagle::Context        mContext;

	explicit IntVecSystem(unsigned int inSize) :
		mSystem(new Beagle::System)
	{
		mSystem->addPackage(new Beagle::IntVec::Package(inSize));
		mSystem->registerComponentParams();
	}

	void init()
	{
		quietSeeded(*mSystem);
		mSystem->initComponents();
		mContext.setSystemHandle(mSystem);
	}

	Beagle::Register& getRegister()
	{
		return mSystem->getRegister();
	}
};

Beagle::Individual makeIndividual(const std::vector<int>& inValues)
{
	Beagle::Individual                    lIndividual;
	Beagle::IntVec::IntegerVector::Handle lVector = new Beagle::IntVec::IntegerVector(inValues.size());
	std::copy(inValues.begin(), inValues.end(), lVector->begin());
	lIndividual.push_back(lVector);
	return lIndividual;
}

const std::vector<int>& values(const Beagle::Individual& inIndividual)
{
	return Beagle::castObjectT<const Beagle::IntVec::IntegerVector&>(*inIndividual[0]);
}

// Whether some cut points a <= b give both children by the reference PMX.
bool matchesSomePMX(const std::vector<int>& inP1, const std::vector<int>& inP2, const std::vector<int>& inC1, const std::vector<int>& inC2)
{
	for(unsigned int a = 0; a < inP1.size(); ++a) {
		for(unsigned int b = a; b < inP1.size(); ++b) {
			if((referencePMX(inP1, inP2, a, b) == inC1) && (referencePMX(inP2, inP1, a, b) == inC2)) return true;
		}
	}
	return false;
}

std::string str(const std::vector<int>& inValues)
{
	std::string lResult = "[";
	for(unsigned int i = 0; i < inValues.size(); ++i) lResult += (i ? ", " : "") + std::to_string(inValues[i]);
	return lResult + "]";
}

bool isPermutation(std::vector<int> inValues)
{
	std::sort(inValues.begin(), inValues.end());
	for(unsigned int i = 0; i < inValues.size(); ++i)
		if(inValues[i] != (int)i) return false;
	return true;
}

// Mate copies of inP1 and inP2 once; check the children against the reference.
void checkPMX(Beagle::IntVec::CrossoverPMXOp& ioOp, Beagle::Context& ioContext, const std::vector<int>& inP1, const std::vector<int>& inP2)
{
	Beagle::Individual lIndiv1 = makeIndividual(inP1);
	Beagle::Individual lIndiv2 = makeIndividual(inP2);
	Beagle::Context    lContext2;
	lContext2.setSystemHandle(ioContext.getSystemHandle());
	CHECK(ioOp.mate(lIndiv1, ioContext, lIndiv2, lContext2));
	CAPTURE(str(inP1));
	CAPTURE(str(inP2));
	CAPTURE(str(values(lIndiv1)));
	CAPTURE(str(values(lIndiv2)));
	CHECK(isPermutation(values(lIndiv1)));
	CHECK(isPermutation(values(lIndiv2)));
	CHECK(matchesSomePMX(inP1, inP2, values(lIndiv1), values(lIndiv2)));
}

} // namespace

TEST_CASE("IntVec::CrossoverPMXOp is Goldberg and Lingle's PMX")
{
	IntVecSystem lSystem(8);
	lSystem.init();
	Beagle::IntVec::CrossoverPMXOp lOp;

	SUBCASE("the counterexamples of the review")
	{
		// The former operator returned both parents unchanged when the section
		// covered both positions; PMX always exchanges them.
		for(unsigned int lRound = 0; lRound < 20; ++lRound) {
			CAPTURE(lRound);
			checkPMX(lOp, lSystem.mContext, {1, 0}, {0, 1});
		}
		// With the section [0, 2] the former operator gave [2, 0, 1, 3, 4]
		// instead of [1, 2, 0, 3, 4].
		CHECK(referencePMX({0, 1, 2, 3, 4}, {1, 2, 0, 4, 3}, 0, 2) == std::vector<int>({1, 2, 0, 3, 4}));
		CHECK(referencePMX({1, 2, 0, 4, 3}, {0, 1, 2, 3, 4}, 0, 2) == std::vector<int>({0, 1, 2, 4, 3}));
		for(unsigned int lRound = 0; lRound < 50; ++lRound) {
			CAPTURE(lRound);
			checkPMX(lOp, lSystem.mContext, {0, 1, 2, 3, 4}, {1, 2, 0, 4, 3});
		}
	}

	SUBCASE("random permutations")
	{
		std::mt19937     lEngine(12345);
		std::vector<int> lP1(8), lP2(8);
		for(unsigned int i = 0; i < 8; ++i) lP1[i] = lP2[i] = i;
		for(unsigned int lRound = 0; lRound < 500; ++lRound) {
			CAPTURE(lRound);
			std::shuffle(lP1.begin(), lP1.end(), lEngine);
			std::shuffle(lP2.begin(), lP2.end(), lEngine);
			checkPMX(lOp, lSystem.mContext, lP1, lP2);
		}
	}
}

namespace
{

// Draw 40 individuals of size 5 with the quasi-random initialization, then
// mutate each one with the quasi-random uniform mutation (every position);
// count the values seen in [inMin, inMax] and outside.
void runQR(int inMin, int inMax, std::vector<unsigned int>& outCounts, unsigned int& outOutside)
{
	IntVecSystem                        lSystem(5);
	Beagle::IntVec::InitializationQROp  lInitOp;
	Beagle::IntVec::MutationUniformQROp lMutOp;
	lInitOp.registerParams(*lSystem.mSystem);
	lMutOp.registerParams(*lSystem.mSystem);
	Beagle::Register& lRegister = lSystem.getRegister();
	entry<Beagle::IntArray>(lRegister, "intvec.init.minvalue") = Beagle::IntArray(1, inMin);
	entry<Beagle::IntArray>(lRegister, "intvec.init.maxvalue") = Beagle::IntArray(1, inMax);
	entry<Beagle::IntArray>(lRegister, "intvec.int.minvalue") = Beagle::IntArray(1, inMin);
	entry<Beagle::IntArray>(lRegister, "intvec.int.maxvalue") = Beagle::IntArray(1, inMax);
	entry<Beagle::Double>(lRegister, "intvec.mutunif.intpb").setWrappedValue(1.0);
	lSystem.init();
	lInitOp.init(*lSystem.mSystem);
	lMutOp.init(*lSystem.mSystem);

	outCounts.assign(inMax - inMin + 1, 0);
	outOutside = 0;
	auto lCount = [&](const Beagle::Individual& inIndividual) {
		for(int lValue : values(inIndividual)) {
			if((lValue < inMin) || (lValue > inMax))
				++outOutside;
			else
				++outCounts[lValue - inMin];
		}
	};
	for(unsigned int lRound = 0; lRound < 40; ++lRound) {
		Beagle::Individual lIndividual;
		lInitOp.initIndividual(lIndividual, lSystem.mContext);
		lCount(lIndividual);
		lMutOp.mutate(lIndividual, lSystem.mContext);
		lCount(lIndividual);
	}
}

} // namespace

TEST_CASE("IntVec quasi-random initialization and mutation draw from [min, max] inclusive")
{
	std::vector<unsigned int> lCounts;
	unsigned int              lOutside;

	SUBCASE("both bounds are reached")
	{
		// 400 draws over {0, 1}: the former operators only gave 0.
		runQR(0, 1, lCounts, lOutside);
		CHECK(lOutside == 0);
		CHECK(lCounts[0] > 100);
		CHECK(lCounts[1] > 100);
		runQR(-3, 4, lCounts, lOutside);
		CHECK(lOutside == 0);
		for(unsigned int lValue = 0; lValue < lCounts.size(); ++lValue) {
			CAPTURE(lValue);
			CHECK(lCounts[lValue] > 10);
		}
	}

	SUBCASE("min == max is accepted and gives that value")
	{
		// The former operators asserted min < max (Debug builds).
		runQR(7, 7, lCounts, lOutside);
		CHECK(lOutside == 0);
		CHECK(lCounts[0] == 400);
	}
}

TEST_CASE("IntVec::MutationShuffleOp mutates vectors of size 2 and skips only size 1")
{
	IntVecSystem                      lSystem(2);
	Beagle::IntVec::MutationShuffleOp lOp;
	lOp.registerParams(*lSystem.mSystem);
	entry<Beagle::Double>(lSystem.getRegister(), "intvec.mutshuf.intpb").setWrappedValue(0.5);
	lSystem.init();
	lOp.init(*lSystem.mSystem);

	// With probability 0.5 per position, a round swaps the two values once
	// (probability 1/2), twice or not at all. The former operator skipped
	// vectors of size 2 and never changed them.
	Beagle::Individual lIndividual = makeIndividual({0, 1});
	unsigned int       lChanged = 0;
	for(unsigned int lRound = 0; lRound < 20; ++lRound) {
		const std::vector<int> lBefore = values(lIndividual);
		lOp.mutate(lIndividual, lSystem.mContext);
		CHECK(isPermutation(values(lIndividual)));
		if(values(lIndividual) != lBefore) ++lChanged;
	}
	CHECK(lChanged > 0);

	Beagle::Individual lSingle = makeIndividual({0});
	CHECK_FALSE(lOp.mutate(lSingle, lSystem.mContext));
	CHECK(values(lSingle) == std::vector<int>({0}));
}

TEST_CASE("IntVec::InitializationOp::setIntVectorSize sets the vector size, as the deprecated getIntVectorSize(unsigned) still does")
{
	IntVecSystem                     lSystem(5);
	Beagle::IntVec::InitializationOp lOp;
	lOp.registerParams(*lSystem.mSystem);
	lSystem.init();
	CHECK(lOp.getIntVectorSize() == 5);
	lOp.setIntVectorSize(7);
	CHECK(lOp.getIntVectorSize() == 7);
	Beagle::Individual lIndividual;
	lOp.initIndividual(lIndividual, lSystem.mContext);
	CHECK(values(lIndividual).size() == 7);
	lOp.getIntVectorSize(3);
	CHECK(lOp.getIntVectorSize() == 3);
}

namespace
{

// Mate two individuals of one integer vector each.
bool mateVectors(Beagle::EC::CrossoverOp& ioOp, Beagle::Context& ioContext, Beagle::Individual& ioIndiv1, Beagle::Individual& ioIndiv2)
{
	Beagle::Context lContext2;
	lContext2.setSystemHandle(ioContext.getSystemHandle());
	return ioOp.mate(ioIndiv1, ioContext, ioIndiv2, lContext2);
}

} // namespace

TEST_CASE("IntVec permutation crossovers leave empty vectors alone")
{
	// [IntVec] The cycle crossover read element 0 of an empty vector; OX and
	// NWOX drew cut points in [0, size - 1], which wrapped for size 0.
	IntVecSystem                       lSystem(4);
	Beagle::IntVec::CrossoverCycleOp   lCycle;
	Beagle::IntVec::CrossoverOrderedOp lOrdered;
	Beagle::IntVec::CrossoverNWOXOp    lNWOX;
	Beagle::IntVec::CrossoverUPMXOp    lUPMX;
	lUPMX.registerParams(*lSystem.mSystem);
	lSystem.init();
	lUPMX.init(*lSystem.mSystem);
	Beagle::EC::CrossoverOp* lOps[] = {&lCycle, &lOrdered, &lNWOX, &lUPMX};
	for(Beagle::EC::CrossoverOp* lOp : lOps) {
		CAPTURE(lOp->getName());
		Beagle::Individual lIndiv1 = makeIndividual({});
		Beagle::Individual lIndiv2 = makeIndividual({});
		CHECK_NOTHROW(mateVectors(*lOp, lSystem.mContext, lIndiv1, lIndiv2));
		CHECK(values(lIndiv1).empty());
		CHECK(values(lIndiv2).empty());
	}
}

TEST_CASE("IntVec permutation crossovers refuse vectors that are not permutations, in every build")
{
	// [IntVec] The cycle crossover dereferenced end() when a value of parent 2
	// is missing from parent 1; OX, NWOX and UPMX use the values as indices
	// (out of bounds for a value outside [0, n)); UPMX checked equal sizes only
	// in Debug builds; the non-Abel crossover uses a value of one parent as an
	// index into the other.
	IntVecSystem                       lSystem(4);
	Beagle::IntVec::CrossoverCycleOp   lCycle;
	Beagle::IntVec::CrossoverOrderedOp lOrdered;
	Beagle::IntVec::CrossoverNWOXOp    lNWOX;
	Beagle::IntVec::CrossoverUPMXOp    lUPMX;
	Beagle::IntVec::CrossoverNonAbelOp lNonAbel;
	lUPMX.registerParams(*lSystem.mSystem);
	lSystem.init();
	lUPMX.init(*lSystem.mSystem);

	auto lRefuses = [&](Beagle::EC::CrossoverOp& ioOp, const std::vector<int>& inP1, const std::vector<int>& inP2) {
		CAPTURE(ioOp.getName());
		CAPTURE(str(inP1));
		CAPTURE(str(inP2));
		Beagle::Individual lIndiv1 = makeIndividual(inP1);
		Beagle::Individual lIndiv2 = makeIndividual(inP2);
		CHECK_THROWS_AS(mateVectors(ioOp, lSystem.mContext, lIndiv1, lIndiv2), Beagle::RunTimeException);
	};
	lRefuses(lCycle, {0, 1, 2}, {3, 1, 2});
	lRefuses(lOrdered, {0, 1, 2}, {0, 1, 7});
	lRefuses(lNWOX, {0, 1, 2}, {0, 1, 7});
	lRefuses(lUPMX, {0, 1, 2}, {0, 1, 7});
	lRefuses(lUPMX, {0, 1, 2}, {0, 1});
	lRefuses(lNonAbel, {0, 1, 2}, {0, 1, 7});
	lRefuses(lNonAbel, {0, 1, -1}, {0, 1, 2});

	// Permutations are still mated.
	Beagle::EC::CrossoverOp* lOps[] = {&lCycle, &lOrdered, &lNWOX, &lUPMX, &lNonAbel};
	for(Beagle::EC::CrossoverOp* lOp : lOps) {
		CAPTURE(lOp->getName());
		Beagle::Individual lIndiv1 = makeIndividual({0, 1, 2, 3});
		Beagle::Individual lIndiv2 = makeIndividual({3, 1, 0, 2});
		CHECK(mateVectors(*lOp, lSystem.mContext, lIndiv1, lIndiv2));
		CHECK(isPermutation(values(lIndiv1)));
		CHECK(isPermutation(values(lIndiv2)));
	}
}

TEST_CASE("IntVec::CrossoverIndicesOp refuses an index that fits in neither vector, in every build")
{
	// [IntVec] The index checks were Debug-only asserts; Release wrote out of bounds.
	IntVecSystem lSystem(3);
	lSystem.init();
	Beagle::IntVec::CrossoverIndicesOp lOp;
	Beagle::Individual                 lIndiv1 = makeIndividual({0, 1, 5});
	Beagle::Individual                 lIndiv2 = makeIndividual({0, 1, 2});
	CHECK_THROWS_AS(mateVectors(lOp, lSystem.mContext, lIndiv1, lIndiv2), Beagle::RunTimeException);
}

TEST_CASE("IntVec sequence mutations skip an empty integer vector")
{
	// [IntVec] The cut points were drawn in [0, size - 1], which wrapped for size 0.
	IntVecSystem                              lSystem(4);
	Beagle::IntVec::MutationMoveSequenceOp    lMove;
	Beagle::IntVec::MutationReverseSequenceOp lReverse;
	Beagle::IntVec::MutationShuffleSequenceOp lShuffle;
	lSystem.init();
	Beagle::EC::MutationOp* lOps[] = {&lMove, &lReverse, &lShuffle};
	for(Beagle::EC::MutationOp* lOp : lOps) {
		CAPTURE(lOp->getName());
		Beagle::Individual lIndividual = makeIndividual({});
		CHECK_FALSE(lOp->mutate(lIndividual, lSystem.mContext));
		CHECK(values(lIndividual).empty());
	}
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("IntVec sequence mutations log the outcome of each genotype (Debug)")
{
	// [IntVec rev] The flag was not reset per genotype: once a genotype was
	// mutated, every later one was logged as mutated. The second genotype has
	// one value and is never mutated. Verbose logs are compiled in Debug only.
	Beagle::IntVec::MutationMoveSequenceOp    lMove;
	Beagle::IntVec::MutationReverseSequenceOp lReverse;
	Beagle::IntVec::MutationShuffleSequenceOp lShuffle;
	Beagle::EC::MutationOp*                   lOps[] = {&lMove, &lReverse, &lShuffle};
	for(Beagle::EC::MutationOp* lOp : lOps) {
		CAPTURE(lOp->getName());
		IntVecSystem lSystem(4);
		quietSeeded(*lSystem.mSystem);
		entry<Beagle::UInt>(lSystem.getRegister(), "lg.console.level").setWrappedValue(Beagle::Logger::eVerbose);
		std::ostringstream lCapture;
		std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
		bool               lMutated = false;
		try {
			lSystem.mSystem->initComponents();
			lSystem.mContext.setSystemHandle(lSystem.mSystem);
			std::vector<int> lLong(40);
			for(unsigned int i = 0; i < lLong.size(); ++i) lLong[i] = i;
			Beagle::Individual lIndividual = makeIndividual(lLong);
			lIndividual.push_back(new Beagle::IntVec::IntegerVector(1, 0));
			lMutated = lOp->mutate(lIndividual, lSystem.mContext);
			lSystem.mSystem->getLogger().terminate();
		} catch(...) {
			std::cout.rdbuf(lOldBuf);
			throw;
		}
		std::cout.rdbuf(lOldBuf);
		const std::string lOut = lCapture.str();
		INFO(lOut);
		REQUIRE(lMutated);
		const std::string::size_type lSecond = lOut.find("2nd");
		REQUIRE(lSecond != std::string::npos);
		CHECK(lOut.find("has not been mutated", lSecond) != std::string::npos);
	}
}
#endif // BEAGLE_NDEBUG

TEST_CASE("IntVec initialization and uniform mutation check the size and the bounds in every build")
{
	// [IntVec] intvec.init.vectorsize = 0 and max < min were checked in Debug
	// builds only; an empty bound array was read with back().
	SUBCASE("vector size 0")
	{
		IntVecSystem                     lSystem(0);
		Beagle::IntVec::InitializationOp lOp;
		Beagle::IntVec::InitIndicesOp    lIndices;
		lOp.registerParams(*lSystem.mSystem);
		lIndices.registerParams(*lSystem.mSystem);
		lSystem.init();
		Beagle::Individual lIndividual;
		CHECK_THROWS_AS(lOp.initIndividual(lIndividual, lSystem.mContext), Beagle::ValidationException);
		CHECK_THROWS_AS(lIndices.initIndividual(lIndividual, lSystem.mContext), Beagle::ValidationException);
	}
	SUBCASE("maximum below minimum")
	{
		IntVecSystem                      lSystem(2);
		Beagle::IntVec::InitializationOp  lOp;
		Beagle::IntVec::MutationUniformOp lMutation;
		lOp.registerParams(*lSystem.mSystem);
		lMutation.registerParams(*lSystem.mSystem);
		entry<Beagle::IntArray>(lSystem.getRegister(), "intvec.init.minvalue") = Beagle::IntArray(1, 5);
		entry<Beagle::IntArray>(lSystem.getRegister(), "intvec.init.maxvalue") = Beagle::IntArray(1, 3);
		entry<Beagle::IntArray>(lSystem.getRegister(), "intvec.int.minvalue") = Beagle::IntArray(1, 5);
		entry<Beagle::IntArray>(lSystem.getRegister(), "intvec.int.maxvalue") = Beagle::IntArray(1, 3);
		entry<Beagle::Double>(lSystem.getRegister(), "intvec.mutunif.intpb").setWrappedValue(1.0);
		lSystem.init();
		lMutation.init(*lSystem.mSystem);
		Beagle::Individual lIndividual;
		CHECK_THROWS_AS(lOp.initIndividual(lIndividual, lSystem.mContext), Beagle::ValidationException);
		Beagle::Individual lMutated = makeIndividual({4, 4});
		CHECK_THROWS_AS(lMutation.mutate(lMutated, lSystem.mContext), Beagle::ValidationException);
	}
	SUBCASE("empty bound arrays")
	{
		IntVecSystem                      lSystem(2);
		Beagle::IntVec::InitializationOp  lOp;
		Beagle::IntVec::MutationUniformOp lMutation;
		lOp.registerParams(*lSystem.mSystem);
		lMutation.registerParams(*lSystem.mSystem);
		entry<Beagle::IntArray>(lSystem.getRegister(), "intvec.init.maxvalue") = Beagle::IntArray();
		entry<Beagle::IntArray>(lSystem.getRegister(), "intvec.int.maxvalue") = Beagle::IntArray();
		entry<Beagle::Double>(lSystem.getRegister(), "intvec.mutunif.intpb").setWrappedValue(1.0);
		lSystem.init();
		lMutation.init(*lSystem.mSystem);
		Beagle::Individual lIndividual;
		CHECK_THROWS_AS(lOp.initIndividual(lIndividual, lSystem.mContext), Beagle::ValidationException);
		Beagle::Individual lMutated = makeIndividual({4, 4});
		CHECK_THROWS_AS(lMutation.mutate(lMutated, lSystem.mContext), Beagle::ValidationException);
	}
}

TEST_CASE("IntVec::CrossoverUPMXOp compares the uniform draw in double with the distribution probability")
{
	// [Ruling B8] The draw was held in a float: a draw r just above the
	// probability p could round down to p and match the position, though r > p.
	// With p = float(r) < r and a larger second draw, no position matches.
	IntVecSystem                    lSystem(2);
	Beagle::IntVec::CrossoverUPMXOp lUPMX;
	lUPMX.registerParams(*lSystem.mSystem);
	lSystem.init();
	lUPMX.init(*lSystem.mSystem);
	Beagle::Randomizer& lRandomizer = lSystem.mSystem->getRandomizer();
	double              lDraw = 0.0;
	for(;;) {
		const std::string lState = lRandomizer.getState();
		const double      lFirst = lRandomizer.rollUniform();
		const double      lSecond = lRandomizer.rollUniform();
		lRandomizer.setState(lState);
		if((double(float(lFirst)) < lFirst) && (float(lSecond) > float(lFirst))) {
			lDraw = lFirst;
			break;
		}
		lRandomizer.rollUniform();
	}
	entry<Beagle::Double>(lSystem.getRegister(), "intvec.cxupm.distribprob").setWrappedValue(double(float(lDraw)));
	Beagle::Individual lIndiv1 = makeIndividual({0, 1});
	Beagle::Individual lIndiv2 = makeIndividual({1, 0});
	CHECK(mateVectors(lUPMX, lSystem.mContext, lIndiv1, lIndiv2));
	CHECK(values(lIndiv1) == std::vector<int>({0, 1}));
	CHECK(values(lIndiv2) == std::vector<int>({1, 0}));
}

TEST_CASE("IntVec quasi-random operators refuse a vector size other than the quasi-random dimensionality, in every build")
{
	// [IntVec round 2] A dimensionality set up by another operator with another
	// vector size was a Debug assertion in QuasiRandom::getIntegerSequence(); a
	// Release build read the bound vectors out of bounds.
	IntVecSystem                        lSystem(5);
	Beagle::IntVec::InitializationQROp  lInitOp;
	Beagle::IntVec::MutationUniformQROp lMutOp;
	lInitOp.registerParams(*lSystem.mSystem);
	lMutOp.registerParams(*lSystem.mSystem);
	lSystem.init();
	Beagle::QuasiRandom::Handle lQR =
		Beagle::castHandleT<Beagle::QuasiRandom>(lSystem.mSystem->getComponent("QuasiRandom"));
	lQR->reset(3, lSystem.mSystem->getRandomizer());
	lInitOp.init(*lSystem.mSystem);
	lMutOp.init(*lSystem.mSystem);
	Beagle::Individual lIndividual;
	CHECK_THROWS_WITH_AS(lInitOp.initIndividual(lIndividual, lSystem.mContext),
	                     doctest::Contains("dimensionality 3"), Beagle::RunTimeException);
	lIndividual = makeIndividual({0, 1, 2, 3, 4});
	CHECK_THROWS_WITH_AS(lMutOp.mutate(lIndividual, lSystem.mContext),
	                     doctest::Contains("dimensionality 3"), Beagle::RunTimeException);
	lIndividual = makeIndividual({0, 1, 2});
	CHECK_NOTHROW(lMutOp.mutate(lIndividual, lSystem.mContext));
}
