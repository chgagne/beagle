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
 *  \file   Beagle/LinGP/Instruction.cpp
 *  \brief  Implementation of the type LinGP::Instruction.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 */

#include "Beagle/LinGP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an instruction with the given name.
 *  \param inName Name of the instruction: its key in an instruction set and its
 *    XML tag; it must be unique within a set.
 */
LinGP::Instruction::Instruction(const char* inName) :
	mName(inName)
{ }


/*!
 *  \brief Constructs an instruction with the given name.
 *  \param inName Name of the instruction: its key in an instruction set and its
 *    XML tag; it must be unique within a set.
 */
LinGP::Instruction::Instruction(std::string inName) :
	mName(inName)
{ }


/*!
 *  \brief Returns the handle to put in a program for an occurrence of this instruction.
 *  \param ioContext Linear GP context; unused here.
 *  \return Handle to this instruction itself, so that programs share the instance.
 *
 *  Called by the initialization and mutation operators and when a program is
 *  read. An instruction with per-occurrence state overrides it to return a new
 *  instance (see the class description).
 */
LinGP::Instruction::Handle LinGP::Instruction::giveReference(LinGP::Context& /*ioContext*/)
{
	return LinGP::Instruction::Handle(this);
}


/*!
 *  \brief Registers the instruction's parameters; registers nothing here.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Called for each instruction by Beagle::LinGP::InstructionSet::registerParams()
 *  when the system registers the parameters of its components.
 */
void LinGP::Instruction::registerParams(System& /*ioSystem*/)
{ }


/*!
 *  \brief Tests whether two instructions have the same name.
 *  \param inRightObj Instruction compared with this one.
 *  \return True if the names are equal, false otherwise.
 *
 *  Beagle::LinGP::Program::isEqual() does not call it: programs compare their
 *  instruction handles.
 */
bool LinGP::Instruction::isEqual(const Object& inRightObj) const
{
	const LinGP::Instruction& lRightInstruction = castObjectT<const LinGP::Instruction&>(inRightObj);
	return mName == lRightInstruction.mName;
}


/*!
 *  \brief Reads the instruction's element; checks only its tag.
 *  \param inIter XML element of the instruction.
 *  \throw Beagle::IOException If the node is not an element or its tag is not the
 *    instruction's name.
 */
void LinGP::Instruction::read(Beagle::XML::ConstIterator inIter)
{
	if(inIter->getType() != Beagle::XML::eData)
		throw Beagle_IOExceptionNodeM(*inIter, "tag expected!");

	if(inIter->getValue() != mName) {
		std::ostringstream lOSS;
		lOSS << "tag <" << mName << "> expected, but ";
		lOSS << "got tag <" << inIter->getValue() << "> instead!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
}


/*!
 *  \brief Writes the instruction as an empty element named after it, such as `<Add/>`.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 */
void LinGP::Instruction::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	ioStreamer.openTag(mName, inIndent);
	ioStreamer.closeTag();
}
