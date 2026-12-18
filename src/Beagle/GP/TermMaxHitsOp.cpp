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
 *  \file   Beagle/GP/TermMaxHitsOp.cpp
 *  \brief  Implementation of the class TermMaxHitsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <cmath>

using namespace Beagle;


/*!
 *  \brief Constructs the termination operator.
 *  \param inMaxHits Default value of `gp.term.maxhits`, the number of hits that stops
 *    the run; 0 disables the criterion.
 *  \param inName Name of the operator.
 */
GP::TermMaxHitsOp::TermMaxHitsOp(unsigned int inMaxHits, std::string inName) :
	EC::TerminationOp(inName),
	mMaxHits(NULL),
	mMaxHitsDefault(inMaxHits)
{ }


/*!
 *  \brief Registers `gp.term.maxhits` and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  The default value is the constructor's value, or the XML attribute `hits` if it
 *  was read first. If the key is already registered, the existing entry is used.
 */
void GP::TermMaxHitsOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	TerminationOp::registerParams(ioSystem);
	std::ostringstream lOSS;
	lOSS << "Number of hits required in an individual ";
	lOSS << "in order for the evolution process to terminate. ";
	lOSS << "If 0, termination criteria is ignored.";
	Register::Description lDescription(
		"Max hits term criterion",
		"UInt",
		uint2str(mMaxHitsDefault),
		lOSS.str());
	mMaxHits = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("gp.term.maxhits", new UInt(mMaxHitsDefault), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element and its optional attribute `hits`.
 *  \param inIter Element of the operator.
 *  \param ioSystem Unused.
 *  \throw Beagle::IOException If the element's tag is not the operator's name.
 *
 *  A non-empty `hits` becomes the default of `gp.term.maxhits`, and its value if the
 *  key is already registered (see the class description).
 */
void GP::TermMaxHitsOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lHitsStr = inIter->getAttribute("hits");
	if(lHitsStr.empty() == false) {
		mMaxHitsDefault = str2uint(lHitsStr);
		if(mMaxHits != NULL) mMaxHits->getWrappedValue() = mMaxHitsDefault;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether an individual of the deme has at least `gp.term.maxhits` hits.
 *  \param inDeme Deme being processed.
 *  \param ioContext Evolutionary context; marked successful when the target is reached.
 *  \return True if `gp.term.maxhits` is not 0 and an individual reaches it; false
 *    otherwise.
 *  \throw Beagle::RunTimeException If an individual's fitness is not a
 *    Beagle::GP::FitnessKoza (or is NULL), when the criterion is enabled.
 *
 *  Individuals are tested in order, and the first one that reaches the target ends
 *  the test; an individual after it is not checked for its fitness class.
 */
bool GP::TermMaxHitsOp::terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mMaxHits->getWrappedValue() == 0) return false;
	for(unsigned int i = 0; i < inDeme.size(); i++) {
		if(dynamic_cast<const GP::FitnessKoza*>(inDeme[i]->getFitness().getPointer()) == NULL) {
			throw Beagle_RunTimeExceptionM(
				std::string("The ") + uint2ordinal(i + 1) +
				std::string(" individual of the deme has no Koza fitness (GP::FitnessKoza), which ") +
				getName() + std::string(" needs to read the number of hits!"));
		}
		const GP::FitnessKoza::Handle lFitness =
			castHandleT<const GP::FitnessKoza>(inDeme[i]->getFitness());
		if(mMaxHits->getWrappedValue() <= lFitness->getHits()) {
			Beagle_LogInfoM(
				ioContext.getSystem().getLogger(),
				std::string("Maximum number of hits (") +
					uint2str(mMaxHits->getWrappedValue()) +
					std::string(") termination criterion reached"));
			Beagle_LogInfoM(
				ioContext.getSystem().getLogger(),
				std::string("The ") + uint2ordinal(i + 1) +
					std::string(" individual of the deme has ") +
					uint2str(lFitness->getHits()) + std::string(" hits"));
			ioContext.setTerminationSuccessful();
			return true;
		}
	}
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Maximum number of hits (") +
			uint2str(mMaxHits->getWrappedValue()) +
			std::string(") termination criterion not reached"));
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's element with the attribute `hits`.
 *  \param ioStreamer XML streamer in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 *
 *  `hits` is the current value of `gp.term.maxhits`, or the default before
 *  registerParams().
 */
void GP::TermMaxHitsOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	if(mMaxHits != NULL)
		ioStreamer.insertAttribute("hits", uint2str(mMaxHits->getWrappedValue()));
	else
		ioStreamer.insertAttribute("hits", uint2str(mMaxHitsDefault));
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
