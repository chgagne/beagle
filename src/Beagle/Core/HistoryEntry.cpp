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
 *  \file   Beagle/Core/HistoryEntry.cpp
 *  \brief  Source code of class HistoryEntry.
 *  \author Alexandre Devert
 */

#include "Beagle/Core.hpp"
#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs an empty entry: generation 0, variation 0, no parents, no
 *    operation and no individual; read() fills it.
 */
HistoryEntry::HistoryEntry() :
	mGeneration(0),
	mIndividualVar(0)
{ }


/*!
 *  \brief Constructs an entry for a first operation.
 *  \param inParents History pairs of the parents.
 *  \param inOpName Name of the operator.
 *  \param inAction Name of the action.
 *
 *  The generation and the variation are 0; Beagle::History::trace() sets them
 *  next.
 */
HistoryEntry::HistoryEntry(const std::vector<HistoryID>& inParents,
                           const std::string&            inOpName,
                           const std::string&            inAction) :
	mParents(inParents),
	mActions(1, inAction),
	mOpNames(1, inOpName),
	mGeneration(0),
	mIndividualVar(0)
{ }


/*!
 *  \brief Reads the entry from an `Entry` element.
 *  \param inIter XML iterator on the element.
 *  \throw Beagle::IOException If the element is not `Entry`, if `var` or
 *    `generation` is missing, if a `Parent` child has no `id` or no `var`, or
 *    if one of these attributes is not a non-negative integer (read strictly
 *    since 4.0: "-1" gave 4294967295 and "x" gave 0).
 *
 *  Replaces the parents and operations with the `Parent` and `Operations` children
 *  (an absent `action` or `opname` attribute reads as an empty string); other
 *  children are ignored. The stored individual is not changed.
 */
namespace
{

/*!
 *  \brief Reads an attribute of a history entry as a non-negative integer, strictly.
 *  \param inNode Element of the attribute, named in the message.
 *  \param inText Text of the attribute, not empty.
 *  \param inName Name of the attribute, in the message.
 *  \return The value read.
 *  \throw Beagle::IOException If the text is not one integer from 0 to 2^32 - 1
 *    (Beagle::detail::parseWrappedValue()).
 */
unsigned int readHistoryNumber(const Beagle::XML::Node& inNode, const std::string& inText, const char* inName)
{
	unsigned int lValue = 0;
	if(!detail::parseWrappedValue(inText, lValue))
		throw Beagle_IOExceptionNodeM(inNode, std::string("invalid attribute '") + inName + "' value '" + inText + "' (a non-negative integer is expected)!");
	return lValue;
}

}


void HistoryEntry::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Entry"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Entry> expected!");

	std::string lIndividualVarText = inIter->getAttribute("var");
	if(lIndividualVarText.empty())
		throw Beagle_IOExceptionNodeM(*inIter, "attribute 'var' of the tag <Entry> expected!");
	else
		mIndividualVar = readHistoryNumber(*inIter, lIndividualVarText, "var");

	std::string lGenerationText = inIter->getAttribute("generation");
	if(lGenerationText.empty())
		throw Beagle_IOExceptionNodeM(*inIter, "attribute 'generation' of the tag <Entry> expected!");
	else
		mGeneration = readHistoryNumber(*inIter, lGenerationText, "generation");

	mParents.clear();
	mActions.clear();
	mOpNames.clear();

	for(Beagle::XML::ConstIterator lChild(inIter->getFirstChild()); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			if(lChild->getValue() == "Parent") {
				if(lChild->getAttribute("id").empty() || lChild->getAttribute("var").empty())
					throw Beagle_IOExceptionNodeM(*lChild, "attributes 'id' and 'var' of the tag <Parent> expected!");
				unsigned int lHistoryId = readHistoryNumber(*lChild, lChild->getAttribute("id"), "id");
				unsigned int lHistoryVar = readHistoryNumber(*lChild, lChild->getAttribute("var"), "var");
				mParents.push_back(HistoryID(lHistoryId, lHistoryVar));
			} else if(lChild->getValue() == "Operations") {
				mActions.push_back(lChild->getAttribute("action"));
				mOpNames.push_back(lChild->getAttribute("opname"));
			}
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the entry as an `Entry` element (see the class description).
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented.
 *
 *  The stored individual is not written.
 */
void HistoryEntry::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag("Entry", inIndent);
	ioStreamer.insertAttribute("var", uint2str(mIndividualVar));
	ioStreamer.insertAttribute("generation", uint2str(mGeneration));

	for(unsigned int i = 0; i < mParents.size(); ++i) {
		ioStreamer.openTag("Parent", inIndent);
		ioStreamer.insertAttribute("id", uint2str(mParents[i].getID()));
		ioStreamer.insertAttribute("var", uint2str(mParents[i].getVar()));
		ioStreamer.closeTag();
	}

	for(unsigned int i = 0; i < mOpNames.size(); ++i) {
		ioStreamer.openTag("Operations", inIndent);
		ioStreamer.insertAttribute("action", mActions[i]);
		ioStreamer.insertAttribute("opname", mOpNames[i]);
		ioStreamer.closeTag();
	}

	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}
