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
 *  \file   Beagle/SAES/PairVector.cpp
 *  \brief  Source code of class SAES::PairVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/SAES.hpp"

#include <algorithm>
#include <cfloat>
#include <float.h>    // To get FLT_MAX on Borland C++ Builder

using namespace Beagle;


/*!
 *  \brief Constructs a pair.
 *  \param inValue Value \f$x_i\f$.
 *  \param inStrategy Strategy parameter \f$\sigma_i\f$ (standard deviation of
 *    the mutation of the value).
 */
SAES::Pair::Pair(double inValue, double inStrategy) :
	mValue(inValue),
	mStrategy(inStrategy)
{ }


/*!
 *  \brief Tests whether two pairs are equal.
 *  \param inRightPair Pair compared with this one.
 *  \return True if both the values and the strategies are exactly equal (no
 *    tolerance).
 */
bool SAES::Pair::operator==(const SAES::Pair& inRightPair) const
{
	Beagle_StackTraceBeginM();
	return ((mValue == inRightPair.mValue) && (mStrategy == inRightPair.mStrategy));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Constructs a vector of identical pairs.
 *  \param inSize Number of pairs.
 *  \param inModel Pair copied into every element; (0, 1) by default.
 */
SAES::PairVector::PairVector(unsigned int inSize, SAES::Pair inModel) :
	std::vector<SAES::Pair>(inSize, inModel)
{ }


/*!
 *  \brief Makes this vector a copy of another.
 *  \param inOriginal Vector copied; must be a PairVector.
 *  \param ioSystem Evolutionary system; unused.
 */
void SAES::PairVector::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const SAES::PairVector& lOriginal = castObjectT<const SAES::PairVector&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the number of pairs.
 *  \return The number of pairs, size().
 */
unsigned int SAES::PairVector::getSize() const
{
	Beagle_StackTraceBeginM();
	return size();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the genotype's type name, written in the `type` attribute.
 *  \return `SAES-PairVector`.
 */
const std::string& SAES::PairVector::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("SAES-PairVector");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Swaps two pairs.
 *  \param inI Index of the first pair; must be less than size().
 *  \param inJ Index of the second pair; must be less than size().
 *
 *  The bounds are checked only in Debug builds (assertions are compiled out
 *  when `BEAGLE_NDEBUG` is defined, as in every other configuration).
 */
void SAES::PairVector::swap(unsigned int inI, unsigned int inJ)
{
	Beagle_StackTraceBeginM();
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inI), static_cast<long>(size()) - 1);
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inJ), static_cast<long>(size()) - 1);
	std::swap((*this)[inI], (*this)[inJ]);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two vectors hold the same pairs.
 *  \param inRightObj Vector compared with this one; must be a PairVector.
 *  \return True if both have the same size and equal pairs (Pair::operator==),
 *    false otherwise.
 */
bool SAES::PairVector::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const SAES::PairVector& lRightVector = castObjectT<const SAES::PairVector&>(inRightObj);
	if(size() != lRightVector.size()) return false;
	return std::equal(begin(), end(), lRightVector.begin());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the vector from a `Genotype` element.
 *  \param inIter XML node of the `Genotype` element.
 *  \param ioContext Evolutionary context; unused.
 *  \throw Beagle::IOException If the node is not a `Genotype` element, if its
 *    `type` attribute is present and differs from getType(), or if its content
 *    is not a sequence of `(value,strategy)` separated by `/` (anything after
 *    the last pair but white space included).
 *
 *  Replaces the content of the vector; the format is in the class description.
 */
void SAES::PairVector::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Genotype")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Genotype> expected!");
	}
	std::string lGenotypeType = inIter->getAttribute("type");
	if((lGenotypeType.empty() == false) && (lGenotypeType != getType())) {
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
	if(lChild->getType() != Beagle::XML::eString) {
		throw Beagle_IOExceptionNodeM(*lChild, "expected content for the ES vector!");
	}

	clear();
	std::istringstream lISS(lChild->getValue());
	while(true) {
		char   lC1 = '\0', lC2 = '\0', lC3 = '\0';
		double lValue = 0.0, lStrategy = 0.0;
		// The stream state tells whether both numbers were read (a marker value such
		// as DBL_MAX would reject that value when written and read back).
		lISS >> lC1 >> lValue >> lC2 >> lStrategy >> lC3;
		if(lISS.fail() || (lC1 != '(') || (lC2 != ',') || (lC3 != ')'))
			throw Beagle_IOExceptionNodeM(*lChild, "bad format of SA-ES vector!");
		push_back(Pair(lValue, lStrategy));
		// Next: a '/' and another pair, or the end of the content.
		lISS >> std::ws;
		const int lNext = lISS.get();
		if(lNext == std::char_traits<char>::eof()) break;
		if(lNext != int('/'))
			throw Beagle_IOExceptionNodeM(*lChild, "bad format of SA-ES vector: '/' or end expected after a pair!");
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `size` attribute and the pairs of the vector.
 *  \param ioStreamer XML streamer, positioned inside the opened `Genotype`
 *    element (Beagle::Genotype::write() opens it and writes `type`).
 *  \param inIndent Unused: the pairs are written on one line.
 *
 *  Values and strategies are written with 17 significant digits
 *  (`max_digits10`), so that they read back exactly.
 */
void SAES::PairVector::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	std::ostringstream lOSS;
	lOSS.precision(std::numeric_limits<double>::max_digits10);
	for(unsigned int i = 0; i < size(); i++) {
		lOSS << '(' << (*this)[i].mValue << ',' << (*this)[i].mStrategy << ')';
		if(i != (size() - 1)) lOSS << '/';
	}
	ioStreamer.insertStringContent(lOSS.str());
	Beagle_StackTraceEndM();
}
