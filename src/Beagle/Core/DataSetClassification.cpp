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
 *  \file   Beagle/Core/DataSetClassification.cpp
 *  \brief  Implementation of the class DataSetClassification.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/Core.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

using namespace Beagle;


/*!
 *  \brief Constructs an empty classification data set.
 *  \param inName Name of the component: its key in the system and its XML tag.
 */
DataSetClassification::DataSetClassification(const std::string& inName) :
	Component(inName)
{ }


/*!
 *  \brief Replaces the data set with the samples of a CSV text.
 *  \param ioIS Stream read to its end.
 *  \throw Beagle::IOException If a value is not a number (text, `2x`, or an
 *    empty field as in `1,,2` or a trailing comma), or if the class label is not
 *    an integer in the range of `int`; the message gives the value and the line
 *    number. The samples of the lines before it are kept.
 *
 *  Each non-blank line is one sample: numbers separated by commas, the last one
 *  being the class label and the others the features. The label must have an
 *  integer value (`1` or `1.0`; since 4.0, `1.7` is refused instead of being
 *  truncated to 1). Blanks around a value are allowed and blank lines are skipped;
 *  there is no header line and no quoting. For example `0.5,0,3.25,1` gives the
 *  features (0.5, 0, 3.25) and the label 1. Lines may be of any length, and a
 *  line with a single number gives a sample with no feature. Each value is read
 *  strictly, as a Beagle::Double.
 */
void DataSetClassification::readCSV(std::istream& ioIS)
{
	Beagle_StackTraceBeginM();
	clear();
	// Lines of any length are read.
	std::string  lStr;
	unsigned int lLine = 0;
	while(std::getline(ioIS, lStr)) {
		++lLine;
		// Skip blank lines (empty or white space only, a CRLF line end included).
		if(lStr.find_first_not_of(" \t\r") == std::string::npos) continue;
		// Each comma-separated field is one number, with blanks around it.
		std::vector<double>    lFields;
		std::string            lLastField;
		std::string::size_type lBegin = 0;
		while(true) {
			const std::string::size_type lComma = lStr.find(',', lBegin);
			const std::string            lField = lStr.substr(lBegin, (lComma == std::string::npos) ? std::string::npos : (lComma - lBegin));
			lLastField = lField;
			double lValue = 0.0;
			if(!detail::parseWrappedValue(lField, lValue)) {
				std::ostringstream lOSS;
				lOSS << "DataSetClassification::readCSV() invalid value '" << lField << "' at line " << lLine << ": '" << lStr << "'";
				throw Beagle_IOExceptionMessageM(lOSS.str());
			}
			lFields.push_back(lValue);
			if(lComma == std::string::npos) break;
			lBegin = lComma + 1;
		}
		const double lLabel = lFields.back();
		if((lLabel != std::floor(lLabel)) || (lLabel < double(std::numeric_limits<int>::min())) ||
		   (lLabel > double(std::numeric_limits<int>::max()))) {
			std::ostringstream lOSS;
			lOSS << "DataSetClassification::readCSV() invalid class label '" << lLastField << "' at line " << lLine
			     << " (an integer is expected): '" << lStr << "'";
			throw Beagle_IOExceptionMessageM(lOSS.str());
		}
		resize(size() + 1);
		Eigen::VectorXd& lValues = back().second.eigen();
		lValues.resize(lFields.size() - 1);
		for(std::size_t i = 0; (i + 1) < lFields.size(); ++i) lValues[i] = lFields[i];
		back().first = static_cast<int>(lLabel);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the data set with the samples of its XML element.
 *  \param inIter Element of the component (named after it).
 *  \param ioSystem System that holds the component (unused).
 *  \throw Beagle::IOException If the element is not named after the component, if
 *    the `size` attribute differs from the number of `Data` elements, if a `Data`
 *    element has no `id` attribute or one that is not an integer in the range of
 *    `int`, or if its content is not text.
 *
 *  See the class description for the format. Children other than `Data` elements
 *  are ignored. The `id` (the class label) is read strictly since 4.0
 *  (Beagle::detail::parseWrappedValue(); before, `x` gave 0 and `1.7` gave 1).
 */
void DataSetClassification::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName()))
		throw Beagle_IOExceptionNodeM(*inIter, "invalid node type or tag name!");

	// Get size of data set
	unsigned int lCount = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Data")) {
			++lCount;
		}
	}
	std::string lSizeString = inIter->getAttribute("size");
	if(lSizeString.empty() == false) {
		if(lCount != str2uint(lSizeString)) {
			std::ostringstream lOSS;
			lOSS << "number of 'Data' tags (" << lCount;
			lOSS << ") mismatch given value to 'size' attribute (" << lSizeString << ")!";
			throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
		}
	}
	resize(lCount);

	// Read data set
	lCount = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Data")) {
			std::string lIdAttr = lChild->getAttribute("id");
			if(lIdAttr.empty()) {
				throw Beagle_IOExceptionNodeM(*lChild, "id attribute should be provided!");
			}
			if(!detail::parseWrappedValue(lIdAttr, (*this)[lCount].first)) {
				throw Beagle_IOExceptionNodeM(*lChild, std::string("invalid class label id '") + lIdAttr + "' (an integer is expected)!");
			}
			Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
			if(!lChild2) {
				// writeContent writes an entry without values as an empty tag:
				// read it back as an empty vector.
				(*this)[lCount].second.eigen().resize(0);
				++lCount;
				continue;
			}
			if(lChild2->getType() != Beagle::XML::eString) {
				throw Beagle_IOExceptionNodeM(*lChild2, "expected string content!");
			}
			(*this)[lCount].second.read(lChild2);
			++lCount;
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `size` attribute and one `Data` element per sample.
 *  \param ioStreamer XML streamer written to, inside the component's element.
 *  \param inIndent Unused: the `Data` elements are written without indentation.
 */
void DataSetClassification::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	for(unsigned int i = 0; i < size(); ++i) {
		ioStreamer.openTag("Data", false);
		ioStreamer.insertAttribute("id", int2str((*this)[i].first));
		(*this)[i].second.write(ioStreamer, false);
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
