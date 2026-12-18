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
 *  \file   Beagle/GP/PrimitiveUsageStatsOp.cpp
 *  \brief  Source code of class GP::PrimitiveUsageStatsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace Beagle;


// This restrict the scope of the class to the actual file only.
namespace
{

typedef std::map<std::string, unsigned int, std::less<std::string>>
	CountMap;

/*!
 *  \brief Counts of primitives for one deme and generation, one map per tree index,
 *    written as the `PrimitiveUsageStats` log entry.
 */
class PrimitUsageCount : public Beagle::Object,
                         public std::vector<CountMap>
{
public:
	explicit PrimitUsageCount(unsigned int inDemeID = 0, unsigned int inGeneration = 0);
	virtual ~PrimitUsageCount()
	{ }
	void         write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	unsigned int mDemeID;      //!< Index of the deme counted.
	unsigned int mGeneration;  //!< Generation of the count.
};


/*!
 *  \brief Constructs an empty count.
 *  \param inDemeID Index of the deme counted.
 *  \param inGeneration Generation of the count.
 */
PrimitUsageCount::PrimitUsageCount(unsigned int inDemeID,
                                   unsigned int inGeneration) :
	mDemeID(inDemeID),
	mGeneration(inGeneration)
{ }


/*!
 *  \brief Writes the counts as a `PrimitiveUsageStats` element.
 *  \param ioStreamer XML streamer to write the counts to.
 *  \param inIndent Whether XML output should be indented.
 *
 *  One `Tree` element per tree index, with one `Primitive` element per key in key
 *  order and a `Total` element (see Beagle::GP::PrimitiveUsageStatsOp).
 */
void PrimitUsageCount::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("PrimitiveUsageStats", inIndent);
	ioStreamer.insertAttribute("deme", int2str(mDemeID));
	ioStreamer.insertAttribute("generation", int2str(mGeneration));
	// Loop through trees
	for(unsigned int i = 0; i < size(); ++i) {
		ioStreamer.openTag("Tree", inIndent);
		ioStreamer.insertAttribute("index", i);
		// Loop through primitives
		unsigned int lTotal = 0;
		for(CountMap::const_iterator lIter = (*this)[i].begin(); lIter != (*this)[i].end(); ++lIter) {
			ioStreamer.openTag("Primitive", inIndent);
			ioStreamer.insertAttribute("name", lIter->first);
			ioStreamer.insertAttribute("count", int2str(lIter->second));
			lTotal += lIter->second;
			ioStreamer.closeTag(); // Primitive
		}
		ioStreamer.openTag("Total", inIndent);
		ioStreamer.insertAttribute("count", int2str(lTotal));
		ioStreamer.closeTag(); // Total
		ioStreamer.closeTag(); // Tree
	}
	ioStreamer.closeTag(); // PrimitiveUsageStats
	Beagle_StackTraceEndM();
}

}


/*!
 *  \brief Constructs the primitive usage statistics operator.
 *  \param inName Name of the operator.
 */
GP::PrimitiveUsageStatsOp::PrimitiveUsageStatsOp(std::string inName) :
	Operator(inName),
	mDetailedPrimitives(NULL)
{ }


/*!
 *  \brief Registers `gp.usage.detail` (Bool, default false).
 *  \param ioSystem System whose register receives the parameter.
 */
void GP::PrimitiveUsageStatsOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Flag for whether to detail primitive instances",
			"Bool",
			"0",
			"Set this flag if you wish to separate counts of specific primitive instances");
		mDetailedPrimitives = castHandleT<Bool>(ioSystem.getRegister().insertEntry("gp.usage.detail", new Bool(false), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Turns a serialized empty element into a short key, `NAME attr='value'`.
 *  \param inString A primitive serialized by Beagle::GP::Primitive::serialize(), such
 *    as <tt>&lt;E value="0.5"/&gt;</tt>.
 *  \return The element without <tt>&lt;</tt> and <tt>/&gt;</tt>, trailing spaces removed, its name
 *    decoded by Beagle::XML::decodeName() (names that are not XML names are written
 *    encoded) and double quotes replaced by single quotes: `E value='0.5'`. A string
 *    that does not start with <tt>&lt;</tt> and end with <tt>/&gt;</tt> is returned unchanged.
 */
std::string GP::PrimitiveUsageStatsOp::cleanSerialized(const std::string& inString)
{
	std::string lString;

	// Remove starting '<'
	// Remove ending '/>'
	if(inString[0] != '<') return inString;
	if(inString[inString.length() - 1] != '>') return inString;
	if(inString[inString.length() - 2] != '/') return inString;

	lString.assign(inString, 1, inString.length() - 3);

	// pugixml writes "<X />" when it indents; drop the space before "/>".
	std::string::size_type lEnd = lString.find_last_not_of(' ');
	lString.erase((lEnd == std::string::npos) ? 0 : lEnd + 1);

	// Element names that are not XML names are written escaped (Beagle::XML::encodeName());
	// show the primitive's own name.
	std::string::size_type lNameEnd = lString.find(' ');
	if(lNameEnd == std::string::npos) lNameEnd = lString.size();
	lString.replace(0, lNameEnd, Beagle::XML::decodeName(lString.substr(0, lNameEnd)));

	// Replace double quotes with singles
	for(unsigned int i = 0; i < lString.length(); ++i) {
		if(lString[i] == '\"') lString[i] = '\'';
	}

	return lString;
}


/*!
 *  \brief Counts the primitives of the deme's trees and logs the counts.
 *  \param ioDeme Deme whose individuals are counted; they must be
 *    Beagle::GP::Individual. It is not modified.
 *  \param ioContext Evolutionary context; gives the deme index and the generation
 *    written in the entry.
 *
 *  See the class description for the counting and the log entry, written at the
 *  Beagle::Logger::eStats level.
 */
void GP::PrimitiveUsageStatsOp::operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	PrimitUsageCount lCounter(ioContext.getDemeIndex(), ioContext.getGeneration());
	unsigned int     lMaxTreeSize = 0;
	bool             lDetailedPrimitives = mDetailedPrimitives->getWrappedValue();

	// Compute usage statistics
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {
		GP::Individual::Handle lIndi = castHandleT<GP::Individual>(ioDeme[i]);
		// Get size of tree; ensure sufficient space in counter
		if(lMaxTreeSize < lIndi->size()) {
			lMaxTreeSize = lIndi->size();
			lCounter.resize(lMaxTreeSize);
		}
		// Loop through trees
		for(unsigned int j = 0; j < lIndi->size(); ++j) {
			GP::Tree::Handle lTree = castHandleT<GP::Tree>((*lIndi)[j]);
			// Loop through nodes of the tree
			for(unsigned int k = 0; k < lTree->size(); ++k) {
				GP::Node&   lNode = (*lTree)[k];
				std::string lPrimitName;
				if(lDetailedPrimitives) {
					lPrimitName = cleanSerialized(lNode.mPrimitive->serialize());
				} else {
					lPrimitName = lNode.mPrimitive->getName();
				}
				CountMap::iterator lIter = lCounter[j].find(lPrimitName);
				if(lIter == lCounter[j].end())
					lCounter[j][lPrimitName] = 1;
				else
					++(lIter->second);
			}
		}
	}

	// Display usage statistics
	Beagle_LogM(
		ioContext.getSystem().getLogger(),
		Logger::eStats,
		lCounter);
	Beagle_StackTraceEndM();
}
