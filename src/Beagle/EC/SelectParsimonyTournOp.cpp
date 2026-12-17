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
 *  \file   Beagle/EC/SelectParsimonyTournOp.cpp
 *  \brief  Source code of class SelectParsimonyTournOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a parsimony tournament selection operator.
 *  \param inReproProbaName Register key of the reproduction probability, passed to
 *    Beagle::EC::SelectionOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SelectParsimonyTournOp::SelectParsimonyTournOp(std::string inReproProbaName,
                                               std::string inName) :
	SelectionOp(inReproProbaName, inName),
	mNumberParticipants(NULL)
{ }


/*!
 *  \brief Registers the tournament size and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::SelectionOp::registerParams(), then registers
 *  `ec.sel.tournsize` (UInt, default 2), or takes the existing entry.
 */
void SelectParsimonyTournOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	SelectionOp::registerParams(ioSystem);
	Register::Description lDescription(
		"Selection tournaments size",
		"UInt",
		"2",
		"Number of participants for tournament selection.");
	mNumberParticipants = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("ec.sel.tournsize", new UInt(2), lDescription));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Selects one individual by a tournament with parsimony tie-break.
 *  \param ioPool Pool the individual is drawn from; it is not modified and must
 *    not be empty.
 *  \param ioContext Evolutionary context; the system's randomizer and logger are
 *    used.
 *  \return Index of the selected individual in \p ioPool.
 *  \throw Beagle::ValidationException If `ec.sel.tournsize` is 0.
 *
 *  See the class description for the comparison. The draws and the outcome are
 *  logged at the debug level.
 */
unsigned int SelectParsimonyTournOp::selectOneIndividual(Individual::Bag& ioPool, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mNumberParticipants->getWrappedValue() > 0,
	                          "ec.sel.tournsize", ">0");

	unsigned int lChoosenIndividual =
		ioContext.getSystem().getRandomizer().rollInteger(0, ((unsigned int)ioPool.size()) - 1);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Starting by choosing the ") +
			uint2ordinal(lChoosenIndividual + 1) + " individual");

	for(unsigned int j = 1; j < mNumberParticipants->getWrappedValue(); j++) {
		unsigned int lTriedIndividual =
			ioContext.getSystem().getRandomizer().rollInteger(0, ((unsigned int)ioPool.size()) - 1);
		if(ioPool[lChoosenIndividual]->isLess(*ioPool[lTriedIndividual])) {
			lChoosenIndividual = lTriedIndividual;
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				std::string("Trying the ") + uint2ordinal(lTriedIndividual + 1) +
					" individual -> choosing it");
		} else if(ioPool[lChoosenIndividual]->isEqual(*ioPool[lTriedIndividual])) {
			if(ioPool[lTriedIndividual]->getSize() < ioPool[lChoosenIndividual]->getSize()) {
				lChoosenIndividual = lTriedIndividual;
				Beagle_LogDebugM(
					ioContext.getSystem().getLogger(),
					std::string("Trying the ") + uint2ordinal(lTriedIndividual + 1) +
						" individual -> choosing it as it is smaller (parsimony)");
			} else {
				Beagle_LogDebugM(
					ioContext.getSystem().getLogger(),
					std::string("Trying the ") + uint2ordinal(lTriedIndividual + 1) +
						" individual -> the previously choosen one is smaller (parsimony)");
			}
		} else {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				std::string("Trying the ") + uint2ordinal(lTriedIndividual + 1) +
					" individual -> the previously choosen one is better");
		}
	}

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Selecting the " << uint2ordinal(lChoosenIndividual + 1) << " individual");
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *ioPool[lChoosenIndividual]);

	return lChoosenIndividual;
	Beagle_StackTraceEndM();
}
