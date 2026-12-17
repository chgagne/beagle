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
 *  \file   Beagle/EC/FitnessSimpleMin.cpp
 *  \brief  Source code of class FitnessSimpleMin.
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
 *  \brief Constructs a valid fitness.
 *  \param inFitness Value of the fitness; a value that is not finite is replaced
 *    by \c DBL_MAX.
 */
FitnessSimpleMin::FitnessSimpleMin(double inFitness)
{
	Beagle_StackTraceBeginM();
	setValue(inFitness);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Copies the value and validity of another fitness.
 *  \param inOriginal Fitness to copy; must be a FitnessSimpleMin.
 *  \param ioSystem Evolutionary system (unused).
 */
void FitnessSimpleMin::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const FitnessSimpleMin& lOriginal = castObjectT<const FitnessSimpleMin&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the fitness, written in the `type` XML attribute.
 *  \return `FitnessSimpleMin`.
 */
const std::string& FitnessSimpleMin::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("FitnessSimpleMin");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this fitness is dominated by another, that is worse with one objective.
 *  \param inRightFitness Other fitness; must be a FitnessSimpleMin.
 *  \return True if both are valid and this value is larger, false otherwise. Same as isLess().
 */
bool FitnessSimpleMin::isDominated(const Fitness& inRightFitness) const
{
	Beagle_StackTraceBeginM();
	const FitnessSimpleMin& lRightFitness = castObjectT<const FitnessSimpleMin&>(inRightFitness);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	return mValue > lRightFitness.mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this fitness is worse than another, that is larger.
 *  \param inRightObj Other fitness; must be a FitnessSimpleMin.
 *  \return True if both are valid and this value is larger than the other, false
 *    otherwise (in particular when one of them is invalid).
 *
 *  This is the reverse of Beagle::EC::FitnessSimple::isLess(): in a minimization
 *  problem, smaller values are better.
 */
bool FitnessSimpleMin::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FitnessSimpleMin& lRightFitness = castObjectT<const FitnessSimpleMin&>(inRightObj);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	return mValue > lRightFitness.mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the value and marks the fitness valid.
 *  \param inValue New value; a value that is not finite is replaced by \c DBL_MAX.
 */
void FitnessSimpleMin::setValue(double inValue)
{
	Beagle_StackTraceBeginM();
	if(isFinite(inValue))
		mValue = inValue;
	else
		mValue = DBL_MAX;
	setValid();
	Beagle_StackTraceEndM();
}
