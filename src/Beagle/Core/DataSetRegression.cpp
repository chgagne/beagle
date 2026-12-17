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
 *  \brief  Implementation of the class DataSetRegression.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/Core.hpp"

#include <stdexcept>

using namespace Beagle;


/*!
 *  \brief Construct data set component useful for regression problems.
 *  \param inName Name of the component.
 */
DataSetRegression::DataSetRegression(const std::string& inName) :
	Component(inName)
{ }


/*!
 *  \brief Read data set from a CVS file.
 *  \param ioIS Input stream referring to CVS file.
 */
void DataSetRegression::readCSV(std::istream& ioIS)
{
	clear();
	// Lines of any length are read.
	std::string lStr;
	while(std::getline(ioIS, lStr)) {
		if(lStr.empty()) continue;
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
 *  \brief Read data set for regression component.
 *  \param inIter XML iterator to use to read the set.
 *  \param ioSystem Evolutionary system.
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
 *  \brief Write data set for regression into XML streamer.
 *  \param ioStreamer XML streamer.
 *  \param inIndent Indent (or not) XML output.
 *
 *  Targets and inputs are written with 17 significant digits, so that a restarted
 *  run evaluates the same data.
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
