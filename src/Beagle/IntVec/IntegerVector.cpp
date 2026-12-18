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
 *  \file   Beagle/IntVec/IntegerVector.cpp
 *  \brief  Source code of class IntVec::IntegerVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs an integer vector of \p inSize copies of \p inModel.
 *  \param inSize Number of elements.
 *  \param inModel Value of every element.
 */
IntVec::IntegerVector::IntegerVector(unsigned int inSize, int inModel) :
	std::vector<int>(inSize, inModel)
{ }


/*!
 *  \brief Copies the values of another integer vector into this one.
 *  \param inOriginal Integer vector to copy; must be a Beagle::IntVec::IntegerVector.
 *  \param ioSystem Evolutionary system; not used.
 */
void IntVec::IntegerVector::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const IntVec::IntegerVector& lOriginal = castObjectT<const IntVec::IntegerVector&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the number of elements of the vector.
 *  \return Number of elements.
 */
unsigned int IntVec::IntegerVector::getSize() const
{
	Beagle_StackTraceBeginM();
	return size();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the genotype, `IntVec-IntegerVector`.
 *  \return The type name, written in the `type` attribute of the XML element.
 */
const std::string& IntVec::IntegerVector::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("IntVec-IntegerVector");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges the values at two positions.
 *  \param inI Index of the first position.
 *  \param inJ Index of the second position.
 *
 *  The indices are checked against the size by assertions, in Debug builds only.
 */
void IntVec::IntegerVector::swap(unsigned int inI, unsigned int inJ)
{
	Beagle_StackTraceBeginM();
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inI), static_cast<long>(size()) - 1);
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inJ), static_cast<long>(size()) - 1);
	std::swap((*this)[inI], (*this)[inJ]);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two integer vectors hold the same values.
 *  \param inRightObj Integer vector compared with this one.
 *  \return True if both vectors have the same size and the same values in order.
 */
bool IntVec::IntegerVector::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const IntVec::IntegerVector& lRightVector = castObjectT<const IntVec::IntegerVector&>(inRightObj);
	if(size() != lRightVector.size()) return false;
	const std::vector<int>& lLeft = *this;
	const std::vector<int>& lRight = lRightVector;
	return (lLeft == lRight);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this vector comes before another in lexicographic order.
 *  \param inRightObj Integer vector compared with this one.
 *  \return True if both vectors have the same size and this one is
 *    lexicographically smaller; false otherwise, in particular when the sizes
 *    differ.
 */
bool IntVec::IntegerVector::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const IntVec::IntegerVector& lRightVector = castObjectT<const IntVec::IntegerVector&>(inRightObj);
	if(size() != lRightVector.size()) return false;
	const std::vector<int>& lLeft = *this;
	const std::vector<int>& lRight = lRightVector;
	return (lLeft < lRight);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the vector from a `Genotype` XML element.
 *  \param inIter XML element to read, `<Genotype>`.
 *  \param ioContext Evolutionary context; not used.
 *  \throw Beagle::IOException If the element is not `<Genotype>`, if its `type`
 *    attribute is present and is neither getType() nor `GA-IntegerVector`, if
 *    its first child is not text, or if the text is malformed.
 *
 *  Replaces the values by those of the text content (see the class
 *  description). Each value is read as an `int`; values are separated by
 *  whitespace or by one character that cannot be part of a number (`;` when
 *  written), with optional whitespace around it. An element with no content,
 *  or with whitespace only, gives an empty vector. Since 4.0 malformed text
 *  throws: before, a value that could not be parsed was stored as 0 and ended
 *  the reading (`1;x;3` gave 1, 0), and a separator at the end added `INT_MAX`
 *  (`1;2;` gave 1, 2, `INT_MAX`).
 */
void IntVec::IntegerVector::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Genotype")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Genotype> expected!");
	}
	std::string lGenotypeType = inIter->getAttribute("type");
	if((lGenotypeType.empty() == false) && (lGenotypeType != getType()) && (lGenotypeType != "GA-IntegerVector")) {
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
		throw Beagle_IOExceptionNodeM(*lChild, "expected content for the integer vector!");

	clear();
	std::istringstream lISS(lChild->getValue());
	lISS >> std::ws;
	while(lISS.peek() != std::char_traits<char>::eof()) {
		int lValue = 0;
		lISS >> lValue;
		if(lISS.fail()) throw Beagle_IOExceptionNodeM(*lChild, "integer value expected!");
		push_back(lValue);
		// A separator is whitespace, or one character that cannot be part of a
		// number, with optional whitespace around it; none after the last value.
		const bool lSpace = std::isspace(lISS.peek()) != 0;
		lISS >> std::ws;
		const int lNext = lISS.peek();
		if(lNext == std::char_traits<char>::eof()) break;
		if(std::isalnum(lNext) || (lNext == '.') || (lNext == '+') || (lNext == '-')) {
			if(lSpace) continue;
			throw Beagle_IOExceptionNodeM(*lChild, "malformed integer value!");
		}
		lISS.get();
		lISS >> std::ws;
		if(lISS.peek() == std::char_traits<char>::eof())
			throw Beagle_IOExceptionNodeM(*lChild, "integer value expected after the separator!");
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the size attribute and the values of the vector.
 *  \param ioStreamer XML streamer to write into, inside the `Genotype` element
 *    opened by Beagle::Genotype::write().
 *  \param inIndent Whether output should be indented; not used.
 *
 *  Writes the attribute `size` and the values separated by semicolons; an empty
 *  vector gets no content.
 */
void IntVec::IntegerVector::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	std::ostringstream lOSS;
	for(unsigned int i = 0; i < size(); ++i) {
		lOSS << (*this)[i];
		if(i != (size() - 1)) lOSS << ';';
	}
	ioStreamer.insertStringContent(lOSS.str());
	Beagle_StackTraceEndM();
}
