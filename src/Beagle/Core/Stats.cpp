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
 *  \file   Beagle/Core/Stats.cpp
 *  \brief  Source code of class Stats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Constructs a measure from its values.
 *  \param inID Name of the measure.
 *  \param inAvg Average.
 *  \param inStd Standard deviation.
 *  \param inMax Maximum.
 *  \param inMin Minimum.
 */
Measure::Measure(std::string inID, double inAvg, double inStd, double inMax, double inMin) :
	mID(inID),
	mAvg(inAvg),
	mStd(inStd),
	mMax(inMax),
	mMin(inMin)
{ }


/*!
 *  \brief Constructs stats with a header, no measure and no item.
 *  \param inID Identifier, such as `deme0` or `vivarium`.
 *  \param inGeneration Generation at which the statistics are taken.
 *  \param inPopSize Number of individuals over which they are taken.
 *  \param inValid Validity flag; the default, false, marks new stats as still to
 *    be computed.
 */
Stats::Stats(std::string  inID,
             unsigned int inGeneration,
             unsigned int inPopSize,
             bool         inValid) :
	mID(inID),
	mGeneration(inGeneration),
	mPopSize(inPopSize),
	mValid(inValid)
{ }


/*!
 *  \brief Copies another stats object: header, measures, items and validity.
 *  \param inOriginal Stats copied; must be a Beagle::Stats.
 *  \param ioSystem Evolutionary system (not used).
 */
void Stats::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const Stats& lOriginal = castObjectT<const Stats&>(inOriginal);
	Stats::operator=(lOriginal);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the member name, also the XML tag.
 *  \return "Stats".
 */
const std::string& Stats::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("Stats");
	return lName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name, written in the `type` attribute and checked on reading.
 *  \return "Stats". A subclass returns its own type name.
 */
const std::string& Stats::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("Stats");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads stats from a `Stats` element.
 *  \param inIter XML node of the `Stats` element.
 *  \param ioContext Evolutionary context (not used).
 *  \throw Beagle::IOException If the node is not a `Stats` element, if its `type`
 *    attribute names another type than getType(), if `valid` is neither absent,
 *    `yes` nor `no`, if an `Item` has no `key` or no value, if two `Item`
 *    elements have the same key, or if the `generation` or `popsize` attribute
 *    is not a non-negative integer or an item or measure value is not a number
 *    (read strictly since 4.0; `nan`, `inf` and `-inf` are numbers).
 *
 *  The measures and items are cleared first. With `valid="no"` the stats become
 *  invalid, with an empty identifier and a generation and population size of 0,
 *  as written by writeContent(). Otherwise they become valid, and the header is read from the
 *  attributes `id` (default empty), `generation` and `popsize` (default 0); each
 *  `Item` child is added, and each `Measure` child becomes a measure, in file
 *  order. In a measure, a missing or empty `Avg`, `Std`, `Max` or `Min` reads as 0.
 *  See the class description for the format.
 */
namespace
{

/*!
 *  \brief Reads a number of a `<Stats>` element strictly.
 *  \tparam T Type of the number, `unsigned int` or `double`.
 *  \param inNode Node of the value, named in the message.
 *  \param inText Text of the value; empty gives 0.
 *  \param inWhat Name of the value in the message.
 *  \return The number read.
 *  \throw Beagle::IOException If the text is not one number of the type
 *    (Beagle::detail::parseWrappedValue(): `nan`, `inf` and `-inf` are accepted
 *    for a double).
 */
template <class T>
T readStatsNumber(const Beagle::XML::Node& inNode, const std::string& inText, const char* inWhat)
{
	T lValue = 0;
	if(!inText.empty() && !detail::parseWrappedValue(inText, lValue))
		throw Beagle_IOExceptionNodeM(inNode, std::string("invalid statistics ") + inWhat + " '" + inText + "'!");
	return lValue;
}

}


void Stats::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Stats"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Stats> expected!");

	// Be sure that the types are corresponding
	std::string lIndivType = inIter->getAttribute("type");
	if((lIndivType.empty() == false) && (lIndivType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lIndivType << "' mismatch type of the statistics '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	std::string lValid = inIter->getAttribute("valid");
	clear();
	mItemMap.clear();
	if(lValid.empty() || (lValid == "yes")) {
		mValid = true;
		mID = inIter->getAttribute("id");

		mGeneration = readStatsNumber<unsigned int>(*inIter, inIter->getAttribute("generation"), "generation");
		mPopSize = readStatsNumber<unsigned int>(*inIter, inIter->getAttribute("popsize"), "popsize");

		unsigned int lSize = 0;
		for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
			if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Measure")) ++lSize;
		}
		resize(lSize);
		unsigned int lIndexMeasure = 0;
		for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
			if(lChild->getType() == Beagle::XML::eData) {
				if(lChild->getValue() == "Item") {
					std::string lKey = lChild->getAttribute("key");
					if(lKey.empty()) {
						std::ostringstream lOSS;
						lOSS << "expected a key attribute while reading a statistics item!";
						throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
					}
					Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
					if(!lChild2) {
						std::ostringstream lOSS;
						lOSS << "expected an item value while reading a statistics item!";
						throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
					}
					if(lChild2->getType() != Beagle::XML::eString) {
						std::ostringstream lOSS;
						lOSS << "expected an item value while reading a statistics item!";
						throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
					}
					if(mItemMap.find(lKey) != mItemMap.end()) {
						std::ostringstream lOSS;
						lOSS << "statistics item '" << lKey << "' given twice!";
						throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
					}
					mItemMap.insert(std::make_pair(lKey, readStatsNumber<double>(*lChild2, lChild2->getValue(), "item")));
				} else if(lChild->getValue() == "Measure") {
					(*this)[lIndexMeasure].mID = lChild->getAttribute("id");
					(*this)[lIndexMeasure].mAvg = 0.0;
					(*this)[lIndexMeasure].mStd = 0.0;
					(*this)[lIndexMeasure].mMax = 0.0;
					(*this)[lIndexMeasure].mMin = 0.0;
					for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
						if(lChild2->getType() == Beagle::XML::eData) {
							if(lChild2->getValue() == "Avg") {
								Beagle::XML::ConstIterator lChild3 = lChild2->getFirstChild();
								if(!lChild3 || (lChild3->getType() != Beagle::XML::eString))
									continue;
								else
									(*this)[lIndexMeasure].mAvg = readStatsNumber<double>(*lChild3, lChild3->getValue(), "Avg");
							} else if(lChild2->getValue() == "Std") {
								Beagle::XML::ConstIterator lChild3 = lChild2->getFirstChild();
								if(!lChild3 || (lChild3->getType() != Beagle::XML::eString))
									continue;
								else
									(*this)[lIndexMeasure].mStd = readStatsNumber<double>(*lChild3, lChild3->getValue(), "Std");
							} else if(lChild2->getValue() == "Max") {
								Beagle::XML::ConstIterator lChild3 = lChild2->getFirstChild();
								if(!lChild3 || (lChild3->getType() != Beagle::XML::eString))
									continue;
								else
									(*this)[lIndexMeasure].mMax = readStatsNumber<double>(*lChild3, lChild3->getValue(), "Max");
							} else if(lChild2->getValue() == "Min") {
								Beagle::XML::ConstIterator lChild3 = lChild2->getFirstChild();
								if(!lChild3 || (lChild3->getType() != Beagle::XML::eString))
									continue;
								else
									(*this)[lIndexMeasure].mMin = readStatsNumber<double>(*lChild3, lChild3->getValue(), "Min");
							}
						}
					}
					++lIndexMeasure;
				}
			}
		}
	} else if(lValid == "no") {
		mValid = false;
		mID.clear();
		mGeneration = 0;
		mPopSize = 0;
	} else
		throw Beagle_IOExceptionNodeM((*inIter), "bad stats validity value!");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes and content of the `Stats` element.
 *  \param ioStreamer XML streamer written to; the element is already open.
 *  \param inIndent Whether the measures are indented (items and values are
 *    written on one line each).
 *
 *  Valid stats write the attributes `id` (if not empty), `generation` and
 *  `popsize`, the items in key order and the measures in vector order, with 12
 *  significant digits; invalid stats write only `valid="no"`. See the class
 *  description for an example.
 */
void Stats::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	if(mValid) {
		if(mID.empty() == false) ioStreamer.insertAttribute("id", mID);
		ioStreamer.insertAttribute("generation", uint2str(mGeneration));
		ioStreamer.insertAttribute("popsize", uint2str(mPopSize));
		std::set<std::string> lSortedItemKey;
		for(ItemMap::const_iterator lIterMap = mItemMap.begin(); lIterMap != mItemMap.end(); ++lIterMap) {
			lSortedItemKey.insert(lIterMap->first);
		}
		for(std::set<std::string>::const_iterator lIterSet = lSortedItemKey.begin();
		    lIterSet != lSortedItemKey.end(); ++lIterSet) {
			ioStreamer.openTag("Item", false);
			ioStreamer.insertAttribute("key", *lIterSet);
			ItemMap::const_iterator lIterMap = mItemMap.find(*lIterSet);
			ioStreamer.insertStringContent(dbl2str(lIterMap->second, 12));
			ioStreamer.closeTag();
		}
		for(unsigned int i = 0; i < size(); ++i) {
			ioStreamer.openTag("Measure", inIndent);
			ioStreamer.insertAttribute("id", (*this)[i].mID);
			ioStreamer.openTag("Avg", false);
			ioStreamer.insertStringContent(dbl2str((*this)[i].mAvg, 12));
			ioStreamer.closeTag();
			ioStreamer.openTag("Std", false);
			ioStreamer.insertStringContent(dbl2str((*this)[i].mStd, 12));
			ioStreamer.closeTag();
			ioStreamer.openTag("Max", false);
			ioStreamer.insertStringContent(dbl2str((*this)[i].mMax, 12));
			ioStreamer.closeTag();
			ioStreamer.openTag("Min", false);
			ioStreamer.insertStringContent(dbl2str((*this)[i].mMin, 12));
			ioStreamer.closeTag();
			ioStreamer.closeTag();
		}
	} else
		ioStreamer.insertAttribute("valid", "no");
	Beagle_StackTraceEndM();
}
