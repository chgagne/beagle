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
 *  \file   Beagle/IntVec/MutationShuffleOp.cpp
 *  \brief  Source code of class IntVec::MutationShuffleOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a shuffle mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability.
 *  \param inIntMutatePbName Register key of the probability per position.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::MutationShuffleOp::MutationShuffleOp(std::string inMutationPbName,
                                             std::string inIntMutatePbName,
                                             std::string inName) :
	EC::MutationOp(inMutationPbName, inName),
	mIntMutatePbName(inIntMutatePbName)
{ }


/*!
 *  \brief Swaps randomly chosen positions of the individual's integer vectors.
 *  \param ioIndividual Individual to mutate; every genotype must be a
 *    Beagle::IntVec::IntegerVector.
 *  \param ioContext Evolutionary context; its system's randomizer and logger
 *    are used.
 *  \return True if at least one swap was made.
 *  \throw Beagle::ValidationException If the probability per position is negative.
 *
 *  See the class description for the algorithm.
 */
bool IntVec::MutationShuffleOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mIntMutateProba->getWrappedValue() >= 0.0, mIntMutatePbName, "<0");

	bool lMutated = false;
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Integer shuffle mutation probability is: " << dbl2str(mIntMutateProba->getWrappedValue()));

	Randomizer&  lRandom = ioContext.getSystem().getRandomizer();
	const double lIntMutateProba = mIntMutateProba->getWrappedValue();
	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		IntVec::IntegerVector* lIV = &castObjectT<IntVec::IntegerVector&>(*ioIndividual[i]);
		if(lIV->size() <= 1) continue;
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Shuffle mutating the " << uint2ordinal(i + 1) << " integer vector");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"The integer vector before shuffle mutation: " << *lIV);
		for(unsigned int j = 0; j < lIV->size(); j++) {
			double lRolledPb = lRandom.rollUniform();
			if(lRolledPb <= lIntMutateProba) {
				unsigned int lSwapIndex =
					lRandom.rollInteger(0, lIV->size() - 2);
				if(lSwapIndex >= j) ++lSwapIndex;
				const int lTmpVal = (*lIV)[lSwapIndex];
				(*lIV)[lSwapIndex] = (*lIV)[j];
				(*lIV)[j] = lTmpVal;
				lMutated = true;
			}
		}
		if(lMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The integer vector has been shuffle mutated");
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"The integer vector after shuffle mutation: " << *lIV);
		} else {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The integer vector has not been mutated");
		}
	}
	return lMutated;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element and its optional attributes.
 *  \param inIter XML element of the operator.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the element is not named after the operator.
 *
 *  Reads `mutationpb` and `mutintpb`, the register keys of the two
 *  probabilities; an absent attribute keeps the current key.
 */
void IntVec::MutationShuffleOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMutationPbReadName = inIter->getAttribute("mutationpb");
	if(lMutationPbReadName.empty() == false) mMutationPbName = lMutationPbReadName;
	std::string lIntMutatePbReadName = inIter->getAttribute("mutintpb");
	if(lIntMutatePbReadName.empty() == false) mIntMutatePbName = lIntMutatePbReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the two mutation probabilities.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the individual mutation probability key (Double, default 0.1),
 *  calls Beagle::EC::MutationOp::registerParams(), then registers the key of
 *  the probability per position (Double, 0.1). For each key, an existing entry
 *  is taken as is.
 */
void IntVec::MutationShuffleOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual shuffle mutation prob.",
			"Double",
			"0.1",
			"Integer vector shuffle mutation probability for each individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.1), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Int shuffle mutation probability",
			"Double",
			"0.1",
			"Probability for each integer to be modified by mutation, when an individual is mutated.");
		mIntMutateProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mIntMutatePbName, new Double(0.1), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `mutationpb` and `mutintpb` attributes.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether XML output should be indented.
 */
void IntVec::MutationShuffleOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("mutintpb", mIntMutatePbName);
	Beagle_StackTraceEndM();
}
