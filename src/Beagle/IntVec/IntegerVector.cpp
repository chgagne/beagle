/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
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
 *    attribute is present and is neither getType() nor `GA-IntegerVector`, or
 *    if its first child is not text.
 *
 *  Replaces the values by those of the text content (see the class
 *  description). Each value is read as an `int` (leading whitespace skipped),
 *  then one delimiter character is skipped, until the end of the text. An
 *  element with no content gives an empty vector. The parsing is lenient, and
 *  malformed text is not reported: a value that cannot be parsed is stored as 0
 *  and ends the reading (`1;x;3` gives 1, 0), and text that ends after a
 *  delimiter or with whitespace gets an extra element `INT_MAX` (`1;2;` gives
 *  1, 2, `INT_MAX`; content made only of whitespace gives `INT_MAX`).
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
	while(lISS.good()) {
		int lValue = INT_MAX;
		lISS >> lValue;
		push_back(lValue);
		if(lISS.good() == false) break;
		int lDelim = lISS.get();
		if((lISS.good() == false) || (lDelim == -1)) break;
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
