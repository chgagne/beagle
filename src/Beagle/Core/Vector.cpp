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
 *  \file   Beagle/Core/Vector.cpp
 *  \brief  Source code of class Vector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <limits>
#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs a vector of \p inSize elements, all equal to \p inValue.
 *  \param inSize Number of elements.
 *  \param inValue Value of every element.
 */
Vector::Vector(unsigned int inSize, double inValue) :
	Object(),
	mVector(Eigen::VectorXd::Constant(inSize, inValue))
{ }


/*!
 *  \brief Tests whether two vectors have the same size and the same values.
 *  \param inRightObj Vector to compare with; must be a Beagle::Vector.
 *  \return True if the sizes are equal and every pair of elements compares
 *    equal with `==` (no tolerance; a NaN element makes the vectors unequal).
 */
bool Vector::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Vector& lRightVector = castObjectT<const Vector&>(inRightObj);
	if(mVector.size() != lRightVector.mVector.size()) return false;
	return (mVector.array() == lRightVector.mVector.array()).all();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the vector from the text node written by write().
 *  \param inIter Iterator on the text node; a null iterator (an empty element,
 *    as written for an empty vector) gives an empty vector.
 *  \throw Beagle::IOException If \p inIter is not a text node.
 *
 *  The previous values are discarded. The text is read as a number, one
 *  separator character, a number, and so on; any single character separates
 *  (`;` as written, or `,`), and blanks before a number are skipped. Blanks or a
 *  separator at the end add no element. Reading stops at the first text that does
 *  not parse as a number: that element is read as 0 and the rest of the text is
 *  ignored, without an error (see the class description for the format).
 */
void Vector::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	mVector.resize(0);
	// An empty vector is written as an empty string, which reads back as no content.
	if(!inIter) return;
	if(inIter->getType() != Beagle::XML::eString)
		throw Beagle_IOExceptionNodeM(*inIter, "expected string to read vector!");
	std::istringstream lISS(inIter->getValue());
	while(lISS.good()) {
		// Nothing left but blanks (empty string, trailing comma): no element.
		lISS >> std::ws;
		if(lISS.eof()) break;
		double lValue;
		lISS >> lValue;
		mVector.conservativeResize(mVector.size() + 1);
		mVector[mVector.size() - 1] = lValue;
		if(lISS.good() == false) break;
		int lDelim = lISS.get();
		if((lISS.good() == false) || (lDelim == -1)) break;
	}
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Returns the vector as text, as written by write().
 *  \param inIndent Whether the output is indented.
 *  \param inIndentWidth Number of spaces for each indent; 0 writes no
 *    indentation and no newline.
 *  \return The elements separated by `;`, for example "1;0.5;-2".
 *
 *  Calls Beagle::Object::serialize(), which runs write() on a string stream.
 */
std::string Vector::serialize(bool inIndent, unsigned int inIndentWidth) const
{
	Beagle_StackTraceBeginM();
	return Object::serialize(inIndent, inIndentWidth);
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Writes the elements as one text node.
 *  \param ioStreamer XML streamer written to, inside an element opened by the caller.
 *  \param inIndent Not used: the text is written on one line.
 *
 *  The values are separated by ';', the format of PACC::Matrix::serialize() for a
 *  one-column matrix (PACC 1.4.1, removed in 4.0). They are written with 17
 *  significant digits (std::numeric_limits<double>::max_digits10), so that they
 *  read back exactly; PACC and Open BEAGLE up to 4.0.0-alpha2 wrote 15.
 */
void Vector::write(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	std::ostringstream lContent;
	lContent.precision(std::numeric_limits<double>::max_digits10);
	for(Eigen::Index i = 0; i < mVector.size(); ++i) {
		if(i != 0) lContent << ";";
		lContent << mVector[i];
	}
	ioStreamer.insertStringContent(lContent.str());
	Beagle_StackTraceEndM();
}
