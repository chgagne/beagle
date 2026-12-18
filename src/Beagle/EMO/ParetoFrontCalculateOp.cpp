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
 *  \file   Beagle/EMO/ParetoFrontCalculateOp.cpp
 *  \brief  Source code of class ParetoFrontCalculateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EMO.hpp"

#include <fstream>

using namespace Beagle;


/*!
 *  \brief Constructs the operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
EMO::ParetoFrontCalculateOp::ParetoFrontCalculateOp(std::string inName) :
	Operator(inName),
	mMilestonePrefix(NULL),
	mWritingInterval(NULL),
	mPerDemeMilestone(NULL),
	mPopSize(NULL)
{ }


/*!
 *  \brief Registers the milestone parameters and the deme sizes.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers `ms.write.prefix`, `ms.write.interval`, `ms.write.perdeme` and
 *  `ec.pop.size` with the defaults of the class description, or takes the
 *  existing entries.
 */
void EMO::ParetoFrontCalculateOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Operator::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Prefix used to name the evolution milestone files. ";
		lOSS << "An empty string means no milestone.";
		Register::Description lDescription(
			"Milestone filename prefix",
			"String",
			"\"beagle\"",
			lOSS.str());
		mMilestonePrefix = castHandleT<String>(
			ioSystem.getRegister().insertEntry("ms.write.prefix", new String("beagle"), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Milestone saving interval (in number of generations). ";
		lOSS << "When zero, only the last generation milestone is saved.";
		Register::Description lDescription(
			"Milestone saving interval",
			"UInt",
			"0",
			lOSS.str());
		mWritingInterval = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ms.write.interval", new UInt(0), lDescription));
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
 *  \brief Replaces the halls-of-fame of the demes and of the vivarium by their
 *    Pareto fronts, if a milestone is due.
 *  \param ioDeme Current deme; not used: all the demes of the context's vivarium
 *    are processed.
 *  \param ioContext Evolutionary context; gives the vivarium, the generation and
 *    the continue flag. Its deme index and deme handle change during the call and
 *    are restored at the end.
 *
 *  See the class description for when the operator runs and what it computes.
 */
void EMO::ParetoFrontCalculateOp::operate(Deme& /*ioDeme*/, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mMilestonePrefix->getWrappedValue().empty()) return;
	if(ioContext.getContinueFlag() == true) {
		if(mWritingInterval->getWrappedValue() == 0) return;
		if((ioContext.getGeneration() % mWritingInterval->getWrappedValue()) != 0) return;
		if((mPerDemeMilestone->getWrappedValue() == false) &&
		   (ioContext.getDemeIndex() != (mPopSize->size() - 1))) return;
	}

	unsigned int lOldDemeIndex = ioContext.getDemeIndex();
	Deme::Handle lOldDemeHandle = ioContext.getDemeHandle();

	for(unsigned int i = 0; i < ioContext.getVivarium().size(); ++i) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string("Computing Pareto front for the ") + uint2ordinal(i + 1) + " deme");
		ioContext.setDemeIndex(i);
		ioContext.setDemeHandle(ioContext.getVivarium()[i]);
		ParetoFrontHOF::Handle lParetoFront = new ParetoFrontHOF;
		lParetoFront->updateWithDeme(1, *ioContext.getVivarium()[i], ioContext);
		ioContext.getVivarium()[i]->removeMember("HallOfFame");
		ioContext.getVivarium()[i]->addMember(lParetoFront);
	}

	Beagle_LogInfoM(
		ioContext.getSystem().getLogger(),
		"Computing Pareto front for the whole vivarium");
	ParetoFrontHOF::Handle lParetoFrontViva = new ParetoFrontHOF;
	for(unsigned int j = 0; j < ioContext.getVivarium().size(); ++j) {
		ioContext.setDemeIndex(j);
		ioContext.setDemeHandle(ioContext.getVivarium()[j]);
		lParetoFrontViva->updateWithDeme(1, *ioContext.getVivarium()[j], ioContext);
	}
	ioContext.getVivarium().removeMember("HallOfFame");
	ioContext.getVivarium().addMember(lParetoFrontViva);

	ioContext.setDemeIndex(lOldDemeIndex);
	ioContext.setDemeHandle(lOldDemeHandle);
	Beagle_StackTraceEndM();
}
