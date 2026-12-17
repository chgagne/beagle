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
 *  \file   Beagle/Core/DataSetRegression.cpp
 *  \brief  Source code of the class DataSetRegression.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/Core.hpp"

#include <stdexcept>

using namespace Beagle;


/*!
 *  \brief Constructs an empty regression data set.
 *  \param inName Name of the component, used as its XML tag and to fetch it
 *    from the System.
 */
DataSetRegression::DataSetRegression(const std::string& inName) :
	Component(inName)
{ }


/*!
 *  \brief Replaces the content of the data set by the samples of a CSV stream.
 *  \param ioIS Input stream of comma-separated values, read to its end.
 *
 *  Each non-empty line is one sample: the values separated by commas, the
 *  **last** value being the target and all the values before it the inputs, in
 *  order. A line `0.1,0.2,0.3` gives the inputs (0.1, 0.2) and the target 0.3; a
 *  line with a single value gives a sample without inputs. Lines may have any
 *  length and different lines may have different numbers of values.
 *
 *  The parsing is minimal: a comma must follow its value immediately (a blank
 *  before the comma ends the line's inputs), there is no header line, no
 *  quoting and no error report. A value that does not start with a number ends
 *  the line and gives the target 0, and a value followed by other characters
 *  (`2x`) ends the line with that number as target; in both cases the inputs
 *  read before it are kept.
 */
void DataSetRegression::readCSV(std::istream& ioIS)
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
		back().first = lDbl;
	}
}


/*!
 *  \brief Reads the data set from its XML element, replacing the current samples.
 *  \param inIter XML node of the component's element (see the class description
 *    for the format).
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the node is not an element named as the
 *    component, if its `size` attribute differs from the number of `<Data>`
 *    children, if a `<Data>` element has no `target` attribute, or if its content
 *    is not a string.
 *
 *  Children other than `<Data>` elements are ignored. An empty `<Data>` element
 *  gives a sample with an empty input vector.
 */
void DataSetRegression::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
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
			std::string lTargetAttr = lChild->getAttribute("target");
			if(lTargetAttr.empty()) {
				throw Beagle_IOExceptionNodeM(*lChild, "target attribute should be provided!");
			}
			(*this)[lCount].first = str2dbl(lTargetAttr);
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
 *  \brief Writes the samples inside the component's element.
 *  \param ioStreamer XML streamer, positioned inside the element opened by
 *    Beagle::Component::write().
 *  \param inIndent Not used: the `<Data>` elements are written without indentation.
 *
 *  Writes the `size` attribute, then one `<Data target="...">` element per sample
 *  with its inputs as content (see the class description). Targets and inputs are
 *  written with 17 significant digits (`max_digits10`), so that a restarted run
 *  evaluates the same data.
 */
void DataSetRegression::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	for(unsigned int i = 0; i < size(); ++i) {
		ioStreamer.openTag("Data", false);
		ioStreamer.insertAttribute("target", dbl2str((*this)[i].first, std::numeric_limits<double>::max_digits10));
		(*this)[i].second.write(ioStreamer, false);
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
