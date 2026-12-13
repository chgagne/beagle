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
 *  \file   Beagle/Core/Matrix.cpp
 *  \brief  Source code of class Matrix.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.26 $
 *  $Date: 2007/08/08 19:26:46 $
 */

#include "Beagle/Core.hpp"
#include "PACC/Util/StringFunc.hpp"

#include <cfloat>
#include <climits>

using namespace Beagle;


/*!
 *  \brief Construct a Beagle Matrix.
 *  \param inRows Number of rows in the matrix.
 *  \param inCols Number of colums in the matrix.
 *  \param inValue Value of matrix elements.
 */
Matrix::Matrix(unsigned int inRows,
               unsigned int inCols,
               double inValue) :
	Beagle::Object(),
	PACC::Matrix(inRows,inCols,inValue)
{ }


/*!
 *  \brief Construct a Beagle matrix from a PACC matrix.
 *  \param inMatrix PACC matrix model.
 */
Matrix::Matrix(const PACC::Matrix& inMatrix) :
	Beagle::Object(),
	PACC::Matrix(inMatrix)
{ }


/*!
 *  \brief Construct a Beagle matrix from a PACC vector.
 *  \param inVector PACC vector model.
 */
Matrix::Matrix(const PACC::Vector& inVector) :
	Beagle::Object(),
	PACC::Matrix(inVector)
{ }


/*!
 *  \brief Construct a Beagle matrix from a Beagle vector.
 *  \param inVector Beagle vector model.
 */
Matrix::Matrix(const Beagle::Vector& inVector) :
	Beagle::Object(),
	PACC::Matrix(inVector)
{ }


/*!
 *  \brief Operator=, copy a PACC matrix into a Beagle matrix.
 *  \param inMatrix PACC matrix to copy.
 *  \return Reference to actual matrix.
 */
Matrix& Matrix::operator=(const PACC::Matrix& inMatrix)
{
	Beagle_StackTraceBeginM();
	PACC::Matrix::operator=(inMatrix);
	return *this;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Operator=, copy a PACC vector into a Beagle matrix.
 *  \param inVector PACC vector to copy.
 *  \return Reference to actual matrix.
 */
Matrix& Matrix::operator=(const PACC::Vector& inVector)
{
	Beagle_StackTraceBeginM();
	PACC::Matrix::operator=(inVector);
	return *this;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Operator=, copy a Beagle vector into a Beagle matrix.
 *  \param inVector Beagle vector to copy.
 *  \return Reference to actual matrix.
 */
Matrix& Matrix::operator=(const Beagle::Vector& inVector)
{
	Beagle_StackTraceBeginM();
	PACC::Matrix::operator=(inVector);
	return *this;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Read matrix from a XML subtree.
 *  \param inIter XML iterator to read the matrix from.
 */
void Matrix::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	// Same markup and checks as PACC::Matrix::read() of PACC 1.4.1, which was removed in 4.0:
	// either a data tag holding the elements as a string (rows separated by ';', elements by ','
	// or white space), with optional 'rows', 'cols' and 'name' attributes, or the string itself.
	if(!inIter) throw Beagle_RunTimeExceptionM("Matrix::read() nothing to read!");
	if(inIter->getType() == Beagle::XML::eData) {
		bool lStringParsed = false;
		for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
			if(lChild->getType() == Beagle::XML::eString) {
				if(lStringParsed)
					throw Beagle_IOExceptionNodeM(*inIter, "Matrix::read() invalid format, matrix contains multiple strings!");
				parse(lChild->getValue());
				lStringParsed = true;
			}
		}
		if(inIter->isDefined("rows")) {
			int lRows = PACC::String::convertToInteger(inIter->getAttribute("rows"));
			if((int)mRows != lRows) throw Beagle_IOExceptionNodeM(*inIter, "Matrix::read() invalid 'rows' attribute!");
		}
		if(inIter->isDefined("cols")) {
			int lCols = PACC::String::convertToInteger(inIter->getAttribute("cols"));
			if((int)mCols != lCols) throw Beagle_IOExceptionNodeM(*inIter, "Matrix::read() invalid 'cols' attribute!");
		}
	} else if(inIter->getType() == Beagle::XML::eString) {
		parse(inIter->getValue());
	} else {
		throw Beagle_IOExceptionNodeM(*inIter, "Matrix::read() node type must be XML::eData or XML::eString!");
	}
	if(inIter->isDefined("name")) mName = inIter->getAttribute("name");
	Beagle_StackTraceEndM();
}

/*!
*  \brief Transform a Matrix into a linear string.
 *  \param inIndent Whether serialized output should be indented.
 *  \param inIndentWidth Number of spaces for each indent. Supplying a value of zero
 *         will produce the data without indentation and without any newlines.
 *  \return String representing the Object.
 */
std::string Matrix::serialize(bool inIndent, unsigned int inIndentWidth) const
{
	Beagle_StackTraceBeginM();
	return Object::serialize(inIndent, inIndentWidth);
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Write a matrix into a XML streamer.
 *  \param ioStreamer XML streamer to use.
 *  \param inIndent Whether output should be indented.
 */
void Matrix::write(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertStringContent(PACC::Matrix::serialize());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Write the matrix as one element, with its name, rows and cols attributes.
 *  \param ioStreamer XML streamer to use.
 *  \param inTag Element name.
 *
 *  Same markup as PACC::Matrix::write() of PACC 1.4.1 (removed in 4.0), for example
 *  <Matrix name="M" rows="2" cols="2">1,2;3,4</Matrix>. read() accepts it.
 */
void Matrix::writeElement(Beagle::XML::Streamer& ioStreamer, const std::string& inTag) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(inTag, false);
	if(mName != "") ioStreamer.insertAttribute("name", mName);
	ioStreamer.insertAttribute("rows", mRows);
	ioStreamer.insertAttribute("cols", mCols);
	ioStreamer.insertStringContent(PACC::Matrix::serialize());
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}

