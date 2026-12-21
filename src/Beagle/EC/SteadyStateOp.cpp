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
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/EC/SteadyStateOp.cpp
 *  \brief  Source code of class SteadyStateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <algorithm>

using namespace std;
using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a steady-state replacement strategy.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SteadyStateOp::SteadyStateOp(std::string inName) :
	Beagle::ReplacementStrategyOp(inName)
{ }


/*!
 *  \brief Registers `ec.elite.keepsize` and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers `ec.elite.keepsize` (UInt, default 1), or takes the existing entry.
 */
void SteadyStateOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle::ReplacementStrategyOp::registerParams(ioSystem);
	Register::Description lDescription(
		"Elitism keep size",
		"UInt",
		"1",
		"Number of individuals keep as is with strong n-elitism.");
	mElitismKeepSize = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("ec.elite.keepsize", new UInt(1), lDescription));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Breeds one generation of children into the deme, one at a time.
 *  \param ioDeme Deme whose non-elite individuals are replaced.
 *  \param ioContext Evolutionary context of the operation.
 *  \throw Beagle::ValidationException If `ec.elite.keepsize` exceeds the deme
 *    size.
 *
 *  See the class description for the steps.
 */
void SteadyStateOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(getRootNode());
	Beagle_NonNullPointerAssertM(mElitismKeepSize);
	Beagle_ValidateParameterM(mElitismKeepSize->getWrappedValue() <= ioDeme.size(),
	                          "ec.elite.keepsize",
	                          "The elistism keepsize must be less than the deme size!");
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Processing using steady-state replacement strategy the " << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme");
	Beagle_LogTraceM(ioContext.getSystem().getLogger(), (*this));

	RouletteT<unsigned int> lRoulette;
	buildRoulette(lRoulette, ioContext);

	if(mElitismKeepSize->getWrappedValue() > 0) {
		History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
		make_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
		for(unsigned int i = 0; i < mElitismKeepSize->getWrappedValue(); ++i) {
			if(lHistory != NULL) {
				std::vector<HistoryID> lParent;
				HistoryID::Handle      lHID = castHandleT<HistoryID>(ioDeme[0]->getMember("HistoryID"));
				if(lHID != NULL) lParent.push_back(*lHID);
				lHistory->allocateNewID(*ioDeme[0]);
				lHistory->trace(ioContext, lParent, ioDeme[0], getName(), "elitism");
			}
			pop_heap(ioDeme.begin(), (ioDeme.end() - i), IsLessPointerPredicate());
		}
	}

	Beagle::randomShuffle(ioDeme.begin(),
	                      ioDeme.end() - mElitismKeepSize->getWrappedValue(),
	                      ioContext.getSystem().getRandomizer());

	BreederOp::SerialBreedScope lScope(ioContext.getSystem(), &ioDeme);
	for(unsigned int i = 0; i < (ioDeme.size() - mElitismKeepSize->getWrappedValue()); ++i) {
		lScope.nextOffspring();
		unsigned int       lIndexBreeder = lRoulette.select(ioContext.getSystem().getRandomizer());
		const BreederNode* lSelectedBreeder = getRootNode().getPointer();
		for(unsigned int j = 0; j < lIndexBreeder; ++j)
			lSelectedBreeder = lSelectedBreeder->getNextSibling().getPointer();
		Beagle_NonNullPointerAssertM(lSelectedBreeder);
		Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
		Individual::Handle lBredIndiv =
			lSelectedBreeder->getBreederOp()->breed(ioDeme, lSelectedBreeder->getFirstChild(), ioContext);
		Beagle_NonNullPointerAssertM(lBredIndiv);
		// The replaced individual is out of the breeding pool: it can serve the
		// next offspring of the loop as a spare.
		Individual::Handle lReplaced = std::move(ioDeme[i]);
		ioDeme[i] = std::move(lBredIndiv);
		lScope.recycle(lReplaced);
	}
	Beagle_StackTraceEndM();
}
