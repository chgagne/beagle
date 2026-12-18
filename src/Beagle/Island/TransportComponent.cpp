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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Island/TransportComponent.cpp
 *  \brief  Source code of class Island::TransportComponent.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <sstream>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs the component, with no FIFO.
 *  \param inName Name of the component; the operators look for "Island-TransportComponent".
 */
Island::TransportComponent::TransportComponent(const std::string& inName) :
	Component(inName)
{ }


/*!
 *  \brief Takes up to \p inNumberToGet indices of a deme, oldest first.
 *  \param inNumberToGet Number of indices wanted.
 *  \param outIndices Indices taken, oldest first (all those kept, if fewer
 *    than wanted); cleared first.
 *  \param inDemeIndex Index of the deme.
 *
 *  The indices taken are removed from the FIFO. A deme with no FIFO gives none.
 */
void Island::TransportComponent::getIndices(const unsigned int         inNumberToGet,
                                            std::vector<unsigned int>& outIndices,
                                            const unsigned int         inDemeIndex)
{
	Beagle_StackTraceBeginM();
	outIndices.clear();
	if(inDemeIndex >= mIndices.size()) return;
	std::deque<unsigned int>& lDeque = mIndices[inDemeIndex];
	const unsigned int        lNumberToGet =
		(inNumberToGet > lDeque.size()) ? (unsigned int)lDeque.size() : inNumberToGet;
	outIndices.insert(outIndices.end(), lDeque.begin(), lDeque.begin() + lNumberToGet);
	lDeque.erase(lDeque.begin(), lDeque.begin() + lNumberToGet);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends the indices of the individuals sent by a deme to its FIFO.
 *  \param inIndices Indices to append.
 *  \param inDemeIndex Index of the deme; FIFOs are added up to it if needed.
 */
void Island::TransportComponent::insertIndices(const std::vector<unsigned int>& inIndices,
                                               const unsigned int               inDemeIndex)
{
	Beagle_StackTraceBeginM();
	if(inDemeIndex >= mIndices.size()) mIndices.resize(inDemeIndex + 1);
	std::deque<unsigned int>& lDeque = mIndices[inDemeIndex];
	lDeque.insert(lDeque.end(), inIndices.begin(), inIndices.end());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the component: one FIFO per deme of `ec.pop.size`, if registered.
 *  \param ioSystem Evolutionary system.
 *
 *  FIFOs already there (read from a milestone) are kept; missing ones are
 *  added empty. There are never fewer FIFOs after init() than before. The
 *  FIFOs also grow as needed when indices are inserted or read.
 */
void Island::TransportComponent::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::init(ioSystem);
	if(ioSystem.getRegister().isRegistered("ec.pop.size")) {
		UIntArray::Handle lPopSize =
			castHandleT<UIntArray>(ioSystem.getRegister().getEntry("ec.pop.size"));
		if(mIndices.size() < lPopSize->size()) mIndices.resize(lPopSize->size());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the component, as written by writeContent(); replaces every FIFO.
 *  \param inIter XML node of the component.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::IOException If a `Deme` child lacks `index` or `size`, an
 *    `Index` has no value, or `size` differs from the number of `Index`
 *    children.
 *
 *  Other children are ignored. A deme listed twice keeps the last list.
 */
void Island::TransportComponent::readWithSystem(Beagle::XML::ConstIterator inIter,
                                                System&                    ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::readWithSystem(inIter, ioSystem);
	mIndices.clear();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() != Beagle::XML::eData) || (lChild->getValue() != "Deme")) continue;
		if(!lChild->isDefined("index") || !lChild->isDefined("size")) {
			throw Beagle_IOExceptionNodeM(*lChild, "attributes 'index' and 'size' of tag <Deme> expected");
		}
		const unsigned int lDemeIndex = str2uint(lChild->getAttribute("index"));
		const unsigned int lSize = str2uint(lChild->getAttribute("size"));
		if(lDemeIndex >= mIndices.size()) mIndices.resize(lDemeIndex + 1);
		std::deque<unsigned int>& lDeque = mIndices[lDemeIndex];
		lDeque.clear();
		for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
			if((lChild2->getType() != Beagle::XML::eData) || (lChild2->getValue() != "Index")) continue;
			Beagle::XML::ConstIterator lNode = lChild2->getFirstChild();
			if(!lNode || (lNode->getType() != Beagle::XML::eString)) {
				throw Beagle_IOExceptionNodeM(*lChild2, "an index value is expected in tag <Index>");
			}
			lDeque.push_back(str2uint(lNode->getValue()));
		}
		if(lDeque.size() != lSize) {
			std::ostringstream lOSS;
			lOSS << "the number of indices given by attribute 'size' of tag <Deme> with index " << lDemeIndex;
			lOSS << " (" << lSize << ") does not match the number of <Index> tags (" << lDeque.size() << ")";
			throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the indices kept, one `Deme` element per deme that has any.
 *  \param ioStreamer XML streamer.
 *  \param inIndent Whether XML output should be indented.
 */
void Island::TransportComponent::writeContent(Beagle::XML::Streamer& ioStreamer,
                                              bool                   inIndent) const
{
	Beagle_StackTraceBeginM();
	for(unsigned int i = 0; i < mIndices.size(); ++i) {
		if(!mIndices[i].empty()) {
			ioStreamer.openTag("Deme", inIndent);
			ioStreamer.insertAttribute("index", uint2str(i));
			ioStreamer.insertAttribute("size", uint2str((unsigned int)mIndices[i].size()));
			for(unsigned int j = 0; j < mIndices[i].size(); ++j) {
				ioStreamer.openTag("Index", false);
				ioStreamer.insertStringContent(uint2str(mIndices[i][j]));
				ioStreamer.closeTag();
			}
			ioStreamer.closeTag();
		}
	}
	Beagle_StackTraceEndM();
}
