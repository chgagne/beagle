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
 *  \file   Beagle/Core/Matrix.cpp
 *  \brief  Source code of the class Matrix.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <cstdlib>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs a matrix with every element set to one value.
 *  \param inRows Number of rows.
 *  \param inCols Number of columns.
 *  \param inValue Value of every element.
 *
 *  The default arguments give an empty (0 x 0) matrix. The matrix has no name.
 */
Matrix::Matrix(unsigned int inRows,
               unsigned int inCols,
               double       inValue) :
	Object(),
	mMatrix(Eigen::MatrixXd::Constant(inRows, inCols, inValue))
{ }


/*!
 *  \brief Returns the matrix name, or Beagle::Object::getName() if it has none.
 *  \return The name set with setName() or read from a `name` attribute, or
 *    "Non-named Object" when it is empty.
 */
const std::string& Matrix::getName() const
{
	Beagle_StackTraceBeginM();
	if(mName.empty()) return Object::getName();
	return mName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the matrix name, written as the `name` attribute by writeElement().
 *  \param inName Name of the matrix (empty for none).
 */
void Matrix::setName(const std::string& inName)
{
	Beagle_StackTraceBeginM();
	mName = inName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two matrices have the same dimensions and the same values.
 *  \param inRightObj Matrix to compare with; must be a Beagle::Matrix.
 *  \return True if the dimensions are equal and every element compares equal with
 *    `==` (so a NaN element makes the matrices unequal), false otherwise. The
 *    names are not compared.
 *  \throw Beagle::BadCastException In builds without BEAGLE_NDEBUG, if
 *    \p inRightObj is not a Beagle::Matrix.
 */
bool Matrix::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Matrix& lRightMatrix = castObjectT<const Matrix&>(inRightObj);
	if(mMatrix.rows() != lRightMatrix.mMatrix.rows()) return false;
	if(mMatrix.cols() != lRightMatrix.mMatrix.cols()) return false;
	return (mMatrix.array() == lRightMatrix.mMatrix.array()).all();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the matrix by the elements parsed from a string.
 *  \param inString Elements in the text format of the class description.
 *  \throw std::runtime_error If a row has a different number of elements than the
 *    first non-empty row.
 *
 *  Same parsing as PACC::Matrix::parse() of PACC 1.4.1 (removed in 4.0). The
 *  string is cut into tokens: white space and commas (" \n\r\t,") separate
 *  tokens, `;` is a token of its own, and the end of the string acts as a final
 *  `;`. Each other token is one element, converted with strtod without error
 *  checking: a token that is not a number gives 0, and a token that starts with
 *  a number gives that number ("2abc" gives 2). Each `;` ends a row:
 *  - the first row that holds elements fixes the number of columns;
 *  - each later row must hold exactly that many;
 *  - empty rows before the first one are ignored (";1,2" is a 1 x 2 matrix), but
 *    an empty row after it throws, so a trailing `;` ("1,2;3,4;") is an error.
 *
 *  An empty string gives a 0 x 0 matrix. The name is not changed.
 */
void Matrix::parse(const std::string& inString)
{
	Beagle_StackTraceBeginM();
	std::vector<double>    lValues;
	unsigned int           lRows = 0;
	unsigned int           lCols = 0;
	unsigned int           lColumn = 0;
	std::string::size_type lPos = 0;
	const std::string      lWhiteSpace(" \n\r\t,");
	bool                   lFinished = false;
	while(!lFinished) {
		// Next token: skip white space, then ';' alone or a run of other characters.
		std::string lToken;
		while((lPos < inString.size()) && (lWhiteSpace.find(inString[lPos]) != std::string::npos)) ++lPos;
		if(lPos >= inString.size()) {
			lFinished = true;
			lToken = ";";
		} else if(inString[lPos] == ';') {
			lToken = ";";
			++lPos;
		} else {
			const std::string::size_type lBegin = lPos;
			while((lPos < inString.size()) && (inString[lPos] != ';') &&
			      (lWhiteSpace.find(inString[lPos]) == std::string::npos)) ++lPos;
			lToken = inString.substr(lBegin, lPos - lBegin);
		}
		if(lToken == ";") {
			// either end of string or end of row
			if((lColumn > 0) && (lCols == 0)) {
				// this token marks the end of the first row
				lCols = lColumn;
				++lRows;
			} else if((lColumn > 0) && (lColumn == lCols)) {
				// the current row is valid
				++lRows;
			} else if(lColumn != lCols) {
				// rows don't have the same number of columns
				throw std::runtime_error("Matrix::parse() invalid format, variable number of columns! for markup:\n" + inString);
			}
			lColumn = 0;
		} else {
			lValues.push_back(std::strtod(lToken.c_str(), 0));
			++lColumn;
		}
	}
	mMatrix.resize(lRows, lCols);
	for(unsigned int i = 0; i < lRows; ++i) {
		for(unsigned int j = 0; j < lCols; ++j) mMatrix(i, j) = lValues[(i * lCols) + j];
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the matrix from an XML element or a text node.
 *  \param inIter XML iterator on an element holding the matrix text, or on the
 *    text node itself.
 *  \throw Beagle::RunTimeException If \p inIter is null.
 *  \throw Beagle::IOException If the element holds more than one text child, if
 *    a `rows` or `cols` attribute is not an integer or does not match the
 *    dimensions read, or if the node is neither an element nor a text node.
 *  \throw std::runtime_error If the text is malformed (see parse()).
 *
 *  Same markup and checks as PACC::Matrix::read() of PACC 1.4.1, removed in 4.0:
 *  - on an element (any tag), the text child is parsed with parse(); the
 *    optional `rows` and `cols` attributes are then checked against the
 *    dimensions obtained, and the optional `name` attribute becomes the name;
 *  - on a text node, the text is parsed.
 *
 *  An element with no text child is not an empty matrix: the matrix keeps its
 *  previous values, and `rows` and `cols` are checked against them.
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
		const char* lDims[2] = {"rows", "cols"};
		for(unsigned int k = 0; k < 2; ++k) {
			if(!inIter->isDefined(lDims[k])) continue;
			int lValue = 0;
			try {
				lValue = std::stoi(inIter->getAttribute(lDims[k]));
			} catch(std::exception&) {
				throw Beagle_IOExceptionNodeM(*inIter, std::string("Matrix::read() invalid '") + lDims[k] + "' attribute!");
			}
			const Eigen::Index lActual = (k == 0) ? mMatrix.rows() : mMatrix.cols();
			if(lActual != lValue)
				throw Beagle_IOExceptionNodeM(*inIter, std::string("Matrix::read() invalid '") + lDims[k] + "' attribute!");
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
 *  \brief Returns the matrix as text, as written by write().
 *  \param inIndent Whether the output is indented.
 *  \param inIndentWidth Number of spaces for each indent; 0 writes no
 *    indentation and no newline.
 *  \return The elements in the text format of the class description, for example
 *    "1,2;3,4".
 *
 *  Calls Beagle::Object::serialize(), which runs write() on a string stream.
 */
std::string Matrix::serialize(bool inIndent, unsigned int inIndentWidth) const
{
	Beagle_StackTraceBeginM();
	return Object::serialize(inIndent, inIndentWidth);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the elements as text: rows separated by `;`, elements by `,`.
 *  \return Matrix elements, written with 17 significant digits; an empty string
 *    for a matrix with no element.
 *
 *  Same format as PACC::Matrix::serialize() of PACC 1.4.1 (removed in 4.0). The
 *  elements are written with std::numeric_limits<double>::max_digits10 (17)
 *  significant digits, so that they read back exactly; PACC and Open BEAGLE up
 *  to 4.0.0-alpha2 wrote 15.
 */
std::string Matrix::writeValues() const
{
	Beagle_StackTraceBeginM();
	std::ostringstream lContent;
	lContent.precision(std::numeric_limits<double>::max_digits10);
	for(Eigen::Index i = 0; i < mMatrix.rows(); ++i) {
		for(Eigen::Index j = 0; j < mMatrix.cols(); ++j) {
			if(j != 0)
				lContent << ",";
			else if(i != 0)
				lContent << ";";
			lContent << mMatrix(i, j);
		}
	}
	return lContent.str();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the elements as text content in the element that the caller has opened.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Not used: the text is written on one line.
 *
 *  Writes no element of its own and no name; use writeElement() for a complete
 *  element with the `name`, `rows` and `cols` attributes.
 */
void Matrix::write(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertStringContent(writeValues());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the matrix as one element, with its name, rows and cols attributes.
 *  \param ioStreamer XML streamer to write into.
 *  \param inTag Element name; `Matrix` by default.
 *
 *  Same markup as PACC::Matrix::write() of PACC 1.4.1 (removed in 4.0), for example
 *  `<Matrix name="M" rows="2" cols="2">1,2;3,4</Matrix>`; the `name` attribute is
 *  left out when the name is empty. read() accepts it.
 */
void Matrix::writeElement(Beagle::XML::Streamer& ioStreamer, const std::string& inTag) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(inTag, false);
	if(mName != "") ioStreamer.insertAttribute("name", mName);
	ioStreamer.insertAttribute("rows", (unsigned int)mMatrix.rows());
	ioStreamer.insertAttribute("cols", (unsigned int)mMatrix.cols());
	ioStreamer.insertStringContent(writeValues());
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
