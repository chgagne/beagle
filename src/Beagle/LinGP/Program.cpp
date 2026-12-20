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
 *  \file   Beagle/LinGP/Program.cpp
 *  \brief  Implementation of the type LinGP::Program.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 */

#include <algorithm>

#include "Beagle/LinGP.hpp"

using namespace Beagle;


namespace
{

/*
 *  Puts a program, its index and an execution index of 0 in a linear GP
 *  context for the length of a scope, and restores the previous genotype,
 *  genotype index and execution index when the scope ends, also when an
 *  exception goes through. The programs are exchanged with
 *  LinGP::Context::swapGenotypeHandle(), so no reference count changes.
 */
class ProgramScope
{
public:
	ProgramScope(Beagle::LinGP::Context& ioContext, Beagle::LinGP::Program::Handle& ioProgram, unsigned int inIndex) :
		mContext(ioContext),
		mProgram(ioProgram),
		mOldIndex(ioContext.getGenotypeIndex()),
		mOldExecIndex(ioContext.getExecIndex())
	{
		mContext.setGenotypeIndex(inIndex);
		mContext.swapGenotypeHandle(mProgram);
	}

	~ProgramScope()
	{
		mContext.setExecIndex(mOldExecIndex);
		mContext.setGenotypeIndex(mOldIndex);
		mContext.swapGenotypeHandle(mProgram);
	}

	ProgramScope(const ProgramScope&) = delete;
	ProgramScope& operator=(const ProgramScope&) = delete;

private:
	Beagle::LinGP::Context&         mContext;       // Context changed.
	Beagle::LinGP::Program::Handle& mProgram;       // The program put in, then the context's previous genotype.
	unsigned int                    mOldIndex;      // Context's previous genotype index.
	unsigned int                    mOldExecIndex;  // Context's previous execution index.
};

}


/*!
 *  \brief Constructs a program of \p inSize instructions, all NULL handles.
 *  \param inSize Number of instructions; the caller fills them before the program
 *    is used.
 */
LinGP::Program::Program(unsigned int inSize) :
	std::vector<Beagle::UncountedPointerT<Beagle::LinGP::Instruction, Beagle::LinGP::Instruction::Handle>>(inSize)
{ }


/*!
 *  \brief Makes this program a copy of another one.
 *  \param inOriginal Program copied; it must be a Beagle::LinGP::Program.
 *  \param ioSystem Evolutionary system; unused.
 *
 *  Copies the instruction handles, not the instructions (see the class
 *  description).
 */
void LinGP::Program::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const LinGP::Program& lOriginal = castObjectT<const LinGP::Program&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the genotype.
 *  \return `LinGP-Program`, its factory alias and the `type` attribute of its XML element.
 */
const std::string& LinGP::Program::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("LinGP-Program");
	return lName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Runs the program, starting with its first instruction.
 *  \param ioContext Linear GP context; its individual must hold this program.
 *  \throw Beagle::ObjectException If the program is empty, or if it is not one of
 *    the genotypes of the context's individual.
 *  \throw Beagle::RunTimeException If the context has no individual (Debug builds,
 *    from Beagle::Context::getIndividual(); 4.0.0 threw a Beagle::AssertException).
 *
 *  Steps:
 *  1. Finds the index of this program in the context's individual, by address.
 *  2. Makes this program the context's current genotype (handle and index),
 *     saving the previous ones.
 *  3. Saves the execution index, sets it to 0 and the execution count to 1,
 *     and executes the first instruction. The instructions continue the
 *     program themselves (see Beagle::LinGP::Instruction), and the call
 *     returns when the last one returns.
 *  4. Restores the execution index and the previous current genotype (handle
 *     and index), also when an instruction throws.
 *
 *  The execution count is reset at the start of each call, so the execution
 *  limit (Beagle::LinGP::Context::setExecLimit(), 0 for no limit) bounds the
 *  number of instructions executed by this interpretation, the first one
 *  included; after the call the count holds that number. A message is logged at
 *  the verbose level, and the individual and the first instruction's name at the
 *  debug level.
 */
void LinGP::Program::interpret(LinGP::Context& ioContext)
{
	if(empty()) throw Beagle_ObjectExceptionM("Could not interpret, program is empty!");
	const Individual& lIndiv = ioContext.getIndividual();
	unsigned int      lProgramIndex = 0;
	for(; lProgramIndex < lIndiv.size(); lProgramIndex++) {
		if(this == lIndiv[lProgramIndex].getPointer()) break;
	}
	if(lProgramIndex == lIndiv.size())
		throw Beagle_ObjectExceptionM("Interpreted Program is not in the actual individual of the context!");

	// The scope holds the context's previous genotype in lProgram while this one runs.
	Program::Handle lProgram(this);
	ProgramScope    lScope(ioContext, lProgram, lProgramIndex);
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Interpreting the ") + uint2ordinal(lProgramIndex + 1) +
			std::string(" linear program of the ") + uint2ordinal(ioContext.getIndividualIndex() + 1) +
			std::string(" individual"));
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioContext.getIndividual());
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the linear program first instruction '") +
			(*this)[0]->getName() + "'");
	ioContext.setExecIndex(0);
	ioContext.setExecCount(1);
	(*this)[0]->execute(ioContext);
}


/*!
 *  \brief Tests whether two programs hold the same instruction instances.
 *  \param inRightObj Program compared with this one.
 *  \return True if both have the same length and, at each position, handles to
 *    the same instruction object; false otherwise.
 *
 *  The handles are compared by address, not with
 *  Beagle::LinGP::Instruction::isEqual(): two programs whose instructions have
 *  private instances (see the class description) are equal only if they share
 *  those instances, for example after a copy.
 */
bool LinGP::Program::isEqual(const Object& inRightObj) const
{
	const LinGP::Program& lRightProgram = castObjectT<const LinGP::Program&>(inRightObj);
	if(size() != lRightProgram.size()) return false;
	return std::equal(begin(), end(), lRightProgram.begin());
}


/*!
 *  \brief Reads a program from its `Genotype` element.
 *  \param inIter XML element of the genotype.
 *  \param ioContext Context of the reading; it must be a Beagle::LinGP::Context,
 *    and its genotype index selects the instruction set used.
 *  \throw Beagle::IOException If the element is not `Genotype`, its `type` is
 *    present and not `LinGP-Program`, the super set has no instruction set for
 *    the genotype index, a child is not an element, or a child names no
 *    instruction of the instruction set.
 *  \throw Beagle::RunTimeException If the system has no component named
 *    `LinGP-InstructionSuperSet`.
 *
 *  Clears the program, then, for each child element, looks up the instruction
 *  of that name in instruction set number `ioContext.getGenotypeIndex()` of the
 *  instruction super set, appends the handle returned by its giveReference(),
 *  and calls read() on that handle with the child element. The `size` attribute
 *  is ignored. Beagle::Individual sets the genotype index before reading each
 *  genotype.
 */
void LinGP::Program::readWithContext(Beagle::XML::ConstIterator inIter, Beagle::Context& ioContext)
{
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Genotype")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Genotype> expected!");
	}
	std::string lGenotypeType = inIter->getAttribute("type");
	if((lGenotypeType.empty() == false) && (lGenotypeType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lGenotypeType << "' mismatch type of the genotype '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	LinGP::Context&                    lLinGPContext = castObjectT<LinGP::Context&>(ioContext);
	LinGP::InstructionSuperSet::Handle lInsSS =
		castHandleT<LinGP::InstructionSuperSet>(lLinGPContext.getSystem().getComponent("LinGP-InstructionSuperSet"));
	if(ioContext.getGenotypeIndex() >= lInsSS->getInstructionSets().size()) {
		std::ostringstream lOSS;
		lOSS << "no instruction set for program " << (ioContext.getGenotypeIndex() + 1);
		lOSS << ": the instruction super set has " << lInsSS->getInstructionSets().size() << " instruction sets";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	LinGP::InstructionSet::Handle lInstructionSet = lInsSS->getInstructionSets()[ioContext.getGenotypeIndex()];

	clear();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() != Beagle::XML::eData)
			throw Beagle_IOExceptionNodeM(*lChild, "tag expected!");

		LinGP::Instruction::Handle lInstruction =
			lInstructionSet->getInstructionByName(lChild->getValue());
		if(lInstruction == NULL) {
			std::ostringstream lOSS;
			lOSS << "no instruction named '" << lChild->getValue();
			lOSS << "' found in the instruction set";
			throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
		}
		push_back(lInstruction->giveReference(lLinGPContext));
		back()->read(lChild);
	}
}


/*!
 *  \brief Writes the `size` attribute and the instructions of the program.
 *  \param ioStreamer XML streamer written to, inside the `Genotype` element
 *    opened by Beagle::Genotype::write().
 *  \param inIndent Whether the output is indented.
 */
void LinGP::Program::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	ioStreamer.insertAttribute("size", uint2str(size()));
	for(unsigned int i = 0; i < size(); ++i) (*this)[i]->write(ioStreamer, inIndent);
}
