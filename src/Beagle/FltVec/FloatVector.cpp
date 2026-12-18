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
 *  \file   Beagle/FltVec/FloatVector.cpp
 *  \brief  Source code of class FltVec::FloatVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/FltVec.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <cfloat>
#include <float.h>    // To get FLT_MAX on Borland C++ Builder

using namespace Beagle;


/*!
 *  \brief Constructs a vector of \p inSize values, all equal to \p inModel.
 *  \param inSize Number of values.
 *  \param inModel Value of every element.
 */
FltVec::FloatVector::FloatVector(unsigned int inSize, double inModel) :
	std::vector<double>(inSize, inModel)
{ }


/*!
 *  \brief Copies the values of another float vector into this one.
 *  \param inOriginal Vector to copy; must be a Beagle::FltVec::FloatVector.
 *  \param ioSystem Evolutionary system (unused).
 */
void FltVec::FloatVector::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const FltVec::FloatVector& lOriginal = castObjectT<const FltVec::FloatVector&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the number of values.
 *  \return Length of the vector.
 */
unsigned int FltVec::FloatVector::getSize() const
{
	Beagle_StackTraceBeginM();
	return size();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the genotype, `FltVec-FloatVector`.
 *  \return The type name, written in the `type` attribute of the XML element.
 */
const std::string& FltVec::FloatVector::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("FltVec-FloatVector");
	return lType;
	Beagle_StackTraceEndM()
}


/*!
 *  \brief Exchanges the values at two positions.
 *  \param inI Index of the first value; must be smaller than the length (checked
 *    in Debug builds).
 *  \param inJ Index of the second value; same condition.
 */
void FltVec::FloatVector::swap(unsigned int inI, unsigned int inJ)
{
	Beagle_StackTraceBeginM();
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inI), static_cast<long>(size()) - 1);
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inJ), static_cast<long>(size()) - 1);
	std::swap((*this)[inI], (*this)[inJ]);
	Beagle_StackTraceEndM()
}


/*!
 *  \brief Tests whether two float vectors are equal.
 *  \param inRightObj Vector to compare with; must be a Beagle::FltVec::FloatVector.
 *  \return True if both vectors have the same length and equal values.
 */
bool FltVec::FloatVector::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FltVec::FloatVector& lRightVector = castObjectT<const FltVec::FloatVector&>(inRightObj);
	if(size() != lRightVector.size()) return false;
	const std::vector<double>& lLeft = *this;
	const std::vector<double>& lRight = lRightVector;
	return (lLeft == lRight);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this float vector comes before another one.
 *  \param inRightObj Vector to compare with; must be a Beagle::FltVec::FloatVector.
 *  \return True if both vectors have the same length and this one is
 *    lexicographically smaller; false for vectors of different lengths.
 */
bool FltVec::FloatVector::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const FltVec::FloatVector& lRightVector = castObjectT<const FltVec::FloatVector&>(inRightObj);
	if(size() != lRightVector.size()) return false;
	const std::vector<double>& lLeft = *this;
	const std::vector<double>& lRight = lRightVector;
	return (lLeft < lRight);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the vector from a `Genotype` XML element.
 *  \param inIter XML node of the `Genotype` element.
 *  \param ioContext Evolutionary context (unused).
 *  \throw Beagle::IOException If the node is not a `Genotype` element, if its
 *    `type` attribute is present and is neither getType() nor `GA-FloatVector`,
 *    if its content is not text, or if the text is malformed.
 *
 *  The previous values are discarded. The text is read as a sequence of numbers
 *  separated by whitespace or by one character that cannot be part of a number
 *  (`;` when written by writeContent()), with optional whitespace around it;
 *  the `size` attribute is not used. An element without content, or with
 *  whitespace only, gives an empty vector. Malformed text throws (see the class
 *  description).
 */
void FltVec::FloatVector::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Genotype")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Genotype> expected!");
	}
	std::string lGenotypeType = inIter->getAttribute("type");
	if((lGenotypeType.empty() == false) && (lGenotypeType != getType()) && (lGenotypeType != "GA-FloatVector")) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lGenotypeType << "' mismatch type of the genotype '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
	if(!lChild) {   // An empty genotype is written with no content.
		clear();
		return;
	}
	if(lChild->getType() != Beagle::XML::eString)
		throw Beagle_IOExceptionNodeM(*lChild, "expected content for the float vector!");

	clear();
	std::istringstream lISS(lChild->getValue());
	lISS >> std::ws;
	while(lISS.peek() != std::char_traits<char>::eof()) {
		double lValue = 0;
		lISS >> lValue;
		if(lISS.fail()) throw Beagle_IOExceptionNodeM(*lChild, "float value expected!");
		push_back(lValue);
		// A separator is whitespace, or one character that cannot be part of a
		// number, with optional whitespace around it; none after the last value.
		const bool lSpace = std::isspace(lISS.peek()) != 0;
		lISS >> std::ws;
		const int lNext = lISS.peek();
		if(lNext == std::char_traits<char>::eof()) break;
		if(std::isalnum(lNext) || (lNext == '.') || (lNext == '+') || (lNext == '-')) {
			if(lSpace) continue;
			throw Beagle_IOExceptionNodeM(*lChild, "malformed float value!");
		}
		lISS.get();
		lISS >> std::ws;
		if(lISS.peek() == std::char_traits<char>::eof())
			throw Beagle_IOExceptionNodeM(*lChild, "float value expected after the separator!");
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `size` attribute and the values of the vector.
 *  \param ioStreamer XML streamer, positioned in the open `Genotype` element.
 *  \param inIndent Whether output should be indented (unused: the values are one
 *    text node).
 *
 *  Called by Beagle::Genotype::write(), which opens the element and writes its
 *  `type` attribute. The values are separated by `;` and written with 17
 *  significant digits, so that they read back exactly.
 */
void FltVec::FloatVector::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	std::ostringstream lOSS;
	lOSS.precision(std::numeric_limits<double>::max_digits10);
	for(unsigned int i = 0; i < size(); ++i) {
		lOSS << (*this)[i];
		if(i != (size() - 1)) lOSS << ';';
	}
	ioStreamer.insertStringContent(lOSS.str());
	Beagle_StackTraceEndM();
}
