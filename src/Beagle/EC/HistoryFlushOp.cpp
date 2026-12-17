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
 *  \file   Beagle/EC/HistoryFlushOp.cpp
 *  \brief  Source code of class HistoryFlushOp.
 *  \author Alexandre Devert
 */

#include "Beagle/EC.hpp"

#include <cstdio>
#include <fstream>

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a history flush operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
HistoryFlushOp::HistoryFlushOp(std::string inName) :
	Beagle::Operator(inName),
	mMilestonePrefix(NULL),
	mWritingInterval(NULL),
	mPerDemeMilestone(NULL),
	mPopSize(NULL)
{ }


/*!
 *  \brief Registers the milestone parameters the operator tests.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers `ms.write.prefix`, `ms.write.interval`, `ms.write.perdeme` and
 *  `ec.pop.size` with the defaults of Beagle::EC::MilestoneWriteOp, or takes the
 *  existing entries if another operator registered them first (see the class
 *  description).
 */
void HistoryFlushOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle::Operator::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Prefix used to name the evolution milestone files. ";
		lOSS << "An empty string means no milestone.";
		Register::Description lDescription(
			"Milestone filename prefix",
			"String",
			"beagle",
			lOSS.str());
		mMilestonePrefix = castHandleT<String>(
			ioSystem.getRegister().insertEntry("ms.write.prefix", new String("beagle"), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Milestone saving interval (in number of generations). ";
		lOSS << "When zero, only the last generation milestone is saved.";
		Register::Description lIntervalDescription(
			"Milestone saving interval",
			"UInt",
			"0",
			lOSS.str());
		mWritingInterval = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ms.write.interval", new UInt(0), lIntervalDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "If true, this flag indicates that separate milestones ";
		lOSS << "should be written after each demes processing. Otherwise milestones are ";
		lOSS << "written after the processing of a complete populations.";
		Register::Description lDescription(
			"Milestone per deme saving flag",
			"Bool",
			"0",
			lOSS.str());
		mPerDemeMilestone = castHandleT<Bool>(
			ioSystem.getRegister().insertEntry("ms.write.perdeme", new Bool(false), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Number of demes and size of each deme of the population. ";
		lOSS << "The format of an UIntArray is S1,S2,...,Sn, where Si is the ith value. ";
		lOSS << "The size of the UIntArray is the number of demes present in the ";
		lOSS << "vivarium, while each value of the vector is the size of the corresponding ";
		lOSS << "deme.";
		Register::Description lDescription(
			"Vivarium and demes sizes",
			"UIntArray",
			"100",
			lOSS.str());
		mPopSize = castHandleT<UIntArray>(
			ioSystem.getRegister().insertEntry("ec.pop.size", new UIntArray(1, 100), lDescription));
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Flushes the history if a milestone has just been written.
 *  \param ioDeme Current deme; it is one of the vivarium's demes, whose
 *    individuals all receive a new history identifier and a `flush` trace.
 *  \param ioContext Evolutionary context; its generation, deme index, continue
 *    flag, vivarium and System (History component, logger) are used. Its deme
 *    index and deme handle are changed during the traces, then restored.
 *
 *  Applies the test and the steps given in the class description. Does nothing
 *  when no Beagle::History component is installed, apart from the log message.
 */
void HistoryFlushOp::operate(Deme& /*ioDeme*/, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	if(mMilestonePrefix->getWrappedValue().empty()) return;
	if(ioContext.getContinueFlag() == true) {
		if(mWritingInterval->getWrappedValue() == 0) return;
		if((ioContext.getGeneration() % mWritingInterval->getWrappedValue()) != 0) return;
		if((mPerDemeMilestone->getWrappedValue() == false) &&
		   (ioContext.getDemeIndex() != (mPopSize->size() - 1))) return;
	}

	Beagle_LogBasicM(
		ioContext.getSystem().getLogger(),
		"Flushing history into milestone");

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
	if(lHistory != NULL) {
		lHistory->flush();
		// Every deme of the vivarium receives new identifiers, not only the current
		// one: an identifier below the new first one cannot be traced any more.
		const unsigned int lDemeIndex = ioContext.getDemeIndex();
		Deme::Handle       lDemeHandle = ioContext.getDemeHandle();
		Vivarium&          lVivarium = ioContext.getVivarium();
		for(unsigned int d = 0; d < lVivarium.size(); ++d) {
			Deme& lDeme = *lVivarium[d];
			ioContext.setDemeIndex(d);
			ioContext.setDemeHandle(lVivarium[d]);
			for(unsigned int i = 0; i < lDeme.size(); i++) {
				std::vector<HistoryID> lParent;
				HistoryID::Handle      lHID = castHandleT<HistoryID>(lDeme[i]->getMember("HistoryID"));
				if(lHID != NULL) lParent.push_back(*lHID);
				lHistory->allocateNewID(*lDeme[i]);
				lHistory->trace(ioContext, lParent, lDeme[i], getName(), "flush");
			}
		}
		ioContext.setDemeIndex(lDemeIndex);
		ioContext.setDemeHandle(lDemeHandle);
	}

	Beagle_StackTraceEndM();
}
