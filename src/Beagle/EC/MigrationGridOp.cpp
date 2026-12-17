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
 *  \file   Beagle/EC/MigrationGridOp.cpp
 *  \brief  Source code of class MigrationGridOp.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a grid migration operator with random selection of emigrants.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 *
 *  Uses the default selection of Beagle::EC::MigrationMapOp: a new
 *  Beagle::EC::SelectRandomOp, no replacement operator.
 */
MigrationGridOp::MigrationGridOp(std::string inName) :
	MigrationMapOp(inName),
	mGridWidth(NULL),
	mToroidal(NULL)
{ }

/*!
 *  \brief Constructs a grid migration operator with the given selection operators.
 *  \param inSelectionOp Selection operator that chooses the emigrants.
 *  \param inReplacementOp Selection operator that chooses the individuals
 *    replaced by immigrants; NULL to replace the emigrants themselves.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
MigrationGridOp::MigrationGridOp(SelectionOp::Handle inSelectionOp,
                                 SelectionOp::Handle inReplacementOp,
                                 std::string         inName) :
	MigrationMapOp(inSelectionOp, inReplacementOp, inName),
	mGridWidth(NULL),
	mToroidal(NULL)
{ }


/*!
 *  \brief Registers the grid parameters and those of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::MigrationMapOp::registerParams(), then registers
 *  `ec.mig.size` (UInt, default 5), `ec.mig.gridwidth` (UInt, default 0) and
 *  `ec.mig.toroidal` (Bool, default 1), or takes the existing entries.
 */
void MigrationGridOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MigrationMapOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Size of each migration",
			"UInt",
			"5",
			"Number of individuals migrating between each deme, at a each migration.");
		mNumberMigrants = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.mig.size", new UInt(5), lDescription));
	}
	// Grid width
	{
		std::ostringstream lOSS;
		lOSS << "Width of migration grid.  If set to zero the operator will attempt to ";
		lOSS << "form an approximately square grid.";
		Register::Description lDescription(
			"Width of migration grid",
			"UInt",
			"0",
			lOSS.str());
		mGridWidth = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.mig.gridwidth", new UInt(0), lDescription));
	}
	// Flag to make grid toroidal
	{
		std::ostringstream lOSS;
		lOSS << "Flag to make grid toroidal. If set to true then the top of the grid ";
		lOSS << "will migrate individuals to the bottom (and vice versa) and demes on the left ";
		lOSS << "of the grid will migrate to the right (and vice versa).";
		Register::Description lDescription(
			"Flag to make grid toroidal",
			"Bool",
			"1",
			lOSS.str());
		mToroidal = castHandleT<Bool>(
			ioSystem.getRegister().insertEntry("ec.mig.toroidal", new Bool(true), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Builds the grid migration map, then validates it.
 *  \param ioSystem Evolutionary system; its logger receives the grid layout and
 *    the warning about small tori.
 *  \throw Beagle::ValidationException If the map fails
 *    Beagle::EC::MigrationMapOp::validateMap().
 *
 *  Lays out the demes and sets each deme's row of the map as described in the
 *  class description, then calls Beagle::EC::MigrationMapOp::init().
 */
void MigrationGridOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	const unsigned int lNbDemes = mPopSize->size();
	bool               lToroidal = mToroidal->getWrappedValue();

	// No toroidal grid with less than 5 demes.
	if(lToroidal && lNbDemes < 5) {
		Beagle_LogBasicM(
			ioSystem.getLogger(),
			std::string("WARNING: In MigrationGridOp: Toroidal grids are not generated for configurations ") +
				"of fewer than five demes; value of ec.mig.toroidal will be reset to false");
		lToroidal = false;
	}
	Beagle_LogVerboseM(
		ioSystem.getLogger(),
		std::string("The grid will ") + ((lToroidal) ? ("be") : ("not be")) + " toroidal");

	// What will be the base size of the grid?
	unsigned int lGridWidth = mGridWidth->getWrappedValue();
	if(lGridWidth == 0) {
		lGridWidth = (unsigned int)(std::ceil(std::sqrt((double)lNbDemes)));
	}
	Beagle_AssertM(lGridWidth != 0);
	const unsigned int lGridHeight = lNbDemes / lGridWidth;
	const unsigned int lGridExtras = lNbDemes % lGridWidth;
	Beagle_LogVerboseM(
		ioSystem.getLogger(),
		std::string("The migration grid will be ") +
			uint2str(lGridWidth) + " demes across by " + uint2str(lGridHeight) + " demes down" +
			((lGridExtras == 0) ? ("") : (std::string(" (plus ") + uint2str(lGridExtras) + " demes in an extra row)")));

	// Specify the migration map by specifying the demes that provide immigrants
	mMigrationMap.resize(lNbDemes);
	for(unsigned int i = 0; i < lNbDemes; ++i) {
		mMigrationMap[i].clear();
		mMigrationMap[i].resize(lNbDemes, 0);
	}
	const unsigned int lNbMigrants = mNumberMigrants->getWrappedValue();
	unsigned int       lDemeIndex = 0;
	for(unsigned int i = 0; (i < (lGridHeight + 1)) && (lDemeIndex < lNbDemes); ++i) {
		for(unsigned int j = 0; (j < lGridWidth) && (lDemeIndex < lNbDemes); ++j) {

			Beagle_LogDebugM(
				ioSystem.getLogger(),
				std::string("Configuring emigrants connections for ") + uint2ordinal(lDemeIndex + 1) + " deme");

			// Western deme migration
			if(j != 0) {
				mMigrationMap[lDemeIndex][lDemeIndex - 1] = lNbMigrants;
			} else if(lToroidal) {
				unsigned int lWesternID = lDemeIndex + lGridWidth - 1;
				if(lWesternID >= lNbDemes) lWesternID = lNbDemes - 1;
				mMigrationMap[lDemeIndex][lWesternID] = lNbMigrants;
			}

			// Eastern deme migration (the last deme of an incomplete row has none, or wraps)
			if((j != (lGridWidth - 1)) && ((lDemeIndex + 1) < lNbDemes)) {
				mMigrationMap[lDemeIndex][lDemeIndex + 1] = lNbMigrants;
			} else if(lToroidal) {
				mMigrationMap[lDemeIndex][i * lGridWidth] = lNbMigrants;
			}

			// Northern deme migration
			if(i != 0) {
				mMigrationMap[lDemeIndex][lDemeIndex - lGridWidth] = lNbMigrants;
			} else if(lToroidal) {
				const unsigned int lNorthDemeIndex =
					(j < lGridExtras) ? ((lGridWidth * lGridHeight) + j) : ((lGridWidth * (lGridHeight - 1)) + j);
				mMigrationMap[lDemeIndex][lNorthDemeIndex] = lNbMigrants;
			}

			// Southern deme migration
			if(i == lGridHeight) {
				// This is the 'extra' row
				if(lToroidal) {
					mMigrationMap[lDemeIndex][j] = lNbMigrants;
				}
			} else if(i == (lGridHeight - 1)) {
				// This could be the last row
				if(j >= lGridExtras) {
					// This is the bottom of the grid, but not on the extra row
					if(lToroidal) {
						mMigrationMap[lDemeIndex][j] = lNbMigrants;
					}
				} else {
					// There are demes directly below this one in the 'extra' row
					mMigrationMap[lDemeIndex][lDemeIndex + lGridWidth] = lNbMigrants;
				}
			} else {
				// There are demes directly below this one.
				mMigrationMap[lDemeIndex][lDemeIndex + lGridWidth] = lNbMigrants;
			}

			// Increase lDemeIndex.
			++lDemeIndex;
		}
	}

	// A row or a column of one deme wraps onto itself on a torus: a deme does not
	// send migrants to itself.
	for(unsigned int i = 0; i < lNbDemes; ++i) mMigrationMap[i][i] = 0;

	// Call MigrationMapOp post-initialization and exit.
	MigrationMapOp::init(ioSystem);
	Beagle_StackTraceEndM();
}
