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
 *  \file   Beagle/LinGP/InstructionSet.cpp
 *  \brief  Implementation of the type LinGP::InstructionSet.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 */

#include "Beagle/LinGP.hpp"

using namespace Beagle;


/*!
 *  \brief Returns the instruction of a given name.
 *  \param inName Name of the instruction.
 *  \return Handle to the instruction of the set, or a NULL handle if the set has
 *    no instruction of that name.
 */
LinGP::Instruction::Handle LinGP::InstructionSet::getInstructionByName(std::string inName) const
{
	Map::const_iterator lMapIter = mNameLUT.find(inName);
	if(lMapIter == mNameLUT.end()) return LinGP::Instruction::Handle(NULL);
	return castHandleT<LinGP::Instruction>(lMapIter->second);
}


/*!
 *  \brief Registers the parameters of every instruction of the set.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::LinGP::Instruction::registerParams() on each instruction, in
 *  insertion order.
 */
void LinGP::InstructionSet::registerParams(System& ioSystem)
{
	for(unsigned int i = 0; i < size(); i++) (*this)[i]->registerParams(ioSystem);
}


/*!
 *  \brief Appends an instruction to the set and to its look-up table.
 *  \param inInstruction Instruction inserted.
 *  \throw Beagle::AssertException If \p inInstruction is NULL (Debug builds).
 *  \throw Beagle::RunTimeException If the set already has an instruction of the
 *    same name.
 */
void LinGP::InstructionSet::insert(LinGP::Instruction::Handle inInstruction)
{
	Beagle_NonNullPointerAssertM(inInstruction);
	if(mNameLUT.find(inInstruction->getName()) != mNameLUT.end()) {
		std::string lMessage = "An instruction named '";
		lMessage += inInstruction->getName();
		lMessage += "' is already in the instruction set.";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	mNameLUT[inInstruction->getName()] = inInstruction;
	(*this).push_back(inInstruction);
}


/*!
 *  \brief Draws an instruction of the set uniformly at random.
 *  \param ioSystem System whose randomizer is used.
 *  \return Handle to the instruction drawn (the set's instance, not the result of
 *    giveReference()), or a NULL handle if the set is empty.
 */
LinGP::Instruction::Handle
LinGP::InstructionSet::selectRandomInstruction(System& ioSystem) const
{
	if(empty()) return LinGP::Instruction::Handle(NULL);
	return (*this)[ioSystem.getRandomizer().rollInteger(0, size() - 1)];
}


/*!
 *  \brief Reads the state of the set's instructions from an `InstructionSet` element.
 *  \param inIter XML element of the set.
 *  \throw Beagle::IOException If the element is not `InstructionSet`, or a child
 *    element names no instruction of the set.
 *
 *  For each child element, calls read() on the instruction of that name; the
 *  set's content and order are not changed. Non-element children are skipped.
 */
void LinGP::InstructionSet::read(Beagle::XML::ConstIterator inIter)
{
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "InstructionSet"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <InstructionSet> expected!");
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			Instruction::Handle lInstruction = getInstructionByName(lChild->getValue());
			if(lInstruction == NULL) {
				std::ostringstream lOSS;
				lOSS << "Instruction '" << lChild->getValue();
				lOSS << "' is not in the instruction set!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			lInstruction->read(lChild);
		}
	}
}


/*!
 *  \brief Writes the set as an `InstructionSet` element holding its instructions.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 */
void LinGP::InstructionSet::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	ioStreamer.openTag("InstructionSet", inIndent);
	for(unsigned int i = 0; i < size(); i++) (*this)[i]->write(ioStreamer, inIndent);
	ioStreamer.closeTag();
}
