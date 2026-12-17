/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/LinGP/InstructionSuperSet.cpp
 *  \brief  Implementation of the type LinGP::InstructionSuperSet.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 */

#include "Beagle/LinGP.hpp"

using namespace Beagle;


/*!
 *  \brief Registers the parameters of the instructions of every set.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::LinGP::InstructionSet::registerParams() on each set, in order.
 *  The system calls it once, when it registers the parameters of its components.
 */
void LinGP::InstructionSuperSet::registerParams(System& ioSystem)
{
	for(unsigned int i = 0; i < mInstructionSets.size(); i++) {
		mInstructionSets[i]->registerParams(ioSystem);
	}
}


/*!
 *  \brief Appends an instruction set; the set gets the next program index.
 *  \param inInstructionSet Instruction set appended; it is not checked for NULL.
 */
void LinGP::InstructionSuperSet::insert(LinGP::InstructionSet::Handle inInstructionSet)
{
	mInstructionSets.push_back(inInstructionSet);
}

/*!
 *  \brief Reads the state of the instruction sets from an `InstructionSuperSet` element.
 *  \param inIter XML element of the super set.
 *  \throw Beagle::IOException If the element is not `InstructionSuperSet`, or it
 *    has more `InstructionSet` children than the super set has sets.
 *
 *  Gives the \e k-th `InstructionSet` child to
 *  Beagle::LinGP::InstructionSet::read() of the \e k-th set; other children are
 *  skipped, and sets without a child element are left unchanged. Sets are not
 *  created or removed.
 */
void LinGP::InstructionSuperSet::read(Beagle::XML::ConstIterator inIter)
{
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "InstructionSuperSet"))
		throw Beagle_IOExceptionNodeM((*inIter), "tag <InstructionSuperSet> expected!");
	unsigned int lPSIndex = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "InstructionSet")) {
			if(lPSIndex >= mInstructionSets.size()) {
				std::ostringstream lOSS;
				lOSS << "more <InstructionSet> tags than the " << mInstructionSets.size();
				lOSS << " instruction sets of the super set!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			mInstructionSets[lPSIndex++]->read(lChild);
		}
	}
}


/*!
 *  \brief Writes the super set as an `InstructionSuperSet` element holding its sets.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the `InstructionSuperSet` tag is indented; the sets
 *    are always written indented.
 */
void LinGP::InstructionSuperSet::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	ioStreamer.openTag("InstructionSuperSet", inIndent);
	for(unsigned int i = 0; i < mInstructionSets.size(); i++) {
		mInstructionSets[i]->write(ioStreamer);
	}
	ioStreamer.closeTag();
}
