/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  \brief Construct a Beagle Vector.
 *  \param inSize Size of the vector.
 *  \param inValue Default value of vector elements.
 */
Vector::Vector(unsigned int inSize, double inValue) :
	Object(),
	mVector(Eigen::VectorXd::Constant(inSize, inValue))
{ }


/*!
 *  \brief Test whether two vectors have the same size and the same values.
 *  \param inRightObj Vector to compare with.
 *  \return True if they are equal, false if not.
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
 *  \brief Read vector from a XML subtree.
 *  \param inIter XML iterator to read the vector from.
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
*  \brief Transform a Vector into a linear string.
 *  \param inIndent Whether serialized output should be indented.
 *  \param inIndentWidth Number of spaces for each indent. Supplying a value of zero
 *         will produce the data without indentation and without any newlines.
 *  \return String representing the Object.
 */
std::string Vector::serialize(bool inIndent, unsigned int inIndentWidth) const
{
	Beagle_StackTraceBeginM();
	return Object::serialize(inIndent, inIndentWidth);
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Write a vector into a XML streamer.
 *  \param ioStreamer XML streamer to use.
 *  \param inIndent Whether output should be indented.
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
