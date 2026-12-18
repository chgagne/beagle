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
 *  \file   Beagle/Core/Map.cpp
 *  \brief  Source code of class Map.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Tests whether two maps hold the same keys with equal objects.
 *  \param inRightObj Map to compare with; must be a Beagle::Map.
 *  \return True if both maps have the same size and their entries, taken in
 *    iteration order, are pairwise equal by Beagle::IsEqualMapPairPredicate (same
 *    key, objects both null or equal by Beagle::Object::isEqual()); false
 *    otherwise.
 *  \throw Beagle::BadCastException In builds without BEAGLE_NDEBUG, if
 *    \p inRightObj is not a Beagle::Map.
 *
 *  The entries are compared in iteration order, which is the key order with the
 *  `std::map` base that is compiled (see the class description).
 */
bool Map::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Map& lRightMap = castObjectT<const Map&>(inRightObj);
	if(size() != lRightMap.size()) return false;
	return std::equal(begin(), end(), lRightMap.begin(), IsEqualMapPairPredicate());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this map comes before another in lexicographic order.
 *  \param inRightObj Map to compare with; must be a Beagle::Map.
 *  \return True if this map is less than \p inRightObj, false otherwise.
 *  \throw Beagle::BadCastException In builds without BEAGLE_NDEBUG, if
 *    \p inRightObj is not a Beagle::Map.
 *
 *  Both maps are taken in increasing key order and compared entry by entry with
 *  std::lexicographical_compare() and Beagle::IsLessMapPairPredicate (by key, then
 *  by object). The first differing entry decides; if one map is a prefix of the
 *  other, the shorter one is less.
 */
bool Map::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Map& lRightMap = castObjectT<const Map&>(inRightObj);
#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP) | defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	typedef std::map<std::string, Object::Handle, std::less<std::string>> RBTreeMap;
	RBTreeMap                                                             lLeftRBTMap, lRightRBTMap;
	for(const_iterator lIter = begin(); lIter != end(); ++lIter) {
		lLeftRBTMap[lIter->first] = lIter->second;
	}
	for(const_iterator lIter = lRightMap.begin(); lIter != lRightMap.end(); ++lIter) {
		lRightRBTMap[lIter->first] = lIter->second;
	}
	return std::lexicographical_compare(lLeftRBTMap.begin(),
	                                    lLeftRBTMap.end(),
	                                    lRightRBTMap.begin(),
	                                    lRightRBTMap.end(),
	                                    IsLessMapPairPredicate());
#else // defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP) | defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	return std::lexicographical_compare(begin(),
	                                    end(),
	                                    lRightMap.begin(),
	                                    lRightMap.end(),
	                                    IsLessMapPairPredicate());
#endif // defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP) | defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the values of the map's existing entries from a `Map` element.
 *  \param inIter XML iterator on the `Map` element.
 *  \throw Beagle::IOException If the node is not a `Map` element, if an `Entry`
 *    has no `key` attribute, or if its key is not already in the map or holds a
 *    NULL handle.
 *
 *  For each `Entry` child, calls the read() method of the object already held
 *  under its key with the first child of the `Entry`; the object's type therefore
 *  comes from the map, not from the XML. Children with another tag are skipped,
 *  and keys of the map that have no `Entry` keep their value. The map must be
 *  filled (with non-null handles) before it is read.
 */
void Map::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Map"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Map> expected!");

	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Entry")) {
			const std::string& lKey = lChild->getAttribute("key");
			if(lKey.empty())
				throw Beagle_IOExceptionNodeM(*lChild, "no key attribute for actual entry!");
			iterator lIterMap = find(lKey);
			if(lIterMap == end()) {
				std::ostringstream lOSS;
				lOSS << "entry '" << lKey << "' doesn't exist in current map!" << std::flush;
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			if(lIterMap->second == NULL) {
				std::ostringstream lOSS;
				lOSS << "entry '" << lKey << "' of the current map holds no object to read into!" << std::flush;
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
			lIterMap->second->read(lChild2);
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the map as a `Map` element, one `Entry` per key in increasing key order.
 *  \param ioStreamer XML streamer to write the map into.
 *  \param inIndent Whether the output is indented.
 *
 *  Each value is written by its own write() inside its `Entry`; every handle of
 *  the map must be non-null.
 */
void Map::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Map", inIndent);
#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP) | defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	typedef std::map<std::string, Object::Handle, std::less<std::string>> RBTreeMap;
	RBTreeMap                                                             lRBTMap;
	for(const_iterator lIter = begin(); lIter != end(); ++lIter) {
		lRBTMap[lIter->first] = lIter->second;
	}
	for(RBTreeMap::const_iterator lIter = lRBTMap.begin(); lIter != lRBTMap.end(); ++lIter) {
		ioStreamer.openTag("Entry", inIndent);
		ioStreamer.insertAttribute("key", lIter->first);
		lIter->second->write(ioStreamer, inIndent);
		ioStreamer.closeTag();
	}
#else // defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP) | defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	for(const_iterator lIter = begin(); lIter != end(); ++lIter) {
		ioStreamer.openTag("Entry", inIndent);
		ioStreamer.insertAttribute("key", lIter->first);
		lIter->second->write(ioStreamer, inIndent);
		ioStreamer.closeTag();
	}
#endif // defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP) | defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
