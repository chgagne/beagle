/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/MigrationRingOp.cpp
 *  \brief  Source code of class MigrationRingOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 */

#include "Beagle/EC.hpp"

using namespace std;
using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a ring migration operator with random selection of emigrants.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 *
 *  The selection operator is a new Beagle::EC::SelectRandomOp and there is no
 *  replacement operator, so the immigrants replace the emigrants.
 */
MigrationRingOp::MigrationRingOp(std::string inName) :
	Beagle::EC::MigrationMapOp(new Beagle::EC::SelectRandomOp, NULL, inName),
	mNumberMigrants(NULL)
{ }


/*!
 *  \brief Constructs a ring migration operator with the given selection operators.
 *  \param inSelectionOp Selection operator that chooses the emigrants.
 *  \param inReplacementOp Selection operator that chooses the individuals
 *    replaced by immigrants; NULL to replace the emigrants themselves.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
MigrationRingOp::MigrationRingOp(SelectionOp::Handle inSelectionOp,
                                 SelectionOp::Handle inReplacementOp,
                                 std::string         inName) :
	Beagle::EC::MigrationMapOp(inSelectionOp, inReplacementOp, inName),
	mNumberMigrants(NULL)
{ }


/*!
 *  \brief Registers the migration size and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::MigrationMapOp::registerParams(), then registers
 *  `ec.mig.size` (UInt, default 5), or takes the existing entry.
 */
void MigrationRingOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EC::MigrationMapOp::registerParams(ioSystem);
	Register::Description lDescription(
		"Size of each migration",
		"UInt",
		"5",
		"Number of individuals migrating between each deme, at a each migration.");
	mNumberMigrants = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("ec.mig.size", new UInt(5), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Builds the ring migration map, then validates it.
 *  \param ioSystem Evolutionary system.
 *
 *  Sets entry \f$(i, (i + 1) \bmod N)\f$ of the map to `ec.mig.size` and all
 *  other entries to 0, for the \e N entries of `ec.pop.size`, then calls
 *  Beagle::EC::MigrationMapOp::init(). With a single deme the map has the deme send
 *  to itself, but MigrationOp::operate() never migrates with fewer than two
 *  demes.
 */
void MigrationRingOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// Create migration map for a ring migration with given number of migrants.
	const unsigned int lNbDeme = mPopSize->size();
	const unsigned int lNbMigrants = mNumberMigrants->getWrappedValue();
	mMigrationMap.resize(lNbDeme);
	for(unsigned int i = 0; i < lNbDeme; ++i) {
		mMigrationMap[i].clear();
		mMigrationMap[i].resize(lNbDeme, 0);
		const unsigned int lNextDemeIndex = (i == (lNbDeme - 1)) ? 0 : i + 1;
		mMigrationMap[i][lNextDemeIndex] = lNbMigrants;
	}

	MigrationMapOp::init(ioSystem);
	Beagle_StackTraceEndM();
}
