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
 *  \file   Beagle/EC/TermMaxGenOp.cpp
 *  \brief  Source code of class TermMaxGenOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs the maximum generation criterion.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
TermMaxGenOp::TermMaxGenOp(std::string inName) :
	Beagle::EC::TerminationOp(inName),
	mZeroChecked(false)
{ }


/*!
 *  \brief Registers `ec.term.maxgen` (UInt, default 50).
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Takes the existing entry if the key is already registered.
 */
void TermMaxGenOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle::EC::TerminationOp::registerParams(ioSystem);

	std::ostringstream lOSS;
	lOSS << "Maximum number of generations for the evolution.";
	Register::Description lDescription(
		"Max generation term criterion",
		"UInt",
		"50",
		lOSS.str());
	mMaxGeneration = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("ec.term.maxgen", new UInt(50), lDescription));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether the last generation has been processed.
 *  \param inDeme Deme being processed; not used.
 *  \param ioContext Evolution context; its generation, deme index and vivarium
 *    size are read.
 *  \return True at generation `ec.term.maxgen` on the last deme, or past that
 *    generation on any deme; always false when `ec.term.maxgen` is 0.
 *
 *  See the class description. When `ec.term.maxgen` is 0, the first call
 *  looks for another termination operator in the evolver's bootstrap and
 *  main-loop sets and, if there is none, logs a warning (basic level) that the
 *  run will not end by itself.
 */
bool TermMaxGenOp::terminate(const Deme& /*ioDeme*/, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mMaxGeneration->getWrappedValue() == 0) {
		if((mZeroChecked == false) && (ioContext.getEvolverHandle() != NULL)) {
			mZeroChecked = true;
			bool                       lOther = false;
			const Evolver&             lEvolver = *ioContext.getEvolverHandle();
			const Operator::Bag* const lSets[] = {&lEvolver.getBootStrapSet(), &lEvolver.getMainLoopSet()};
			for(const Operator::Bag* lSet : lSets) {
				for(unsigned int i = 0; i < lSet->size(); ++i) {
					if(((*lSet)[i].getPointer() != this) &&
					   (dynamic_cast<const TerminationOp*>((*lSet)[i].getPointer()) != NULL)) {
						lOther = true;
					}
				}
			}
			if(lOther == false) {
				Beagle_LogBasicM(
					ioContext.getSystem().getLogger(),
					"WARNING: ec.term.maxgen is 0 and the evolver has no other termination operator: the run will not end by itself");
			}
		}
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			std::string("Maximum number of generations (") +
				uint2str(mMaxGeneration->getWrappedValue()) +
				std::string(") termination criterion disabled"));
		return false;
	}
	if(ioContext.getGeneration() > mMaxGeneration->getWrappedValue()) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string("Maximum number of generations (") +
				uint2str(mMaxGeneration->getWrappedValue()) +
				std::string(") termination criterion overpassed"));
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			std::string("Actual generation number is: ") + uint2str(ioContext.getGeneration()));
		return true;
	}
	if((ioContext.getGeneration() == mMaxGeneration->getWrappedValue()) &&
	   (ioContext.getDemeIndex() == (ioContext.getVivarium().size() - 1))) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string("Maximum number of generations (") +
				uint2str(mMaxGeneration->getWrappedValue()) +
				std::string(") termination criterion reached"));
		return true;
	}
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Maximum number of generations (") +
			uint2str(mMaxGeneration->getWrappedValue()) +
			std::string(") termination criterion not reached"));
	return false;
	Beagle_StackTraceEndM();
}
