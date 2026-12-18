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

// FltVec::CrossoverBlendOp keeps its children on the fltvec.float.inc grid
// inside the bounds (Phase 10 ruling 3i): it clamps, then rounds to the
// increment and steps back inside the bounds, as FltVec::MutationGaussianOp
// does. The former code rounded, then clamped, so that a child clamped to a
// bound that is not a multiple of the increment left the grid.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"

#include <cmath>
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

} // namespace

TEST_CASE("FltVec::CrossoverBlendOp children stay on the increment grid inside the bounds")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::FltVec::Package(4));
	Beagle::FltVec::CrossoverBlendOp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	entry<Beagle::String>(lRegister, "lg.file.name").setWrappedValue("");
	entry<Beagle::UInt>(lRegister, "lg.console.level").setWrappedValue(0);
	Beagle::Object::Handle lSeed = lRegister["ec.rand.seed"];
	if(Beagle::ULong* lULong = dynamic_cast<Beagle::ULong*>(lSeed.getPointer()))
		lULong->setWrappedValue(1);
	else
		entry<Beagle::ULongArray>(lRegister, "ec.rand.seed") = Beagle::ULongArray(1, 1);
	// Bounds [0, 1] and increment 0.3: the grid points inside are 0, 0.3, 0.6
	// and 0.9; the upper bound 1 is not one of them.
	entry<Beagle::DoubleArray>(lRegister, "fltvec.float.minvalue") = Beagle::DoubleArray(1, 0.0);
	entry<Beagle::DoubleArray>(lRegister, "fltvec.float.maxvalue") = Beagle::DoubleArray(1, 1.0);
	entry<Beagle::DoubleArray>(lRegister, "fltvec.float.inc") = Beagle::DoubleArray(1, 0.3);
	lSystem->initComponents();
	lOp.init(*lSystem);
	Beagle::Context lContext1, lContext2;
	lContext1.setSystemHandle(lSystem);
	lContext2.setSystemHandle(lSystem);

	unsigned int lAtTop = 0;
	for(unsigned int lRound = 0; lRound < 200; ++lRound) {
		// Parents near the upper bound: BLX-0.5 children often fall beyond it.
		Beagle::Individual lIndiv1, lIndiv2;
		lIndiv1.push_back(new Beagle::FltVec::FloatVector(4, 0.9));
		lIndiv2.push_back(new Beagle::FltVec::FloatVector(4, 0.3));
		lOp.mate(lIndiv1, lContext1, lIndiv2, lContext2);
		for(const Beagle::Individual* lIndiv : {&lIndiv1, &lIndiv2}) {
			const Beagle::FltVec::FloatVector& lVector =
				Beagle::castObjectT<const Beagle::FltVec::FloatVector&>(*(*lIndiv)[0]);
			for(double lValue : lVector) {
				CAPTURE(lRound);
				CAPTURE(lValue);
				CHECK(lValue >= 0.0);
				CHECK(lValue <= 1.0);
				const double lSteps = lValue / 0.3;
				CHECK(std::fabs(lSteps - std::round(lSteps)) < 1e-9);
				if(std::fabs(lValue - 0.9) < 1e-9) ++lAtTop;
			}
		}
	}
	// The top grid point is reached (children beyond the bound come back to 0.9).
	CHECK(lAtTop > 0);
}
