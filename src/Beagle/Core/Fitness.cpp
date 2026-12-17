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
 *  \file   Beagle/Core/Fitness.cpp
 *  \brief  Source code of class Fitness.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a fitness with a given validity.
 *  \param inValid Whether the fitness starts valid (false by default).
 */
Fitness::Fitness(bool inValid) :
	mValid(inValid)
{ }


/*!
 *  \brief  Returns the distance between two fitnesses in objective space.
 *  \param  inRightFitness Fitness to measure the distance to.
 *  \return Distance between the two fitnesses; never returns in this base class.
 *  \throw  Beagle::InternalException Always, unless a subclass overrides the
 *    method (Beagle::EMO::FitnessMultiObj does; used by Beagle::EMO::NPGA2Op for
 *    fitness sharing).
 */
double Fitness::getDistance(const Fitness& /*inRightFitness*/) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("getDistance", "Fitness", getType());
	return 0.;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the name of the fitness as a member of its individual.
 *  \return `Fitness`, also its XML tag.
 */
const std::string& Fitness::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("Fitness");
	return lName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Returns the number of objectives of the fitness.
 *  \return Number of objectives; never returns in this base class.
 *  \throw  Beagle::InternalException Always, unless a subclass overrides the
 *    method.
 */
unsigned int Fitness::getNumberOfObjectives() const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("getNumberOfObjectives", "Fitness", getType());
	return 0;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Returns the value of one objective.
 *  \param  inObjIndex Index of the objective, from 0.
 *  \return Value of the objective; never returns in this base class.
 *  \throw  Beagle::InternalException Always, unless a subclass overrides the
 *    method.
 */
double Fitness::getObjective(unsigned int /*inObjIndex*/) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("getObjective", "Fitness", getType());
	return 0.;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Tests whether this fitness is Pareto-dominated by another.
 *  \param  inRightFitness Fitness that may dominate this one.
 *  \return True if \p inRightFitness dominates this fitness; never returns in
 *    this base class.
 *  \throw  Beagle::InternalException Always, unless a subclass overrides the
 *    method.
 */
bool Fitness::isDominated(const Fitness& /*inRightFitness*/) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("isDominated", "Fitness", getType());
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the validity flag of a `<Fitness>` element.
 *  \param inIter The `<Fitness>` element.
 *  \throw Beagle::IOException If \p inIter is not an element named getName(),
 *    or if its `type` attribute is present and differs from getType().
 *
 *  The fitness becomes valid if the `valid` attribute is `yes`, invalid
 *  otherwise. The value is not read: subclasses override this method.
 */
void Fitness::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "expected to get tag '" << getName() << "' instead of tag '";
		lOSS << inIter->getValue() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	const std::string& lType = inIter->getAttribute("type");
	if((lType.empty() == false) && (lType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lType << "' mismatch type of the member '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	const std::string& lValid = inIter->getAttribute("valid");
	if(lValid == "yes")
		setValid();
	else
		setInvalid();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the fitness from its element; calls read().
 *  \param inIter The `<Fitness>` element.
 *  \param ioContext Evolutionary context; not used.
 */
void Fitness::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	read(inIter);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the fitness as a `<Fitness>` element.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Writes the `type` and `valid` attributes and, for a valid fitness only, the
 *  content given by writeContent() (format in the class description).
 */
void Fitness::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Fitness", inIndent);
	ioStreamer.insertAttribute("type", getType());
	if(isValid()) {
		ioStreamer.insertAttribute("valid", "yes");
		writeContent(ioStreamer, inIndent);
	} else {
		ioStreamer.insertAttribute("valid", "no");
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
