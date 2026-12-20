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
 *  \file   Beagle/LinGP/InstructionSuperSet.cpp
 *  \brief  Implementation of the type LinGP::InstructionSuperSet.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 */

#include "Beagle/LinGP.hpp"

using namespace Beagle;


/*!
 *  \brief Initializes the super set: marks the instructions of its sets (ownSetInstructions()).
 *  \param ioSystem System that holds the super set.
 *
 *  Called by Beagle::System::initComponents(), after the configuration is read
 *  and before the first program is built.
 */
void LinGP::InstructionSuperSet::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::init(ioSystem);
	ownSetInstructions(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Records the instructions of every set in the System's owner of uncounted objects.
 *  \param ioSystem System that holds the super set; its
 *    Beagle::System::getUncountedOwner() receives the instructions.
 *
 *  Each instruction not yet owned for \p ioSystem is marked with
 *  Beagle::Object::addUncountedOwner() and recorded: the programs then hold it
 *  without counting, and the System releases it when it is destroyed (see the
 *  class description, Ownership of the instructions). An instruction that
 *  cannot be marked stays counted. Called by init(); call it outside parallel
 *  regions.
 */
void LinGP::InstructionSuperSet::ownSetInstructions(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::UncountedOwner& lOwner = ioSystem.getUncountedOwner();
	for(unsigned int i = 0; i < mInstructionSets.size(); ++i) {
		if(mInstructionSets[i] == NULL) continue;
		LinGP::InstructionSet& lSet = *mInstructionSets[i];
		for(unsigned int j = 0; j < lSet.size(); ++j) lOwner.own(lSet[j].getPointer());
	}
	Beagle_StackTraceEndM();
}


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
 *  \brief Checks that the super set can serve individuals of a number of programs.
 *  \param inNumberPrograms Number of programs per individual.
 *  \throw Beagle::RunTimeException If the super set has fewer than
 *    \p inNumberPrograms instruction sets, or one of the first \p inNumberPrograms
 *    sets is empty.
 *
 *  The initialization and mutation operators call it before drawing
 *  instructions from the sets.
 */
void LinGP::InstructionSuperSet::checkInstructionSets(unsigned int inNumberPrograms) const
{
	if(mInstructionSets.size() < inNumberPrograms) {
		std::ostringstream lOSS;
		lOSS << inNumberPrograms << " programs per individual, but the instruction super set has ";
		lOSS << mInstructionSets.size() << " instruction sets";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	for(unsigned int i = 0; i < inNumberPrograms; ++i) {
		if(mInstructionSets[i]->empty()) {
			std::ostringstream lOSS;
			lOSS << "instruction set " << (i + 1) << " is empty: no instruction to draw for program " << (i + 1);
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
	}
}


/*!
 *  \brief Reads the state of the instruction sets from a `LinGP-InstructionSuperSet` element.
 *  \param inIter XML element of the super set.
 *  \param ioSystem System that holds the super set (unused).
 *  \throw Beagle::IOException If the element is not `LinGP-InstructionSuperSet`, or it
 *    has more `InstructionSet` children than the super set has sets.
 *
 *  Gives the \e k-th `InstructionSet` child to
 *  Beagle::LinGP::InstructionSet::read() of the \e k-th set; other children are
 *  skipped, and sets without a child element are left unchanged. Sets are not
 *  created or removed.
 */
void LinGP::InstructionSuperSet::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName()))
		throw Beagle_IOExceptionNodeM((*inIter), "tag <" + getName() + "> expected!");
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
 *  \brief Writes the super set as a `LinGP-InstructionSuperSet` element holding its sets.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 */
void LinGP::InstructionSuperSet::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	ioStreamer.openTag(getName(), inIndent);
	for(unsigned int i = 0; i < mInstructionSets.size(); i++) {
		mInstructionSets[i]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
}
