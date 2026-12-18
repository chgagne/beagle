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
 *  \file   Beagle/EMO/FitnessMultiObj.cpp
 *  \brief  Source code of class FitnessMultiObj.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EMO.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a fitness of \p inSize objectives, all set to \p inValue.
 *  \param inSize Number of objectives.
 *  \param inValue Initial value of every objective.
 *
 *  The fitness is valid if \p inSize is not 0, invalid otherwise (the default:
 *  an empty, invalid fitness, as allocated by the factory before reading).
 */
EMO::FitnessMultiObj::FitnessMultiObj(unsigned int inSize, double inValue) :
	Fitness(inSize != 0),
	std::vector<double>(inSize, inValue)
{ }


/*!
 *  \brief Constructs a valid fitness from a vector of objective values.
 *  \param inFitness Objective values, copied.
 */
EMO::FitnessMultiObj::FitnessMultiObj(const std::vector<double>& inFitness) :
	Fitness(true),
	std::vector<double>(inFitness)
{ }


/*!
 *  \brief Copies another FitnessMultiObj into this one.
 *  \param inOriginal Fitness to copy; must be a FitnessMultiObj (or a subclass).
 *  \param ioSystem Evolutionary system; not used.
 *
 *  Copies the objectives and the validity flag.
 */
void EMO::FitnessMultiObj::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObj& lOriginal = castObjectT<const FitnessMultiObj&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the Euclidean distance between two fitnesses in objective space.
 *  \param inRightFitness Other fitness; must be a FitnessMultiObj (or a subclass).
 *  \return \f$\sqrt{\sum_i (a_i - b_i)^2}\f$ over all the objectives, on the raw
 *    values.
 *  \throw Beagle::RunTimeException If either fitness is invalid, or if they do
 *    not have the same number of objectives.
 *
 *  Used by Beagle::EMO::NPGA2Op for its niche counts.
 */
double EMO::FitnessMultiObj::getDistance(const Fitness& inRightFitness) const
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObj& lRightFitness = castObjectT<const FitnessMultiObj&>(inRightFitness);
	if((isValid() == false) || (lRightFitness.isValid() == false)) {
		throw Beagle_RunTimeExceptionM("Can't compute distance between invalid fitnesses!");
	}
	if(size() != lRightFitness.size()) {
		std::ostringstream lOSS;
		lOSS << "Can't compute the distance between two multi-objective fitnesses ";
		lOSS << "that have a different number of objectives (" << size() << " vs ";
		lOSS << lRightFitness.size() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	double lSumSquare = 0.;
	for(unsigned int i = 0; i < size(); ++i) {
		const double lDiff = (*this)[i] - lRightFitness[i];
		lSumSquare += lDiff * lDiff;
	}
	return std::sqrt(lSumSquare);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Returns the number of objectives, that is the size of the vector.
 *  \return Number of objectives.
 *  \throw  Beagle::RunTimeException If the fitness is invalid.
 */
unsigned int EMO::FitnessMultiObj::getNumberOfObjectives() const
{
	Beagle_StackTraceBeginM();
	if(isValid() == false) {
		throw Beagle_RunTimeExceptionM("Can't return number of objective of an invalid fitness!");
	}
	return size();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Returns the value of one objective.
 *  \param  inObjIndex Index of the objective, from 0.
 *  \return Value of the objective.
 *  \throw  Beagle::RunTimeException If the fitness is invalid, or if
 *    \p inObjIndex is not less than the number of objectives.
 */
double EMO::FitnessMultiObj::getObjective(unsigned int inObjIndex) const
{
	Beagle_StackTraceBeginM();
	if(isValid() == false) {
		throw Beagle_RunTimeExceptionM("Can't return an objective value of an invalid fitness!");
	}
	if(inObjIndex >= size()) {
		std::ostringstream lOSS;
		lOSS << "Objective index given (" << inObjIndex;
		lOSS << ") exceed the number of objectives of the fitness (";
		lOSS << size() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return (*this)[inObjIndex];
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the fitness.
 *  \return `FitnessMultiObj`, the value of the XML attribute `type`.
 */
const std::string& EMO::FitnessMultiObj::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("FitnessMultiObj");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this fitness is Pareto-dominated by another, all
 *    objectives being maximized.
 *  \param inRightFitness Fitness that may dominate this one; must be a
 *    FitnessMultiObj (or a subclass).
 *  \return True if every objective of \p inRightFitness is greater than or equal
 *    to the same objective of this fitness, and at least one is strictly greater.
 *    False if either fitness is invalid.
 *
 *  Stops at the first objective where this fitness is greater. The number of
 *  objectives is checked by an assertion in Debug builds only.
 */
bool EMO::FitnessMultiObj::isDominated(const Fitness& inRightFitness) const
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObj& lRightFitness = castObjectT<const FitnessMultiObj&>(inRightFitness);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	Beagle_AssertM(size() == lRightFitness.size());
	bool lNotEqual = false;
	for(unsigned int i = 0; i < size(); ++i) {
		if((*this)[i] > lRightFitness[i])
			return false;
		else if((*this)[i] < lRightFitness[i])
			lNotEqual = true;
	}
	return lNotEqual;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two fitnesses have the same objective values.
 *  \param inRightObj Other fitness; must be a FitnessMultiObj (or a subclass).
 *  \return True if both are valid with equal objectives (compared with `==`), or
 *    both are invalid; false otherwise.
 */
bool EMO::FitnessMultiObj::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObj& lRightFitness = castObjectT<const FitnessMultiObj&>(inRightObj);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return true;
	Beagle_AssertM(size() == lRightFitness.size());
	for(unsigned int i = 0; i < size(); ++i) {
		if((*this)[i] != lRightFitness[i]) return false;
	}
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Compares two fitnesses lexicographically, first objective first.
 *  \param inRightObj Other fitness; must be a FitnessMultiObj (or a subclass).
 *  \return True if, at the first objective where they differ, this fitness has
 *    the smaller value. False if they are equal, or if either is invalid.
 *
 *  A total order for sorting, unrelated to dominance (see the class
 *  description).
 */
bool EMO::FitnessMultiObj::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FitnessMultiObj& lRightFitness = castObjectT<const FitnessMultiObj&>(inRightObj);
	if(isValid() != lRightFitness.isValid()) return false;
	if((isValid() == false) && (lRightFitness.isValid() == false)) return false;
	Beagle_AssertM(size() == lRightFitness.size());
	for(unsigned int i = 0; i < size(); ++i) {
		if((*this)[i] < lRightFitness[i])
			return true;
		else if((*this)[i] > lRightFitness[i])
			return false;
	}
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the fitness from a `<Fitness>` element.
 *  \param inIter The `<Fitness>` element.
 *  \throw Beagle::IOException If \p inIter is not a `Fitness` element, if
 *    `valid` is neither empty, `yes` nor `no`, or, for a valid fitness, if its
 *    `type` attribute is present and differs from getType() or if an `Obj`
 *    element does not hold a value.
 *
 *  With `valid` absent or `yes`, the objectives are replaced by the values of
 *  the `Obj` children, in order (other children are ignored), and the fitness
 *  becomes valid, even with no `Obj` child. With `valid="no"`, the objectives are
 *  cleared and the fitness becomes invalid. The `size` attribute is not read.
 */
void EMO::FitnessMultiObj::read(Beagle::XML::ConstIterator inIter)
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

		// Read objective values
		clear();
		for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
			if((lChild->getType() != Beagle::XML::eData) || (lChild->getValue() != "Obj")) continue;
			Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
			if(!lChild2) throw Beagle_IOExceptionNodeM(*lChild, "needed a double value in the <Obj> tag!");
			if(lChild2->getType() != Beagle::XML::eString)
				throw Beagle_IOExceptionNodeM(*lChild2, "needed a double value in the <Obj> tag!");
			push_back(str2dbl(lChild2->getValue()));
		}
		setValid();

	} else if(lValid == "no") {
		clear();
		setInvalid();
	} else {
		throw Beagle_IOExceptionNodeM(*inIter, "bad fitness validity value!");
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the objectives inside the `<Fitness>` element.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether the output is indented; not used.
 *
 *  Adds the attribute `size` (number of objectives) and one `Obj` element per
 *  objective, written with 17 significant digits so that it reads back exactly.
 *  Called by Beagle::Fitness::write() for a valid fitness only.
 */
void EMO::FitnessMultiObj::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	for(unsigned int i = 0; i < size(); ++i) {
		ioStreamer.openTag("Obj", false);
		ioStreamer.insertStringContent(dbl2str((*this)[i], std::numeric_limits<double>::max_digits10));
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
