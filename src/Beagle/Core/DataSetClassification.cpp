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
 *
 *  Each non-empty line is one sample: numbers separated by commas, the last one
 *  being the class label (converted to int by truncation) and the others the
 *  features. Blanks after a comma are skipped; there is no header line and no
 *  quoting. For example `0.5,0,3.25,1` gives the features (0.5, 0, 3.25) and the
 *  label 1. Lines may be of any length.
 *
 *  Errors are not reported. Reading a line stops at the first number that is not
 *  followed by a comma: a value that does not parse (text, a blank before the
 *  comma) ends the line there, and the last number read, or 0 if the parse
 *  failed, becomes the label. A line with a single number gives a sample with no
 *  feature, and so does a line of blanks only (label 0).
 */
void DataSetClassification::readCSV(std::istream& ioIS)
{
	clear();
	// Lines of any length are read.
	std::string lStr;
	while(std::getline(ioIS, lStr)) {
		// Skip blank lines (empty or white space only, a CRLF line end included).
		if(lStr.find_first_not_of(" \t\r") == std::string::npos) continue;
		resize(size() + 1);
		Eigen::VectorXd& lValues = back().second.eigen();
		lValues.resize(0);
		std::istringstream lISS(lStr);
		double             lDbl = 0.0;
		for(lISS >> lDbl; (lISS.peek() == ',') && lISS.good(); lISS >> lDbl) {
			const Eigen::Index lSize = lValues.size();
			lValues.conservativeResize(lSize + 1);
			lValues[lSize] = lDbl;
			lISS.get();
		}
		back().first = (int)lDbl;
	}
}


/*!
 *  \brief Replaces the data set with the samples of its XML element.
 *  \param inIter Element of the component (named after it).
 *  \param ioSystem System that holds the component (unused).
 *  \throw Beagle::IOException If the element is not named after the component, if
 *    the `size` attribute differs from the number of `Data` elements, if a `Data`
 *    element has no `id` attribute, or if its content is not text.
 *
 *  See the class description for the format. Children other than `Data` elements
 *  are ignored. The `id` is read leniently (Beagle::str2int(): a non-numeric id
 *  gives 0).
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
			(*this)[lCount].first = str2int(lIdAttr);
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
