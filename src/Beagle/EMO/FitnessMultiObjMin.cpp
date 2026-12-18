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
 *  \file   Beagle/EMO/FitnessMultiObjMin.cpp
 *  \brief  Source code of class FitnessMultiObjMin.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EMO.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a fitness of \p inSize objectives, all set to \p inValue.
 *  \param inSize Number of objectives; the fitness is valid if it is not 0.
 *  \param inValue Initial value of every objective.
 */
EMO::FitnessMultiObjMin::FitnessMultiObjMin(unsigned int inSize, double inValue) :
	FitnessMultiObj(inSize, inValue)
{ }


/*!
 *  \brief Constructs a valid fitness from a vector of objective values.
 *  \param inFitness Objective values, copied.
 */
EMO::FitnessMultiObjMin::FitnessMultiObjMin(const std::vector<double>& inFitness) :
	FitnessMultiObj(inFitness)
{ }


/*!
 *  \brief Copies another FitnessMultiObjMin into this one.
 *  \param inOriginal Fitness to copy; must be a FitnessMultiObjMin.
 *  \param ioSystem Evolutionary system; not used.
 *
 *  Copies the objectives and the validity flag.
 */
void EMO::FitnessMultiObjMin::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObjMin& lOriginal = castObjectT<const FitnessMultiObjMin&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the fitness.
 *  \return `FitnessMultiObjMin`, the value of the XML attribute `type`.
 */
const std::string& EMO::FitnessMultiObjMin::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("FitnessMultiObjMin");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this fitness is Pareto-dominated by another, all
 *    objectives being minimized.
 *  \param inRightFitness Fitness that may dominate this one; must be a
 *    FitnessMultiObjMin.
 *  \return True if every objective of \p inRightFitness is less than or equal to
 *    the same objective of this fitness, and at least one is strictly less.
 *    False if either fitness is invalid.
 */
bool EMO::FitnessMultiObjMin::isDominated(const Fitness& inRightFitness) const
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObjMin& lRightFitness = castObjectT<const FitnessMultiObjMin&>(inRightFitness);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	Beagle_AssertM(size() == lRightFitness.size());
	bool lNotEqual = false;
	for(unsigned int i = 0; i < size(); ++i) {
		if((*this)[i] < lRightFitness[i])
			return false;
		else if((*this)[i] > lRightFitness[i])
			lNotEqual = true;
	}
	return lNotEqual;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Compares two fitnesses lexicographically, first objective first, a
 *    smaller value being better.
 *  \param inRightObj Other fitness; must be a FitnessMultiObjMin.
 *  \return True if, at the first objective where they differ, this fitness has
 *    the larger value. False if they are equal, or if either is invalid.
 */
bool EMO::FitnessMultiObjMin::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObjMin& lRightFitness = castObjectT<const FitnessMultiObjMin&>(inRightObj);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	Beagle_AssertM(size() == lRightFitness.size());
	for(unsigned int i = 0; i < size(); ++i) {
		if((*this)[i] > lRightFitness[i])
			return true;
		else if((*this)[i] < lRightFitness[i])
			return false;
	}
	return false;
	Beagle_StackTraceEndM();
}
