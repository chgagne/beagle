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

// Characterization of the vector mutation and crossover operators (4.1.0 wave 2,
// rows V2 and V9): the operators read the randomizer and their probabilities
// once per call and take the genotypes by reference. For a fixed seed, each
// operator must give the genotypes recorded from the wave 1 build (4.1.0-dev at
// dc5e2b85), and leave the randomizer at the same point (the last value of each
// record is the next draw after the operator calls). Values are compared to a
// relative 1e-12, since the Gaussian draws go through the C library.
// The Gaussian mutation and SA-ES mutation records were re-recorded in 4.1.0
// wave 5 (decision A3, 2026-12-19), when normal draws started to use both values
// of each Box-Muller pair (see Beagle::Randomizer).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/IntVec.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/SAES.hpp"

#include <cstdio>
#include <string>
#include <utility>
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

typedef std::vector<std::pair<std::string, double>> DoubleParams;

// A system with one package, a quiet logger, the operator's parameters set,
// and the randomizer of the calling thread seeded with 1.
struct Bench
{
	Beagle::System::Handle mSystem;
	Beagle::Context        mContext1;
	Beagle::Context        mContext2;

	explicit Bench(Beagle::PackageAbstract* inPackage) :
		mSystem(new Beagle::System)
	{
		mSystem->addPackage(inPackage);
		mSystem->registerComponentParams();
	}

	template <class Op>
	void prepare(Op& ioOp, const DoubleParams& inParams)
	{
		ioOp.registerParams(*mSystem);
		Beagle::Register& lRegister = mSystem->getRegister();
		entry<Beagle::String>(lRegister, "lg.file.name").setWrappedValue("");
		entry<Beagle::UInt>(lRegister, "lg.console.level").setWrappedValue(0);
		for(const std::pair<std::string, double>& lParam : inParams) {
			Beagle::Object::Handle lEntry = lRegister[lParam.first];
			CAPTURE(lParam.first);
			if(Beagle::Double* lDouble = dynamic_cast<Beagle::Double*>(lEntry.getPointer())) {
				lDouble->setWrappedValue(lParam.second);
			} else if(Beagle::Float* lFloat = dynamic_cast<Beagle::Float*>(lEntry.getPointer())) {
				lFloat->setWrappedValue(float(lParam.second));
			} else {
				FAIL("no Double or Float entry");
			}
		}
		mSystem->initComponents();
		mSystem->getRandomizer().seed(1);
		ioOp.init(*mSystem);
		mContext1.setSystemHandle(mSystem);
		mContext2.setSystemHandle(mSystem);
	}

	// The next draw of the randomizer, to check that the operator drew as many values.
	double next()
	{
		return double(mSystem->getRandomizer().rollInteger(0, 1000000));
	}
};

// Appends the values of every genotype of inIndividual to ioValues.
void appendValues(std::vector<double>& ioValues, const Beagle::Individual& inIndividual)
{
	for(unsigned int i = 0; i < inIndividual.size(); ++i) {
		const Beagle::Genotype* lGenotype = inIndividual[i].getPointer();
		if(const Beagle::BitStr::BitString* lBits = dynamic_cast<const Beagle::BitStr::BitString*>(lGenotype)) {
			for(bool lBit : *lBits) ioValues.push_back(lBit ? 1.0 : 0.0);
		} else if(const Beagle::IntVec::IntegerVector* lInts = dynamic_cast<const Beagle::IntVec::IntegerVector*>(lGenotype)) {
			for(int lInt : *lInts) ioValues.push_back(double(lInt));
		} else if(const Beagle::FltVec::FloatVector* lFloats = dynamic_cast<const Beagle::FltVec::FloatVector*>(lGenotype)) {
			for(double lFloat : *lFloats) ioValues.push_back(lFloat);
		} else if(const Beagle::SAES::PairVector* lPairs = dynamic_cast<const Beagle::SAES::PairVector*>(lGenotype)) {
			for(const Beagle::SAES::Pair& lPair : *lPairs) {
				ioValues.push_back(lPair.mValue);
				ioValues.push_back(lPair.mStrategy);
			}
		} else {
			FAIL("unexpected genotype type");
		}
	}
}

// An individual of inCount bit strings of inSize bits, alternating with inPhase.
Beagle::Individual bits(unsigned int inCount, unsigned int inSize, bool inPhase)
{
	Beagle::Individual lIndividual;
	for(unsigned int g = 0; g < inCount; ++g) {
		Beagle::BitStr::BitString::Handle lBits = new Beagle::BitStr::BitString(inSize);
		for(unsigned int j = 0; j < inSize; ++j) (*lBits)[j] = (((j + g) % 2) == 0) == inPhase;
		lIndividual.push_back(lBits);
	}
	return lIndividual;
}

// An individual of inCount permutations of 0..inSize-1, rotated by inShift (and g).
Beagle::Individual ints(unsigned int inCount, unsigned int inSize, unsigned int inShift)
{
	Beagle::Individual lIndividual;
	for(unsigned int g = 0; g < inCount; ++g) {
		Beagle::IntVec::IntegerVector::Handle lInts = new Beagle::IntVec::IntegerVector(inSize);
		for(unsigned int j = 0; j < inSize; ++j) {
			(*lInts)[j] = int((inShift + g + (j * 3)) % inSize);
		}
		lIndividual.push_back(lInts);
	}
	return lIndividual;
}

// An individual of inCount float vectors of inSize values inBase + 0.1 j.
Beagle::Individual floats(unsigned int inCount, unsigned int inSize, double inBase)
{
	Beagle::Individual lIndividual;
	for(unsigned int g = 0; g < inCount; ++g) {
		Beagle::FltVec::FloatVector::Handle lFloats = new Beagle::FltVec::FloatVector(inSize);
		for(unsigned int j = 0; j < inSize; ++j) (*lFloats)[j] = inBase + (0.1 * j) - (0.3 * g);
		lIndividual.push_back(lFloats);
	}
	return lIndividual;
}

// An individual of inCount SA-ES pair vectors of inSize pairs.
Beagle::Individual pairs(unsigned int inCount, unsigned int inSize)
{
	Beagle::Individual lIndividual;
	for(unsigned int g = 0; g < inCount; ++g) {
		Beagle::SAES::PairVector::Handle lPairs = new Beagle::SAES::PairVector(inSize);
		for(unsigned int j = 0; j < inSize; ++j) {
			(*lPairs)[j] = Beagle::SAES::Pair(0.25 * j - double(g), 0.5 + 0.1 * j);
		}
		lIndividual.push_back(lPairs);
	}
	return lIndividual;
}

// inRounds mutations of ioIndividual; the values after each round, then the next draw.
template <class Op>
std::vector<double> runMutation(Bench& ioBench, Op& ioOp, Beagle::Individual ioIndividual, unsigned int inRounds)
{
	std::vector<double> lValues;
	for(unsigned int r = 0; r < inRounds; ++r) {
		lValues.push_back(ioOp.mutate(ioIndividual, ioBench.mContext1) ? 1.0 : 0.0);
		appendValues(lValues, ioIndividual);
	}
	lValues.push_back(ioBench.next());
	return lValues;
}

// inRounds matings of ioIndiv1 and ioIndiv2; the values after each round, then the next draw.
template <class Op>
std::vector<double> runMating(Bench&             ioBench,
                              Op&                ioOp,
                              Beagle::Individual ioIndiv1,
                              Beagle::Individual ioIndiv2,
                              unsigned int       inRounds)
{
	std::vector<double> lValues;
	for(unsigned int r = 0; r < inRounds; ++r) {
		lValues.push_back(ioOp.mate(ioIndiv1, ioBench.mContext1, ioIndiv2, ioBench.mContext2) ? 1.0 : 0.0);
		appendValues(lValues, ioIndiv1);
		appendValues(lValues, ioIndiv2);
	}
	lValues.push_back(ioBench.next());
	return lValues;
}

// Compares with the recorded values; with no record, prints the values as a C++ literal.
void checkRecord(const char* inName, const std::vector<double>& inActual, const std::vector<double>& inExpected)
{
	const std::string lName(inName);
	CAPTURE(lName);
	if(inExpected.empty()) {
		std::string lLiteral = std::string(inName) + " = {";
		char        lBuffer[40];
		for(unsigned int i = 0; i < inActual.size(); ++i) {
			std::snprintf(lBuffer, sizeof(lBuffer), "%s%.17g", (i == 0) ? "" : ", ", inActual[i]);
			lLiteral += lBuffer;
		}
		lLiteral += "}";
		MESSAGE(lLiteral);
		FAIL_CHECK("no recorded values");
		return;
	}
	REQUIRE(inActual.size() == inExpected.size());
	for(unsigned int i = 0; i < inActual.size(); ++i) {
		CAPTURE(i);
		CHECK(inActual[i] == doctest::Approx(inExpected[i]).epsilon(1e-12));
	}
}

const unsigned int gSize = 8;
const unsigned int gRounds = 4;

} // namespace

TEST_CASE("W2: BitStr flip-bit mutation gives the wave 1 genotypes for seed 1")
{
	Bench                             lBench(new Beagle::BitStr::Package(gSize));
	Beagle::BitStr::MutationFlipBitOp lOp;
	lBench.prepare(lOp, {{"bitstr.mutflip.bitpb", 0.3}});
	checkRecord("flipbit", runMutation(lBench, lOp, bits(2, gSize, true), gRounds), {1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 540565});
}

TEST_CASE("W2: EC crossover templates give the wave 1 genotypes for seed 1")
{
	SUBCASE("one point, one genotype")
	{
		Bench                               lBench(new Beagle::BitStr::Package(gSize));
		Beagle::BitStr::CrossoverOnePointOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("onepoint1", runMating(lBench, lOp, bits(1, gSize, true), bits(1, gSize, false), gRounds), {1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 491263});
	}
	SUBCASE("one point, three genotypes")
	{
		Bench                               lBench(new Beagle::BitStr::Package(gSize));
		Beagle::BitStr::CrossoverOnePointOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("onepoint3", runMating(lBench, lOp, bits(3, gSize, true), bits(3, gSize, false), gRounds), {1, 0, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 491263});
	}
	SUBCASE("two points, one genotype")
	{
		Bench                                lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverTwoPointsOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("twopoints1", runMating(lBench, lOp, ints(1, gSize, 0), ints(1, gSize, 5), gRounds), {1, 0, 3, 6, 1, 1, 4, 2, 5, 5, 0, 3, 6, 4, 7, 7, 2, 1, 0, 0, 3, 6, 4, 4, 2, 5, 5, 3, 6, 1, 1, 7, 7, 2, 1, 0, 0, 6, 1, 1, 7, 7, 2, 5, 3, 3, 6, 4, 4, 2, 5, 1, 0, 0, 6, 1, 4, 4, 2, 2, 5, 3, 3, 6, 1, 7, 7, 5, 117583});
	}
	SUBCASE("two points, three genotypes")
	{
		Bench                                lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverTwoPointsOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("twopoints3", runMating(lBench, lOp, ints(3, gSize, 0), ints(3, gSize, 5), gRounds), {1, 0, 3, 6, 1, 4, 7, 7, 2, 6, 1, 4, 7, 2, 0, 3, 6, 2, 5, 0, 3, 6, 1, 4, 7, 5, 0, 3, 6, 1, 4, 2, 5, 1, 4, 7, 2, 5, 5, 0, 3, 7, 2, 5, 0, 3, 6, 1, 4, 1, 0, 3, 6, 1, 4, 7, 7, 2, 6, 4, 7, 2, 5, 0, 3, 6, 2, 5, 0, 3, 6, 1, 4, 7, 5, 0, 3, 6, 1, 4, 2, 5, 1, 1, 4, 7, 2, 5, 0, 3, 7, 2, 5, 0, 3, 6, 1, 4, 1, 0, 3, 6, 1, 4, 7, 7, 2, 6, 4, 4, 7, 2, 0, 3, 6, 2, 5, 0, 3, 6, 1, 4, 7, 5, 0, 3, 6, 1, 4, 2, 5, 1, 1, 7, 2, 5, 5, 0, 3, 7, 2, 5, 0, 3, 6, 1, 4, 1, 0, 3, 6, 1, 4, 7, 2, 5, 1, 1, 7, 2, 5, 5, 0, 3, 7, 5, 0, 3, 6, 1, 4, 7, 5, 0, 3, 6, 1, 4, 7, 2, 6, 4, 4, 7, 2, 0, 3, 6, 2, 2, 5, 0, 3, 6, 1, 4, 21440});
	}
	SUBCASE("uniform, two genotypes")
	{
		Bench                              lBench(new Beagle::FltVec::Package(gSize));
		Beagle::FltVec::CrossoverUniformOp lOp;
		lBench.prepare(lOp, {{"fltvec.cxunif.distribprob", 0.4}});
		checkRecord("uniform2", runMating(lBench, lOp, floats(2, gSize, 0.0), floats(2, gSize, 5.0), gRounds), {1, 0, 0.10000000000000001, 0.20000000000000001, 0.30000000000000004, 5.4000000000000004, 5.5, 5.5999999999999996, 0.70000000000000007, 4.7000000000000002, 4.7999999999999998, 4.9000000000000004, 5, 5.1000000000000005, 5.2000000000000002, 5.2999999999999998, 0.40000000000000008, 5, 5.0999999999999996, 5.2000000000000002, 5.2999999999999998, 0.40000000000000002, 0.5, 0.60000000000000009, 5.7000000000000002, -0.29999999999999999, -0.19999999999999998, -0.099999999999999978, 5.5511151231257827e-17, 0.10000000000000003, 0.20000000000000001, 0.3000000000000001, 5.4000000000000004, 1, 5, 0.10000000000000001, 0.20000000000000001, 0.30000000000000004, 5.4000000000000004, 0.5, 5.5999999999999996, 0.70000000000000007, -0.29999999999999999, 4.7999999999999998, 4.9000000000000004, 5.5511151231257827e-17, 0.10000000000000003, 5.2000000000000002, 5.2999999999999998, 0.40000000000000008, 0, 5.0999999999999996, 5.2000000000000002, 5.2999999999999998, 0.40000000000000002, 5.5, 0.60000000000000009, 5.7000000000000002, 4.7000000000000002, -0.19999999999999998, -0.099999999999999978, 5, 5.1000000000000005, 0.20000000000000001, 0.3000000000000001, 5.4000000000000004, 1, 5, 0.10000000000000001, 0.20000000000000001, 0.30000000000000004, 0.40000000000000002, 0.5, 0.60000000000000009, 0.70000000000000007, -0.29999999999999999, 4.7999999999999998, 4.9000000000000004, 5.5511151231257827e-17, 5.1000000000000005, 0.20000000000000001, 5.2999999999999998, 0.40000000000000008, 0, 5.0999999999999996, 5.2000000000000002, 5.2999999999999998, 5.4000000000000004, 5.5, 5.5999999999999996, 5.7000000000000002, 4.7000000000000002, -0.19999999999999998, -0.099999999999999978, 5, 0.10000000000000003, 5.2000000000000002, 0.3000000000000001, 5.4000000000000004, 1, 5, 0.10000000000000001, 0.20000000000000001, 0.30000000000000004, 5.4000000000000004, 0.5, 5.5999999999999996, 5.7000000000000002, 4.7000000000000002, -0.19999999999999998, 4.9000000000000004, 5.5511151231257827e-17, 0.10000000000000003, 0.20000000000000001, 5.2999999999999998, 0.40000000000000008, 0, 5.0999999999999996, 5.2000000000000002, 5.2999999999999998, 0.40000000000000002, 5.5, 0.60000000000000009, 0.70000000000000007, -0.29999999999999999, 4.7999999999999998, -0.099999999999999978, 5, 5.1000000000000005, 5.2000000000000002, 0.3000000000000001, 5.4000000000000004, 540565});
	}
}

TEST_CASE("W2: FltVec operators give the wave 1 genotypes for seed 1")
{
	SUBCASE("blend crossover")
	{
		Bench                            lBench(new Beagle::FltVec::Package(gSize));
		Beagle::FltVec::CrossoverBlendOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("blend", runMating(lBench, lOp, floats(2, gSize, 0.0), floats(2, gSize, 1.0), gRounds), {1, 0.33404399687424302, 1.5943696162663403, 1.1406489785760641, 1.6651147224009037, -0.099771237839013233, 0.25624889554455876, 0.70466513549909005, 2.1980810307897629, -0.50648821489885443, -0.22782204747200011, -0.41532280892133711, 0.29316145228222018, -0.027479577437043129, 0.47582148043438793, 0.49112145015969882, 1.2394920807331802, 0.66595600312575698, -0.39436961626634004, 0.2593510214239359, -0.065114722400903671, 1.899771237839013, 1.7437511044554412, 1.4953348645009101, 0.20191896921023728, 0.90648821489885445, 0.82782204747200017, 1.215322808921337, 0.70683854771777987, 1.2274795774370431, 0.92417851956561203, 1.1088785498403013, 0.56050791926682009, 1, 0.43147176682327387, -1.1323472820099636, 0.63158178696615586, -0.39839469551907003, 0.57685201716234136, 0.44448787622431873, 1.3928949048162615, 1.1019957778488192, -0.63520401211745381, 0.18061276241539756, 1.6331510833765028, 0.27626457969723717, -0.58621852629321225, 0.7308594350843669, 1.0106150261198541, 0.33785268668174401, 0.56852823317672607, 2.3323472820099638, 0.76841821303384417, 1.9983946955190701, 1.2231479828376584, 1.5555121237756815, 0.80710509518373874, 1.2980042221511809, 1.0352040121174537, 0.4193872375846025, -0.8331510833765029, 0.72373542030276283, 1.7862185262932122, 0.66914056491563312, 0.5893849738801461, 1.4621473133182563, 1, 0.47733217739022998, 0.30345546999624112, 0.716061812437356, 0.46779813604878684, 0.43516705629753732, 1.9757632558877045, 1.4536981492691414, 1.3091332819189334, 1.2047322738121065, 0.40313649076033836, -1.9097490584420533, 0.77095030894169514, -0.28527875473693665, 0.75026374785188599, 0.63797586804651207, 0.94081762487635012, 0.52266782260976996, 0.89654453000375911, 0.68393818756264402, 1.1322018639512132, 1.3648329437024624, 0.024236744112295757, 0.74630185073085886, 1.0908667180810667, -0.80473227381210644, 0.1968635092396617, 2.7097490584420534, 0.22904969105830492, 1.4852787547369366, 0.64973625214811404, 0.96202413195348802, 0.85918237512365014, 1, 0.53412768958269663, 1.032979028353566, 0.6746476071151325, 1.237372868982177, 0.12845950902924397, -0.28645940913026985, 1.7521418789359058, 1.2990712032024849, 1.5269281209159116, 0.4818324397246897, 3.8936571726336764, 0.31518149821579827, -0.82230005003436124, 0.68128871332137253, 0.74887012290425525, 0.87197395070888772, 0.46587231041730343, 0.16702097164643415, 0.72535239288486753, 0.36262713101782301, 1.6715404909707559, 2.2864594091302699, 0.44785812106409456, 1.1009287967975152, -1.1269281209159114, 0.11816756027531035, -3.0936571726336761, 0.68481850178420178, 2.0223000500343611, 0.71871128667862749, 0.85112987709574484, 0.92802604929111254, 540565});
	}
	SUBCASE("SBX crossover")
	{
		Bench                          lBench(new Beagle::FltVec::Package(gSize));
		Beagle::FltVec::CrossoverSBXOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("sbx", runMating(lBench, lOp, floats(2, gSize, 0.0), floats(2, gSize, 1.0), gRounds), {1, 0.029348271563268635, -2.2105458380939207, 0.093158612716280967, -0.17494882673244927, 0.86942042810349407, 0.68241693307660878, 0.67719350799014721, -2.8235926130294948, -0.13228585344070459, -0.089348559773049438, 0.11526484484940711, 0.037167475114681991, 0.24023406980085246, 0.24056514733061685, 0.35793296733031538, 0.32586944385653405, 0.97065172843673131, 3.4105458380939204, 1.306841387283719, 1.7749488267324494, 0.93057957189650597, 1.3175830669233912, 1.522806492009853, 5.2235926130294956, 0.53228585344070456, 0.68934855977304954, 0.68473515515059291, 0.96283252488531801, 0.95976593019914747, 1.1594348526693832, 1.2420670326696848, 1.4741305561434663, 1, 0.064265772775975477, -4.9635051073085021, 0.076589643040904931, -0.64463284196469439, 0.87116544423483866, 0.72824644796740501, 0.60667963757543431, -2.8916815606026542, -0.046633735932980556, -0.074079924805547204, -0.055810053451792865, 0.14293813678035422, 0.46336939145738454, 0.2295133849339292, 0.29202144055747281, -0.1322160278060022, 0.93573422722402455, 6.1635051073085014, 1.3234103569590949, 2.2446328419646941, 0.92883455576516127, 1.2717535520325951, 1.593320362424566, 5.2916815606026546, 0.4466337359329805, 0.67407992480554735, 0.85581005345179284, 0.85706186321964584, 0.73663060854261542, 1.1704866150660711, 1.3079785594425273, 1.9322160278060025, 1, 0.089749169550386171, -4.8000206376726418, 0.050095762919515868, -0.57454393422560546, 0.88111868825008677, 0.45169077493709164, 0.73767223405199045, -4.1665462644909113, -0.13514989825043769, -0.15168249462284411, -0.7426470333213413, 0.013144622609026385, 0.48306742787527013, 0.43162553365261197, 0.20277654001292017, -0.14501873757260492, 0.91025083044961397, 6.0000206376726402, 1.3499042370804841, 2.1745439342256052, 0.91888131174991317, 1.5483092250629085, 1.4623277659480098, 6.5665462644909116, 0.53514989825043757, 0.7516824946228442, 1.5426470333213413, 0.98685537739097351, 0.71693257212472983, 0.96837446634738822, 1.3972234599870799, 1.9450187375726053, 1, -0.15366304808192449, -7.7553095207083169, -0.39203104714496739, -1.1661094099980194, 0.8895385855740664, 0.21501405188257669, 0.94511725787460765, -3.1865079881239731, -0.03384114051643243, 0.078151709209830639, -1.4292989351415484, -0.05947903873018176, 0.53199633810735203, 0.41255393728499357, 0.23600157472438779, -0.30227424222201871, 1.1536630480819248, 8.9553095207083153, 1.7920310471449672, 2.7661094099980192, 0.91046141442593342, 1.7849859481174235, 1.2548827421253927, 5.5865079881239739, 0.43384114051643236, 0.52184829079016948, 2.2292989351415482, 1.0594790387301818, 0.66800366189264793, 0.98744606271500646, 1.3639984252756121, 2.1022742422220193, 540565});
	}
	SUBCASE("Gaussian mutation")
	{
		Bench                              lBench(new Beagle::FltVec::Package(gSize));
		Beagle::FltVec::MutationGaussianOp lOp;
		lBench.prepare(lOp, {{"fltvec.mutgauss.floatpb", 0.5}});
		checkRecord("gauss", runMutation(lBench, lOp, floats(2, gSize, 0.0), gRounds), {1, -0.063532145072698207, 0.10000000000000001, -0.13677613423332152, 0.38485277411923874, 0.39948844870776035, 0.46495187955413919, 0.62663281257829739, 0.6555093155320495, -0.3806232508354514, -0.19999999999999998, -0.099999999999999978, 5.5511151231257827e-17, 0.065678205272971579, 0.20000000000000001, 0.22038594179879956, 0.42625500096459779, 1, 0.13994910927027066, 0.10000000000000001, -0.13677613423332152, 0.38485277411923874, 0.29637366808200549, 0.42510459305987025, 0.70242517934050397, 0.6555093155320495, -0.3806232508354514, -0.19999999999999998, -0.099999999999999978, 5.5511151231257827e-17, 0.28981006245642066, 0.047459091365958217, 0.22038594179879956, 0.42625500096459779, 1, 0.13994910927027066, 0.10000000000000001, -0.15425015070200018, 0.38485277411923874, 0.3349220607585956, 0.49504722951925706, 0.70242517934050397, 0.6555093155320495, -0.49858027114430287, -0.19999999999999998, -0.099999999999999978, 0.063782466194285709, 0.28981006245642066, 0.0096450154090349655, 0.36909783602875657, 0.45790494902926299, 1, 0.13994910927027066, -0.048988114161367891, -0.15422623994746057, 0.38485277411923874, 0.3349220607585956, 0.49504722951925706, 0.70242517934050397, 0.62913934336812272, -0.47202359672032512, -0.30541067831040325, -0.13696355315153472, 0.076335896088058769, 0.28981006245642066, 0.078121718428675366, 0.32152878961066572, 0.40576280393752701, 342949});
	}
	SUBCASE("quasi-random Gaussian mutation")
	{
		Bench                                lBench(new Beagle::FltVec::Package(gSize));
		Beagle::FltVec::MutationGaussianQROp lOp;
		Beagle::FltVec::InitGaussianQROp     lInitOp;
		lInitOp.registerParams(*lBench.mSystem);
		lBench.prepare(lOp, {{"fltvec.mutgauss.floatpb", 0.5}});
		checkRecord("gaussqr", runMutation(lBench, lOp, floats(2, gSize, 0.0), gRounds), {1, 0, 0.19623337225464887, 0.21419210954133605, 0.41688253778031015, 0.40000000000000002, 0.45259390782871101, 0.7696912067991214, 0.64174493512371766, -0.38524756902204882, -0.10161906087267161, -0.099999999999999978, 0.062425599016565948, 0.010671238404349276, 0.20000000000000001, 0.16647343693140224, 0.3777183574983608, 1, 0.034077819882620722, 0.19623337225464887, 0.089556894563146361, 0.30646537240400529, 0.40000000000000002, 0.45259390782871101, 0.80622992704360674, 0.64174493512371766, -0.33853705773262399, -0.071600038043377501, -0.054241299258345324, 0.062425599016565948, 0.090797437377409404, 0.20000000000000001, 0.16647343693140224, 0.3777183574983608, 1, 0.16723860665339463, 0.19623337225464887, 0.089556894563146361, 0.17550772692228339, 0.40000000000000002, 0.56943990232017372, 0.76623550261300921, 0.64174493512371766, -0.36661249784522082, -0.071600038043377501, -0.054241299258345324, 0.085628203105594783, 0.030520168998213762, 0.20000000000000001, 0.14552080684358532, 0.3777183574983608, 1, 0.16723860665339463, 0.16936886094547304, 0.089556894563146361, 0.12670327030141482, 0.40000000000000002, 0.56943990232017372, 0.76623550261300921, 0.69660120439007922, -0.36661249784522082, -0.071600038043377501, -0.054241299258345324, 0.085628203105594783, -0.026847643461274953, 0.40162694671183541, 0.16871332942409131, 0.3777183574983608, 78356});
	}
}

TEST_CASE("W2: IntVec crossovers give the wave 1 genotypes for seed 1")
{
	SUBCASE("cycle")
	{
		Bench                            lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverCycleOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("cycle", runMating(lBench, lOp, ints(2, gSize, 0), ints(2, gSize, 5), gRounds), {1, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 5, 0, 3, 6, 1, 4, 7, 2, 6, 1, 4, 7, 2, 5, 0, 3, 1, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 5, 0, 3, 6, 1, 4, 7, 2, 6, 1, 4, 7, 2, 5, 0, 3, 1, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 5, 0, 3, 6, 1, 4, 7, 2, 6, 1, 4, 7, 2, 5, 0, 3, 1, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 5, 0, 3, 6, 1, 4, 7, 2, 6, 1, 4, 7, 2, 5, 0, 3, 128037});
	}
	SUBCASE("indices")
	{
		Bench                              lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverIndicesOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("indices", runMating(lBench, lOp, ints(2, gSize, 0), ints(2, gSize, 5), gRounds), {1, 0, 5, 3, 6, 1, 7, 2, 4, 1, 7, 4, 2, 0, 5, 3, 6, 0, 3, 6, 1, 4, 5, 7, 2, 6, 1, 4, 7, 5, 2, 0, 3, 1, 0, 3, 5, 6, 1, 7, 2, 4, 1, 4, 7, 5, 2, 0, 3, 6, 0, 3, 1, 4, 5, 7, 6, 2, 6, 1, 7, 4, 2, 0, 5, 3, 1, 0, 7, 3, 6, 5, 1, 2, 4, 1, 4, 7, 2, 5, 0, 3, 6, 0, 3, 1, 4, 5, 2, 6, 7, 6, 4, 1, 7, 2, 0, 5, 3, 1, 0, 7, 3, 6, 5, 4, 1, 2, 4, 1, 7, 0, 2, 5, 3, 6, 0, 3, 1, 5, 2, 4, 6, 7, 6, 1, 4, 7, 2, 0, 5, 3, 835736});
	}
	SUBCASE("non-Abelian")
	{
		Bench                              lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverNonAbelOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("nonabel", runMating(lBench, lOp, ints(2, gSize, 0), ints(2, gSize, 5), gRounds), {1, 5, 6, 7, 0, 1, 2, 3, 4, 1, 2, 3, 4, 5, 6, 7, 0, 7, 0, 1, 2, 3, 4, 5, 6, 3, 4, 5, 6, 7, 0, 1, 2, 1, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 1, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 1, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 128037});
	}
	SUBCASE("NWOX")
	{
		Bench                           lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverNWOXOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("nwox", runMating(lBench, lOp, ints(2, gSize, 0), ints(2, gSize, 5), gRounds), {1, 0, 3, 7, 6, 1, 4, 2, 5, 6, 1, 4, 7, 2, 5, 0, 3, 5, 0, 3, 1, 4, 7, 6, 2, 1, 4, 7, 2, 5, 6, 0, 3, 1, 5, 0, 3, 1, 4, 7, 6, 2, 1, 4, 7, 2, 5, 6, 0, 3, 0, 3, 7, 6, 1, 4, 2, 5, 1, 4, 6, 7, 2, 5, 0, 3, 1, 0, 3, 7, 6, 1, 4, 2, 5, 1, 4, 7, 2, 5, 6, 0, 3, 5, 0, 3, 1, 4, 7, 6, 2, 1, 4, 6, 7, 2, 5, 0, 3, 1, 0, 3, 1, 5, 4, 7, 6, 2, 1, 4, 7, 6, 2, 5, 0, 3, 0, 3, 7, 6, 1, 4, 2, 5, 1, 4, 7, 2, 5, 6, 0, 3, 167302});
	}
	SUBCASE("ordered")
	{
		Bench                              lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverOrderedOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("ordered", runMating(lBench, lOp, ints(2, gSize, 0), ints(2, gSize, 5), gRounds), {1, 0, 3, 7, 6, 1, 4, 2, 5, 6, 1, 4, 7, 2, 0, 3, 5, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 1, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 0, 3, 7, 6, 1, 4, 2, 5, 1, 4, 5, 7, 2, 0, 3, 6, 1, 0, 3, 7, 6, 1, 4, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 5, 7, 2, 0, 3, 6, 1, 0, 3, 6, 1, 4, 7, 2, 5, 1, 4, 7, 5, 2, 0, 3, 6, 0, 3, 6, 7, 1, 4, 2, 5, 1, 4, 7, 2, 5, 0, 3, 6, 167302});
	}
	SUBCASE("PMX")
	{
		Bench                          lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverPMXOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("pmx", runMating(lBench, lOp, ints(2, gSize, 0), ints(2, gSize, 5), gRounds), {1, 0, 3, 7, 6, 1, 4, 2, 5, 6, 1, 4, 7, 2, 0, 3, 5, 5, 0, 3, 1, 4, 7, 6, 2, 1, 4, 7, 2, 5, 6, 0, 3, 1, 5, 0, 3, 1, 4, 7, 6, 2, 0, 1, 4, 2, 5, 6, 3, 7, 0, 3, 7, 6, 1, 4, 2, 5, 1, 4, 5, 7, 2, 0, 6, 3, 1, 0, 3, 7, 6, 1, 4, 2, 5, 1, 4, 0, 2, 5, 6, 3, 7, 5, 0, 3, 1, 4, 7, 6, 2, 0, 1, 5, 7, 2, 4, 6, 3, 1, 0, 3, 1, 5, 4, 7, 6, 2, 1, 6, 0, 5, 2, 4, 3, 7, 6, 0, 3, 7, 1, 4, 2, 5, 0, 1, 2, 7, 5, 6, 4, 3, 167302});
	}
	SUBCASE("UPMX")
	{
		Bench                           lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::CrossoverUPMXOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("upmx", runMating(lBench, lOp, ints(2, gSize, 0), ints(2, gSize, 5), gRounds), {1, 0, 3, 6, 4, 7, 1, 2, 5, 4, 7, 6, 5, 2, 0, 3, 1, 5, 0, 3, 6, 4, 7, 1, 2, 1, 4, 7, 6, 5, 2, 0, 3, 1, 0, 3, 6, 4, 7, 1, 2, 5, 1, 7, 5, 2, 6, 0, 3, 4, 5, 0, 3, 6, 4, 7, 1, 2, 4, 1, 7, 5, 2, 6, 0, 3, 1, 0, 3, 6, 7, 4, 2, 1, 5, 1, 7, 5, 2, 0, 6, 3, 4, 5, 0, 3, 6, 7, 4, 2, 1, 4, 1, 7, 5, 2, 0, 6, 3, 1, 0, 3, 6, 4, 7, 1, 2, 5, 7, 4, 5, 0, 2, 6, 3, 1, 5, 0, 3, 6, 4, 7, 1, 2, 1, 7, 4, 5, 0, 2, 6, 3, 540565});
	}
}

TEST_CASE("W2: IntVec mutations give the wave 1 genotypes for seed 1")
{
	SUBCASE("move sequence")
	{
		Bench                                  lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::MutationMoveSequenceOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("movesequence", runMutation(lBench, lOp, ints(2, gSize, 0), gRounds), {1, 0, 3, 6, 2, 1, 4, 7, 5, 1, 4, 7, 2, 5, 0, 3, 6, 1, 2, 1, 4, 0, 3, 6, 7, 5, 7, 2, 5, 0, 1, 4, 3, 6, 1, 2, 1, 4, 0, 6, 7, 5, 3, 7, 6, 2, 5, 0, 1, 4, 3, 1, 2, 1, 4, 0, 3, 6, 7, 5, 7, 6, 1, 2, 5, 0, 4, 3, 401660});
	}
	SUBCASE("reverse sequence")
	{
		Bench                                     lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::MutationReverseSequenceOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("reversesequence", runMutation(lBench, lOp, ints(2, gSize, 0), gRounds), {1, 0, 3, 6, 7, 4, 1, 2, 5, 5, 2, 7, 4, 1, 0, 3, 6, 1, 0, 5, 2, 1, 4, 7, 6, 3, 5, 2, 7, 0, 1, 4, 3, 6, 1, 3, 6, 7, 4, 1, 2, 5, 0, 2, 5, 7, 0, 1, 4, 3, 6, 1, 3, 6, 7, 4, 0, 5, 2, 1, 2, 5, 7, 0, 4, 1, 3, 6, 167302});
	}
	SUBCASE("shuffle")
	{
		Bench                             lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::MutationShuffleOp lOp;
		lBench.prepare(lOp, {{"intvec.mutshuf.intpb", 0.4}});
		checkRecord("shuffle", runMutation(lBench, lOp, ints(2, gSize, 0), gRounds), {1, 7, 5, 6, 1, 3, 2, 0, 4, 3, 7, 1, 2, 5, 0, 4, 6, 1, 2, 5, 0, 1, 3, 7, 6, 4, 3, 7, 6, 1, 5, 0, 4, 2, 1, 4, 5, 0, 1, 3, 7, 2, 6, 5, 1, 6, 3, 7, 0, 4, 2, 1, 4, 0, 7, 6, 3, 1, 2, 5, 5, 1, 2, 3, 7, 6, 4, 0, 523929});
	}
	SUBCASE("shuffle sequence")
	{
		Bench                                     lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::MutationShuffleSequenceOp lOp;
		lBench.prepare(lOp, {});
		checkRecord("shufflesequence", runMutation(lBench, lOp, ints(2, gSize, 0), gRounds), {1, 0, 3, 6, 4, 7, 1, 2, 5, 1, 4, 7, 5, 0, 2, 3, 6, 1, 0, 3, 6, 4, 7, 5, 2, 1, 1, 4, 0, 5, 7, 2, 3, 6, 1, 0, 3, 6, 7, 4, 5, 2, 1, 1, 4, 0, 5, 2, 7, 3, 6, 1, 0, 3, 6, 7, 1, 2, 5, 4, 3, 2, 7, 0, 4, 1, 5, 6, 723457});
	}
	SUBCASE("uniform")
	{
		Bench                             lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::MutationUniformOp lOp;
		lBench.prepare(lOp, {{"intvec.mutunif.intpb", 0.4}});
		checkRecord("intuniform", runMutation(lBench, lOp, ints(2, gSize, 0), gRounds), {1, 0, 3, 6, 1, -1597193335, 2143362693, -1133489216, -444182399, -481419705, 729053692, 1870626073, 2, 5, 0, 795511698, 6, 1, -242867972, 3, -2029854819, 1, -1597193335, 2143362693, -1133489216, -444182399, -481419705, 729053692, 1886039518, 1195672662, 5, 0, 795511698, 6, 1, -1748907203, 3, -2029854819, 1, -1597193335, 2143362693, -1133489216, 1415635672, -974742925, -1893036054, 1886039518, 1195672662, 399713351, 0, 795511698, 6, 1, -1748907203, 3, 824105924, -792354319, 801015372, 2143362693, -1133489216, 1415635672, -2000718989, -1893036054, 1886039518, 1195672662, 399713351, 0, -942985873, 6, 931287});
	}
	SUBCASE("quasi-random uniform")
	{
		Bench                               lBench(new Beagle::IntVec::Package(gSize));
		Beagle::IntVec::MutationUniformQROp lOp;
		Beagle::IntVec::InitializationQROp  lInitOp;
		lInitOp.registerParams(*lBench.mSystem);
		lBench.prepare(lOp, {{"intvec.mutunif.intpb", 0.4}});
		checkRecord("intuniformqr", runMutation(lBench, lOp, ints(2, gSize, 0), gRounds), {1, 0, -1366580504, 0, 1, 4, 378967702, 1288490188, 1921432737, 1, 4, 7, -1486719449, 715827882, 0, 429496729, 113025455, 1, -920350135, -1366580504, 1073741824, 495573149, 4, 378967702, -1288490189, 1921432737, -1533916892, -1757032076, 7, -1486719449, -238609295, 0, 429496729, 113025455, 1, 920350134, -1366580504, 1073741824, 825955249, 4, -1642193378, -1460288881, 1921432737, -1533916892, -1757032076, 7, -1486719449, -238609295, 0, 1975684956, 113025455, 1, 920350134, 585677358, 1073741824, 165191049, 4, -1642193378, -1460288881, -1921432738, -1533916892, -1757032076, 7, -1486719449, 1670265059, 0, -601295422, 113025455, 78356});
	}
}

TEST_CASE("W2: SA-ES mutation gives the wave 1 genotypes for seed 1")
{
	Bench                    lBench(new Beagle::SAES::Package(gSize));
	Beagle::SAES::MutationOp lOp;
	lBench.prepare(lOp, {});
	checkRecord("saes", runMutation(lBench, lOp, pairs(2, gSize), gRounds), {1, 0.93603328661956964, 0.64326365022929299, 0.2561882058089634, 0.59029685055773551, 1.2736226168157876, 0.91172342312422305, 0.80090172678660065, 1.0349755390820448, 0.48219701835502482, 1.4774058496084852, 0.5404631658160699, 1.4501243848093346, 0.74430727399684982, 1.6985414700632941, 2.7743634741703169, 1.1085076995635244, -1.6239680611964302, 0.60980784714054614, -0.30921632460495707, 0.45860615134713834, -0.57873992209727065, 0.33709177766616621, -0.11942082384334481, 0.55499412551242522, 1.8522237061153251, 0.91026748979706562, 0.20843007590827364, 0.82215722930238555, -0.80724084482912073, 1.7047330288655107, 0.94691803545101993, 0.71319489737352604, 1, 1.244219729436798, 0.60393369107973072, 0.30396180124787331, 0.40520206652129692, 1.0761007691435898, 0.51824986275997997, 1.1174362777035123, 0.37025511959300339, 0.76386206579104143, 0.38907725353576272, -1.4828678860630791, 1.3264186440198065, 2.3415675602177091, 1.1810125033183985, 3.2148735025106445, 0.43529186647070672, -1.7780861344866734, 0.41657031981971815, -0.23020871719651098, 0.28286321238442375, -0.51913785536610424, 0.26859708004404204, -0.53441320591407382, 0.23039016360554918, 1.7299225379919083, 0.48692456760515718, -0.17773006121572141, 0.41907831331880763, -0.23106008846343704, 0.43495866090114305, 1.5651183969961275, 0.52932404491771556, 1, 1.8048851049366224, 1.0267828154712995, 0.45914161485537131, 0.49030037360707257, 0.66838248162019254, 0.25201898980484344, 1.2133514011367863, 0.51094326104983279, 0.33718083312075942, 0.36012603337170646, -2.6609388976453441, 0.73773641814444157, 2.1574554346339543, 0.36952990268720948, 2.6249053819645032, 0.77090189220624372, -0.89687031469148759, 0.50709305328533816, -0.15531094709988433, 0.36071495061889147, -0.48077407639367503, 0.18324336593051682, 0.11843538066339135, 0.52529643227770151, 1.3994992312596557, 0.69461831088249548, 0.14683146440519423, 0.57747411364876433, -0.26166767122219226, 0.37366680022899579, 1.6254732865129335, 0.60843000093574928, 1, 2.4100518633555961, 1.037486139487739, 0.32071099504550166, 0.58224525012449435, 0.18813458795890989, 0.47861163959106579, 1.0456718015020758, 0.55306853354403107, -0.12812650760859853, 0.47199473154650523, -2.274117201263, 0.71308027097892301, 2.1132672007152911, 0.48053189878176633, 2.9701036846024524, 1.8699936713708578, -0.95655050863315316, 0.61564980146373427, -0.4117174458571089, 0.80154143704512426, -0.47130630398970702, 0.14104536013451829, -0.013841588554377336, 0.50688169729969701, 1.0699423543978313, 1.034311722247651, 0.6341471349502108, 1.3992328858017069, 0.66633227442456588, 0.81584844808019596, 0.4400834004983678, 1.0215594887841817, 63052});
}
