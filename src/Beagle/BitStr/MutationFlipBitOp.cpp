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
 *  \file   Beagle/BitStr/MutationFlipBitOp.cpp
 *  \brief  Source code of class BitStr::MutationFlipBitOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/BitStr.hpp"

#include <algorithm>
#include <string>


using namespace Beagle;


/*!
 *  \brief Constructs a bit flip mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability,
 *    passed to Beagle::EC::MutationOp.
 *  \param inBitMutatePbName Register key of the probability of inverting each bit.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
BitStr::MutationFlipBitOp::MutationFlipBitOp(std::string inMutationPbName,
                                             std::string inBitMutatePbName,
                                             std::string inName) :
	EC::MutationOp(inMutationPbName, inName),
	mBitMutatePbName(inBitMutatePbName)
{ }


/*!
 *  \brief Registers the individual and bit mutation probabilities.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the individual mutation probability (Double, default 1.0) under the
 *  key given to the constructor, before calling
 *  Beagle::EC::MutationOp::registerParams(), so that this default prevails;
 *  then registers the bit probability (Float, default 0.01). An entry that
 *  already exists is taken as is.
 */
void BitStr::MutationFlipBitOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual flip mutation prob.",
			"Double",
			"1.0",
			"Bit flip mutation probability for each BitStr individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(1.0), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Flip mutation probability",
			"Float",
			"0.01",
			"Probability for each bit to be inverted by mutation, when an individual is mutated.");
		mBitMutateProba = castHandleT<Float>(
			ioSystem.getRegister().insertEntry(mBitMutatePbName, new Float(0.01f), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Inverts each bit of each bit string of an individual with the bit probability.
 *  \param ioIndividual Individual to mutate; all its genotypes must be bit strings.
 *  \param ioContext Evolutionary context; the system's randomizer and logger are used.
 *  \return True if at least one bit was inverted.
 *  \throw Beagle::ValidationException If the bit probability is negative.
 *
 *  A bit is inverted when a uniform draw in [0, 1) is at most the bit
 *  probability. The per-string log message "has been flip mutated" is based on
 *  the flag for the whole individual, so after a first mutated string, the
 *  following strings are also reported as mutated.
 */
bool BitStr::MutationFlipBitOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mBitMutateProba->getWrappedValue() >= 0.0, mBitMutatePbName, "<0");
	bool lMutated = false;
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Bit flip mutation probability is: ") + dbl2str(mBitMutateProba->getWrappedValue()));

	Randomizer& lRandom = ioContext.getSystem().getRandomizer();
	const float lBitMutateProba = mBitMutateProba->getWrappedValue();
	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		BitStr::BitString* lBS = &castObjectT<BitStr::BitString&>(*ioIndividual[i]);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Flip mutating the ") + uint2ordinal(i + 1) + " bitstring");
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lBS);
		for(unsigned int j = 0; j < lBS->size(); j++) {
			double lRolledPb = lRandom.rollUniform();
			if(lRolledPb <= lBitMutateProba) {
				(*lBS)[j] = !(*lBS)[j];
				lMutated = true;
			}
		}
		if(lMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("The bitstring has been flip mutated"));
			Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lBS);
		} else {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("The bitstring has not been mutated"));
		}
	}
	return lMutated;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's register keys from its XML element.
 *  \param inIter XML node of the operator's element.
 *  \param ioSystem Evolutionary system (unused).
 *  \throw Beagle::IOException If the node is not an element named after the operator.
 *
 *  The attributes `mutationpb` and `mutbitpb`, when present and not empty,
 *  replace the keys of the individual and bit probabilities.
 */
void BitStr::MutationFlipBitOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMutationPbReadName = inIter->getAttribute("mutationpb");
	if(lMutationPbReadName.empty() == false) mMutationPbName = lMutationPbReadName;
	std::string lBitMutatePbReadName = inIter->getAttribute("mutbitpb");
	if(lBitMutatePbReadName.empty() == false) mBitMutatePbName = lBitMutatePbReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes `mutationpb` and `mutbitpb`.
 *  \param ioStreamer XML streamer, positioned in the operator's open element.
 *  \param inIndent Whether XML output should be indented.
 */
void BitStr::MutationFlipBitOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("mutbitpb", mBitMutatePbName);
	Beagle_StackTraceEndM();
}
