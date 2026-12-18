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
 *  \file   Beagle/LinGP/InstructionInline.hpp
 *  \brief  Implementation of the inline methods of LinGP::Instruction.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Defines Beagle::LinGP::Instruction::execNextInstruction() and
 *  Beagle::LinGP::Instruction::execInstruction(), which need the complete
 *  Beagle::LinGP::Context and Beagle::LinGP::Program types.
 */

#ifndef Beagle_LinGP_InstructionInline_hpp
#define Beagle_LinGP_InstructionInline_hpp

#include "Beagle/LinGP/Program.hpp"
#include "Beagle/LinGP/Context.hpp"
#include "Beagle/LinGP/Instruction.hpp"


/*!
 *  \brief Executes the instruction that follows the current one.
 *  \param ioContext Linear GP context of the interpretation.
 *
 *  Does nothing, with a debug log message, if the current instruction (the
 *  context's execution index) is the last of the program, or if an execution
 *  limit is set (not 0) and the execution count has reached it. Otherwise
 *  increments the execution index and the execution count, executes the
 *  instruction at the new index, and restores the execution index when it
 *  returns; the count is not restored. See Beagle::LinGP::Instruction for the
 *  execution model.
 */
inline void Beagle::LinGP::Instruction::execNextInstruction(LinGP::Context& ioContext)
{
	if((ioContext.getExecIndex() + 1) >= ioContext.getGenotype().size()) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"End of program reached");
		return;
	}
	if((ioContext.getExecLimit() != 0) &&
	   (ioContext.getExecCount() >= ioContext.getExecLimit())) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"Maximum number of instruction executions reached");
		return;
	}

	unsigned int lActualExecIndex = ioContext.getExecIndex();
	ioContext.setExecIndex(lActualExecIndex + 1);
	ioContext.setExecCount(ioContext.getExecCount() + 1);
	ioContext.getGenotype()[lActualExecIndex + 1]->execute(ioContext);
	ioContext.setExecIndex(lActualExecIndex);
}


/*!
 *  \brief Executes the instruction at a given index of the program: a jump.
 *  \param inIndex Index of the instruction to execute, forward or backward.
 *  \param ioContext Linear GP context of the interpretation.
 *
 *  Does nothing, with a debug log message, if \p inIndex is past the last
 *  instruction, or if an execution limit is set (not 0) and the execution count
 *  has reached it. Otherwise sets the execution index to \p inIndex, increments
 *  the execution count, executes the instruction, and restores the previous
 *  execution index when it returns; the count is not restored.
 */
inline void Beagle::LinGP::Instruction::execInstruction(unsigned int    inIndex,
                                                        LinGP::Context& ioContext)
{
	if(inIndex >= ioContext.getGenotype().size()) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"End of program reached");
		return;
	}
	if((ioContext.getExecLimit() != 0) &&
	   (ioContext.getExecCount() >= ioContext.getExecLimit())) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"Maximum number of instruction executions reached");
		return;
	}

	unsigned int lActualExecIndex = ioContext.getExecIndex();
	ioContext.setExecIndex(inIndex);
	ioContext.setExecCount(ioContext.getExecCount() + 1);
	ioContext.getGenotype()[inIndex]->execute(ioContext);
	ioContext.setExecIndex(lActualExecIndex);
}


#endif // Beagle_LinGP_InstructionInline_hpp
