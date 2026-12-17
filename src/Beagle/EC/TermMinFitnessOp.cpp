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
 *  \file   Beagle/EC/TermMinFitnessOp.cpp
 *  \brief  Source code of class TermMinFitnessOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs the minimum fitness criterion.
 *  \param inMinFitness Default target, the default value of `ec.term.minfitness`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
TermMinFitnessOp::TermMinFitnessOp(float inMinFitness, std::string inName) :
	Beagle::EC::TerminationOp(inName),
	mMinFitnessDefault(inMinFitness)
{ }


/*!
 *  \brief Registers `ec.term.minfitness` (Float, default the target given to the
 *    constructor or by the attribute `fitness`).
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Takes the existing entry if the key is already registered.
 */
void TermMinFitnessOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle::EC::TerminationOp::registerParams(ioSystem);

	Register::Description lDescription(
		"Min fitness term criterion",
		"Float",
		dbl2str(mMinFitnessDefault),
		"Minimal fitness value to reach before stopping evolution.");
	mMinFitness = castHandleT<Float>(
		ioSystem.getRegister().insertEntry("ec.term.minfitness", new Float(mMinFitnessDefault), lDescription));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element and its optional attribute `fitness`.
 *  \param inIter Iterator on the operator's XML element.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the element is not a tag named after the operator.
 *
 *  A non-empty `fitness` attribute becomes the default target and, if this
 *  operator has already registered `ec.term.minfitness`, its value; see the class
 *  description.
 */
void TermMinFitnessOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lFitnessStr = inIter->getAttribute("fitness");
	if(lFitnessStr.empty() == false) {
		mMinFitnessDefault = str2dbl(lFitnessStr);
		if(mMinFitness != NULL) mMinFitness->getWrappedValue() = mMinFitnessDefault;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether an individual of the deme has reached the target.
 *  \param inDeme Deme whose individuals are tested; their fitness must be a
 *    Beagle::EC::FitnessSimple (an individual with no fitness is skipped).
 *  \param ioContext Evolution context; marked successful when the target is
 *    reached.
 *  \return True if a valid fitness value of the deme is at most the target.
 *  \throw Beagle::RunTimeException If a fitness is not a Beagle::EC::FitnessSimple.
 */
bool TermMinFitnessOp::terminate(const Deme& inDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	for(unsigned int i = 0; i < inDeme.size(); ++i) {
		const Fitness::Handle& lAnyFitness = inDeme[i]->getFitness();
		if(lAnyFitness == NULL) continue;
		const FitnessSimple* lFitness = dynamic_cast<const FitnessSimple*>(lAnyFitness.getPointer());
		if(lFitness == NULL) {
			throw Beagle_RunTimeExceptionM(std::string("TermMinFitnessOp needs fitnesses of type FitnessSimple ") +
			                               "or a subclass, but the " + uint2ordinal(i + 1) +
			                               " individual has a fitness of type " + lAnyFitness->getType() + ".");
		}
		if(lFitness->isValid() && lFitness->getValue() <= mMinFitness->getWrappedValue()) {
			Beagle_LogInfoM(
				ioContext.getSystem().getLogger(),
				std::string("Minimum fitness value (") +
					dbl2str(mMinFitness->getWrappedValue()) +
					std::string(") termination criterion reached by the ") +
					uint2ordinal(i + 1) + std::string(" individual (") +
					dbl2str(lFitness->getValue()) + std::string(")"));
			ioContext.setTerminationSuccessful();
			return true;
		}
	}

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Minimum fitness value (") +
			dbl2str(mMinFitness->getWrappedValue()) +
			std::string(") termination criterion not reached "));
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's element with its attribute `fitness`.
 *  \param ioStreamer XML streamer the element is written into.
 *  \param inIndent Whether the output is indented.
 *
 *  The attribute holds the current value of `ec.term.minfitness`, or the default
 *  target before registerParams() has run, with the digits needed to read back
 *  the same float.
 */
void TermMinFitnessOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	if(mMinFitness != NULL)
		ioStreamer.insertAttribute("fitness", dbl2str(mMinFitness->getWrappedValue(), std::numeric_limits<float>::max_digits10));
	else
		ioStreamer.insertAttribute("fitness", dbl2str(mMinFitnessDefault, std::numeric_limits<float>::max_digits10));
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
