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
 *  \file   Beagle/EC/FitnessSimple.cpp
 *  \brief  Source code of class FitnessSimple.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <cmath>
#include <cfloat>
#include <algorithm>

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs an invalid fitness of value \c -DBL_MAX.
 */
FitnessSimple::FitnessSimple() :
	Beagle::Fitness(false),
	mValue(-DBL_MAX)
{ }


/*!
 *  \brief Constructs a valid fitness.
 *  \param inValue Value of the fitness; a value that is not finite is replaced by
 *    \c -DBL_MAX.
 */
FitnessSimple::FitnessSimple(double inValue) :
	Beagle::Fitness(true),
	mValue(isFinite(inValue) ? inValue : -DBL_MAX)
{ }


/*!
 *  \brief Copies the value and validity of another fitness.
 *  \param inOriginal Fitness to copy; must be a FitnessSimple or a subclass.
 *  \param ioSystem Evolutionary system (unused).
 */
void FitnessSimple::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const FitnessSimple& lOriginal = castObjectT<const FitnessSimple&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Returns the distance between two fitness values.
 *  \param  inRightFitness Other fitness; must be a FitnessSimple or a subclass.
 *  \return Absolute difference of the two values.
 *  \throw  Beagle::RunTimeException If one of the fitnesses is invalid.
 */
double FitnessSimple::getDistance(const Fitness& inRightFitness) const
{
	Beagle_StackTraceBeginM();
	const FitnessSimple& lRightFitness = castObjectT<const FitnessSimple&>(inRightFitness);
	if((isValid() == false) || (lRightFitness.isValid() == false)) {
		std::ostringstream lOSS;
		lOSS << "Can't return the distance between two simple fitness values as one or both ";
		lOSS << "are invalid!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return std::fabs(mValue - lRightFitness.mValue);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Returns the number of objectives.
 *  \return 1: a simple fitness has a single objective.
 */
unsigned int FitnessSimple::getNumberOfObjectives() const
{
	Beagle_StackTraceBeginM();
	return 1;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Returns the value of the single objective.
 *  \param  inObjIndex Objective index; must be 0.
 *  \return The fitness value.
 *  \throw  Beagle::RunTimeException If \p inObjIndex is not 0 or the fitness is invalid.
 */
double FitnessSimple::getObjective(unsigned int inObjIndex) const
{
	Beagle_StackTraceBeginM();
	if(inObjIndex != 0) {
		std::ostringstream lOSS;
		lOSS << "The objective index value given (" << inObjIndex << ") is invalid, ";
		lOSS << "a simple fitness is made of one objective, so the index should be equal to 0!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	if(isValid() == false) {
		std::ostringstream lOSS;
		lOSS << "Can't return the value of the objective as the single fitness is invalid!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the fitness, written in the `type` XML attribute.
 *  \return `FitnessSimple`.
 */
const std::string& FitnessSimple::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("FitnessSimple");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this fitness is dominated by another, that is worse with one objective.
 *  \param inRightFitness Other fitness; must be a FitnessSimple or a subclass.
 *  \return True if both are valid and this value is smaller, false otherwise. Same as isLess().
 */
bool FitnessSimple::isDominated(const Fitness& inRightFitness) const
{
	Beagle_StackTraceBeginM();
	const FitnessSimple& lRightFitness = castObjectT<const FitnessSimple&>(inRightFitness);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	return mValue < lRightFitness.mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two fitnesses are equal.
 *  \param inRightObj Other fitness; must be a FitnessSimple or a subclass.
 *  \return True if both are invalid, or both are valid with equal values; false
 *    otherwise.
 */
bool FitnessSimple::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FitnessSimple& lRightFitness = castObjectT<const FitnessSimple&>(inRightObj);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return true;
	return mValue == lRightFitness.mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this fitness is worse than another.
 *  \param inRightObj Other fitness; must be a FitnessSimple or a subclass.
 *  \return True if both are valid and this value is smaller, false otherwise (in
 *    particular when one of them is invalid).
 */
bool FitnessSimple::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FitnessSimple& lRightFitness = castObjectT<const FitnessSimple&>(inRightObj);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	return mValue < lRightFitness.mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads a fitness from its `<Fitness>` element.
 *  \param inIter XML iterator on the `<Fitness>` element.
 *  \throw Beagle::IOException If the element is not `<Fitness>`, its `type` is
 *    another fitness type, a valid fitness has no value, or `valid` is neither
 *    `yes` nor `no`.
 *
 *  With `valid="yes"` or no `valid` attribute, reads the value and marks the
 *  fitness valid; with `valid="no"`, marks it invalid and keeps the current value.
 *  See the class description for the format.
 */
void FitnessSimple::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Fitness"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Fitness> expected!");

	const std::string& lValid = inIter->getAttribute("valid");
	if(lValid.empty() || (lValid == "yes")) {

		// Check type of fitness read
		const std::string& lType = inIter->getAttribute("type");
		if((lType.empty() == false) && (lType != getType())) {
			std::ostringstream lOSS;
			lOSS << "type given '" << lType << "' mismatch type of the fitness '";
			lOSS << getType() << "'!";
			throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
		}

		// Read value
		Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
		if(!lChild) throw Beagle_IOExceptionNodeM(*inIter, "no fitness value present!");
		if(lChild->getType() != Beagle::XML::eString)
			throw Beagle_IOExceptionNodeM(*inIter, "no fitness value present!");
		mValue = str2dbl(lChild->getValue());
		setValid();

	} else if(lValid == "no") {
		setInvalid();
	} else {
		throw Beagle_IOExceptionNodeM(*inIter, "bad fitness validity value!");
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the value and marks the fitness valid.
 *  \param inValue New value; a value that is not finite is replaced by \c -DBL_MAX.
 */
void FitnessSimple::setValue(double inValue)
{
	Beagle_StackTraceBeginM();
	if(isFinite(inValue))
		mValue = inValue;
	else
		mValue = -DBL_MAX;
	setValid();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the fitness value, the content of a valid `<Fitness>` element.
 *  \param ioStreamer XML streamer, positioned inside the `<Fitness>` element.
 *  \param inIndent Whether output is indented (unused).
 *
 *  The value is written with 17 significant digits, so that it reads back exactly.
 *  Beagle::Fitness::write() writes the element and its attributes, and calls this
 *  method only for a valid fitness.
 */
void FitnessSimple::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertStringContent(dbl2str(mValue, std::numeric_limits<double>::max_digits10));
	Beagle_StackTraceEndM();
}
