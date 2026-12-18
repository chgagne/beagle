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

// IntVec uniform initialization and mutation: values drawn over the whole
// [min, max] range of each position, including bounds whose difference does
// not fit in an int (the default bounds are INT_MIN and INT_MAX).
//
// The regression test is the case with bounds -2e9 and 2e9: it fails on the
// code before the fix (values out of bounds). The INT_MIN to INT_MAX case
// also passes on that code, whose overflowing int arithmetic wraps to the
// same values; it is there for UBSan builds, which report that overflow.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/IntVec.hpp"

#include <climits>
#include <string>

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

struct IntVecFixture
{
	Beagle::System::Handle            mSystem;
	Beagle::Context                   mContext;
	Beagle::IntVec::InitializationOp  mInitOp;
	Beagle::IntVec::MutationUniformOp mMutOp;

	IntVecFixture(int inMin, int inMax) :
		mSystem(new Beagle::System)
	{
		mSystem->addPackage(new Beagle::IntVec::Package(40));
		mSystem->registerComponentParams();
		mInitOp.registerParams(*mSystem);
		mMutOp.registerParams(*mSystem);
		Beagle::Register& lRegister = mSystem->getRegister();
		entry<Beagle::String>(lRegister, "lg.file.name").setWrappedValue("");
		entry<Beagle::UInt>(lRegister, "lg.console.level").setWrappedValue(0);
		// ec.rand.seed is a ULong, or a ULongArray in an OpenMP build.
		Beagle::Object::Handle lSeed = lRegister["ec.rand.seed"];
		if(Beagle::ULong* lULong = dynamic_cast<Beagle::ULong*>(lSeed.getPointer()))
			lULong->setWrappedValue(1);
		else
			entry<Beagle::ULongArray>(lRegister, "ec.rand.seed") = Beagle::ULongArray(1, 1);
		entry<Beagle::Double>(lRegister, "intvec.mutunif.intpb").setWrappedValue(1.0);
		if(inMin != INT_MIN || inMax != INT_MAX) {
			entry<Beagle::IntArray>(lRegister, "intvec.init.minvalue") = Beagle::IntArray(1, inMin);
			entry<Beagle::IntArray>(lRegister, "intvec.init.maxvalue") = Beagle::IntArray(1, inMax);
			entry<Beagle::IntArray>(lRegister, "intvec.int.minvalue") = Beagle::IntArray(1, inMin);
			entry<Beagle::IntArray>(lRegister, "intvec.int.maxvalue") = Beagle::IntArray(1, inMax);
		}
		mSystem->initComponents();
		mContext.setSystemHandle(mSystem);
	}

	// Initialize then mutate an individual 50 times; count the values drawn
	// out of [inMin, inMax], below and above the middle of the range.
	void run(int inMin, int inMax, unsigned int& outOutside, unsigned int& outLow, unsigned int& outHigh)
	{
		const long long lMiddle = ((long long)inMin + inMax) / 2;
		outOutside = outLow = outHigh = 0;
		Beagle::Individual lIndividual;
		for(unsigned int lRound = 0; lRound < 50; ++lRound) {
			if(lRound == 0)
				mInitOp.initIndividual(lIndividual, mContext);
			else
				mMutOp.mutate(lIndividual, mContext);
			const Beagle::IntVec::IntegerVector& lVector =
				Beagle::castObjectT<const Beagle::IntVec::IntegerVector&>(*lIndividual[0]);
			for(int lValue : lVector) {
				if(lValue < inMin || lValue > inMax)
					++outOutside;
				else if(lValue <= lMiddle)
					++outLow;
				else
					++outHigh;
			}
		}
	}
};

}

TEST_CASE("IntVec uniform operators draw over the default bounds INT_MIN to INT_MAX")
{
	IntVecFixture lFixture(INT_MIN, INT_MAX);
	unsigned int  lOutside, lLow, lHigh;
	lFixture.run(INT_MIN, INT_MAX, lOutside, lLow, lHigh);
	CHECK(lOutside == 0);
	// 2000 draws: both halves of the range are reached.
	CHECK(lLow > 800);
	CHECK(lHigh > 800);
}

TEST_CASE("IntVec uniform operators stay within bounds wider than INT_MAX")
{
	// max - min = 4e9 does not fit in an int.
	IntVecFixture lFixture(-2000000000, 2000000000);
	unsigned int  lOutside, lLow, lHigh;
	lFixture.run(-2000000000, 2000000000, lOutside, lLow, lHigh);
	CHECK(lOutside == 0);
	CHECK(lLow > 800);
	CHECK(lHigh > 800);
}

TEST_CASE("IntVec uniform operators draw small ranges as before")
{
	IntVecFixture lFixture(-3, 4);
	unsigned int  lOutside, lLow, lHigh;
	lFixture.run(-3, 4, lOutside, lLow, lHigh);
	CHECK(lOutside == 0);
	CHECK(lLow > 0);
	CHECK(lHigh > 0);
}
