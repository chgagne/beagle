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
 *  \file   Beagle/Core/HistoryTrace.cpp
 *  \brief  Source code of class HistoryTrace.
 *  \author Alexandre Devert
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a trace of \p inN entries, with deme 0 and no ID (eDummyID).
 *  \param inN Number of entries.
 *  \param inModel Handle copied into each entry slot (the entries share it).
 */
HistoryTrace::HistoryTrace(unsigned int inN, HistoryEntry::Handle inModel) :
	HistoryEntry::Bag(inN, inModel),
	mDemeID(0),
	mIndividualID(HistoryID::eDummyID)
{ }


/*!
 *  \brief Reads the trace from a `Trace` element.
 *  \param inIter XML iterator on the element.
 *  \throw Beagle::IOException If the element is not `Trace`, if `deme` is missing,
 *    or if an element child is not a valid `Entry`.
 *
 *  Empties the trace, reads `deme` and `id` (an absent `id` gives
 *  Beagle::HistoryID::eDummyID), then reads each element child as a
 *  Beagle::HistoryEntry, in order; comments and text are skipped.
 */
void HistoryTrace::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();

	clear();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Trace"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Trace> expected!");

	std::string lDemeIDText = inIter->getAttribute("deme");
	if(lDemeIDText.empty())
		throw Beagle_IOExceptionNodeM(*inIter, "attribute 'deme' of the tag <Trace> expected!");
	else
		mDemeID = str2uint(lDemeIDText);

	std::string lIndividualIDText = inIter->getAttribute("id");
	if(lIndividualIDText.empty())
		mIndividualID = HistoryID::eDummyID;
	else
		mIndividualID = str2uint(lIndividualIDText);

	for(Beagle::XML::ConstIterator lChild(inIter->getFirstChild()); lChild; ++lChild) {
		if(lChild->getType() != Beagle::XML::eData) continue;
		HistoryEntry::Handle lHistoryEntry = new HistoryEntry();
		lHistoryEntry->read(lChild);
		push_back(lHistoryEntry);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the trace as a `Trace` element (see the class description).
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented.
 */
void HistoryTrace::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Trace", inIndent);
	ioStreamer.insertAttribute("deme", uint2str(mDemeID));
	if(mIndividualID != HistoryID::eDummyID) {
		ioStreamer.insertAttribute("id", uint2str(mIndividualID));
	}
	for(unsigned int i = 0; i < size(); ++i) {
		at(i)->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
