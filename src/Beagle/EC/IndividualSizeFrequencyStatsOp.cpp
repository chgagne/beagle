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
 *  \file   Beagle/EC/IndividualSizeFrequencyStatsOp.cpp
 *  \brief  Source code of class IndividualSizeFrequencyStatsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <iostream>
#include <map>
#include <string>

using namespace Beagle;
using namespace Beagle::EC;


// The helper class below is visible in this file only.
namespace
{

typedef std::map<unsigned, unsigned int, std::less<unsigned int>>
	CountMap;

/*!
 *  \brief Histogram of individual sizes, written to the log as one XML element.
 *
 *  Maps each size to the number of individuals of that size, and remembers the
 *  deme index and the generation for the element's attributes.
 */
class UsageCount : public Beagle::Object, public CountMap
{
public:
	explicit UsageCount(unsigned int inDemeID = 0, unsigned int inGeneration = 0);
	virtual ~UsageCount()
	{ }
	void         write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	unsigned int mDemeID;      //!< Index of the deme, counted from 0.
	unsigned int mGeneration;  //!< Generation number.
};


/*!
 *  \brief Constructs an empty histogram.
 *  \param inDemeID Index of the deme, counted from 0.
 *  \param inGeneration Generation number.
 */
UsageCount::UsageCount(unsigned int inDemeID,
                       unsigned int inGeneration) :
	mDemeID(inDemeID),
	mGeneration(inGeneration)
{ }


/*!
 *  \brief Writes the histogram as an `IndividualSizeFrequencyUsageStats` element.
 *  \param ioStreamer XML streamer the element is written into.
 *  \param inIndent Whether the XML output is indented.
 *
 *  Writes one `IndividualSize` child per size, in increasing order of size (see
 *  the description of Beagle::EC::IndividualSizeFrequencyStatsOp).
 */
void UsageCount::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("IndividualSizeFrequencyUsageStats", inIndent);
	ioStreamer.insertAttribute("deme", uint2str(mDemeID));
	ioStreamer.insertAttribute("generation", uint2str(mGeneration));
	for(const_iterator lIter = begin(); lIter != end(); ++lIter) {
		ioStreamer.openTag("IndividualSize", inIndent);
		ioStreamer.insertAttribute("size", uint2str(lIter->first));
		ioStreamer.insertAttribute("count", uint2str(lIter->second));
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}

}


/*!
 *  \brief Constructs an individual size histogram operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
IndividualSizeFrequencyStatsOp::IndividualSizeFrequencyStatsOp(std::string inName) :
	Beagle::Operator(inName)
{ }


/*!
 *  \brief Counts the individuals of each size in the deme and logs the counts.
 *  \param ioDeme Deme whose individuals are counted; it is not modified.
 *  \param ioContext Evolutionary context; its deme index, generation and logger
 *    are used.
 */
void IndividualSizeFrequencyStatsOp::operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	// Compute usage statistics
	UsageCount lCounter(ioContext.getDemeIndex(), ioContext.getGeneration());
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {
		CountMap::iterator lIter = lCounter.find(ioDeme[i]->size());
		if(lIter == lCounter.end())
			lCounter[ioDeme[i]->size()] = 1;
		else
			++(lIter->second);
	}

	// Display usage statistics
	Beagle_LogStatsM(ioContext.getSystem().getLogger(), lCounter);
	Beagle_StackTraceEndM();
}
