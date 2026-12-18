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
 *  \file   Beagle/LinGP/MutationOp.cpp
 *  \brief  Source code of class LinGP::MutationOp.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 */

#include <algorithm>
#include <string>

#include "Beagle/LinGP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a linear GP mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability;
 *    the XML attribute `mutationpb` can replace it.
 *  \param inInstructMutatePbName Register key of the instruction mutation
 *    probability; the XML attribute `mutinstructpb` can replace it.
 *  \param inName Name of the operator, its XML tag and factory name.
 */
LinGP::MutationOp::MutationOp(std::string inMutationPbName,
                              std::string inInstructMutatePbName,
                              std::string inName) :
	EC::MutationOp(inMutationPbName, inName),
	mInstructMutatePbName(inInstructMutatePbName)
{ }


/*!
 *  \brief Registers the individual and instruction mutation probabilities.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the individual mutation probability (Double, default 1.0) first,
 *  then calls Beagle::EC::MutationOp::registerParams(), which finds the entry
 *  already there, then registers the instruction mutation probability (Double,
 *  default 0.05; a Float until 4.0). An entry registered earlier by another operator is taken as
 *  is.
 */
void LinGP::MutationOp::registerParams(Beagle::System& ioSystem)
{
	{
		Register::Description lDescription(
			"Individual linear GP mutation prob.",
			"Double",
			"1.0",
			"Linear GP mutation probability for each individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(1.0), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Instruction mutation probability",
			"Double",
			"0.05",
			"Probability for each instruction inverted by mutation, when an individual is mutated.");
		mInstructMutateProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mInstructMutatePbName, new Double(0.05), lDescription));
	}
}


/*!
 *  \brief Redraws each instruction of each program with the instruction mutation probability.
 *  \param ioIndividual Individual mutated in place; its genotypes are programs.
 *  \param ioContext Evolutionary context; it must be a Beagle::LinGP::Context. The
 *    system's randomizer, logger and instruction super set are used.
 *  \return True if at least one instruction was redrawn (possibly to the same
 *    instruction), false otherwise.
 *  \throw Beagle::ValidationException If the instruction mutation probability is
 *    negative.
 *  \throw Beagle::RunTimeException If the system has no component named
 *    `LinGP-InstructionSuperSet`, or its super set has fewer instruction sets
 *    than the individual has programs, or one of them is empty.
 *
 *  See the class description for the algorithm. The verbose log line after each
 *  program reports whether that program was mutated.
 */
bool LinGP::MutationOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_ValidateParameterM(mInstructMutateProba->getWrappedValue() >= 0.0,
	                          mInstructMutatePbName, "<0");
	bool lMutated = false;
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Linear GP mutation probability is: ") +
			dbl2str(mInstructMutateProba->getWrappedValue()));

	LinGP::Context&                    lLinGPContext = castObjectT<LinGP::Context&>(ioContext);
	LinGP::InstructionSuperSet::Handle lInsSS =
		castHandleT<LinGP::InstructionSuperSet>(lLinGPContext.getSystem().getComponent("LinGP-InstructionSuperSet"));
	lInsSS->checkInstructionSets(ioIndividual.size());

	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		LinGP::Program::Handle lProgram = castHandleT<LinGP::Program>(ioIndividual[i]);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Mutating the ") + uint2ordinal(i + 1) + " program");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			*lProgram);
		bool lProgramMutated = false;
		for(unsigned int j = 0; j < lProgram->size(); j++) {
			double lRolledPb = ioContext.getSystem().getRandomizer().rollUniform();
			if(lRolledPb <= mInstructMutateProba->getWrappedValue()) {
				(*lProgram)[j] =
					lInsSS->getInstructionSets()[i]->selectRandomInstruction(lLinGPContext.getSystem())->giveReference(lLinGPContext);
				lProgramMutated = true;
			}
		}
		if(lProgramMutated) {
			lMutated = true;
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("The program has been mutated"));
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				*lProgram);
		} else {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("The program has not been mutated"));
		}
	}
	return lMutated;
}


/*!
 *  \brief Reads the operator's element and its optional attributes.
 *  \param inIter XML element of the operator.
 *  \param ioSystem Evolutionary system; unused.
 *  \throw Beagle::IOException If the element's tag is not the operator's name.
 *
 *  A non-empty `mutationpb` replaces the register key of the individual mutation
 *  probability, and a non-empty `mutinstructpb` the key of the instruction
 *  mutation probability. The tag check and `mutationpb` repeat what
 *  Beagle::EC::MutationOp::readWithSystem() does; the base method is not called.
 */
void LinGP::MutationOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMutationPbReadName = inIter->getAttribute("mutationpb");
	if(lMutationPbReadName.empty() == false) mMutationPbName = lMutationPbReadName;
	std::string lInstructMutatePbReadName = inIter->getAttribute("mutinstructpb");
	if(lInstructMutatePbReadName.empty() == false) mInstructMutatePbName = lInstructMutatePbReadName;
}


/*!
 *  \brief Writes the `mutationpb` and `mutinstructpb` attributes.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 */
void LinGP::MutationOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("mutinstructpb", mInstructMutatePbName);
}
