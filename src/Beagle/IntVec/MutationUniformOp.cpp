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
 *  \file   Beagle/IntVec/MutationUniformOp.cpp
 *  \brief  Source code of class IntVec::MutationUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"


using namespace Beagle;


/*!
 *  \brief Constructs an integer vector uniform mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability.
 *  \param inIntMutatePbName Register key of the probability per value.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::MutationUniformOp::MutationUniformOp(std::string inMutationPbName,
                                             std::string inIntMutatePbName,
                                             std::string inName) :
	EC::MutationOp(inMutationPbName, inName),
	mIntMutatePbName(inIntMutatePbName)
{ }


/*!
 *  \brief Redraws values of the individual's integer vectors uniformly in their ranges.
 *  \param ioIndividual Individual to mutate; every genotype must be a
 *    Beagle::IntVec::IntegerVector.
 *  \param ioContext Evolutionary context; its system's randomizer and logger
 *    are used.
 *  \return True if at least one value was redrawn.
 *  \throw Beagle::ValidationException If the probability per value is negative,
 *    if a bound array is empty, or if a maximum is below its minimum.
 *
 *  See the class description for the algorithm.
 */
bool IntVec::MutationUniformOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mIntMutateProba->getWrappedValue() >= 0.0, mIntMutatePbName, "<0");
	Beagle_ValidateParameterM(!mMaxValue->empty(), "intvec.int.maxvalue", "empty");
	Beagle_ValidateParameterM(!mMinValue->empty(), "intvec.int.minvalue", "empty");

	bool lMutated = false;
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Integer uniform mutation probability is: " << dbl2str(mIntMutateProba->getWrappedValue()));

	Randomizer&  lRandom = ioContext.getSystem().getRandomizer();
	const double lIntMutateProba = mIntMutateProba->getWrappedValue();
	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		IntVec::IntegerVector* lIV = &castObjectT<IntVec::IntegerVector&>(*ioIndividual[i]);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Uniformly mutating the " << uint2ordinal(i + 1) << " integer vector");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			*lIV);
		for(unsigned int j = 0; j < lIV->size(); j++) {
			double lRolledPb = lRandom.rollUniform();
			if(lRolledPb <= lIntMutateProba) {
				const int lMaxVal = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
				const int lMinVal = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
				Beagle_ValidateParameterM(lMaxVal >= lMinVal, "intvec.int.maxvalue", "below intvec.int.minvalue");
				// The range and the sum are computed in 64 bits: with the default bounds,
				// INT_MIN and INT_MAX, lMaxVal-lMinVal does not fit in an int.
				const long long lRange = (long long)lMaxVal - (long long)lMinVal;
				const long long lRandVal = (long long)lRandom.rollInteger(0, (unsigned long)lRange);
				(*lIV)[j] = (int)(lRandVal + lMinVal);
				lMutated = true;
			}
		}
		if(lMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The integer vector has been uniformly mutated");
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				*lIV);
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
void IntVec::MutationUniformOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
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
 *  \brief Registers the two probabilities and the bounds.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the individual mutation probability key (Double, default 0.1),
 *  calls Beagle::EC::MutationOp::registerParams(), then registers the key of
 *  the probability per value (Double, 0.1), `intvec.int.maxvalue` (IntArray,
 *  `INT_MAX`) and `intvec.int.minvalue` (IntArray, `INT_MIN`). For each key, an
 *  existing entry is taken as is.
 */
void IntVec::MutationUniformOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual unif. mutation prob.",
			"Double",
			"0.1",
			"Integer vector uniform mutation probability for each IntVec individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.1), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Int unif. mutation probability",
			"Double",
			"0.1",
			"Probability for each integer to be modified by mutation, when an individual is mutated.");
		mIntMutateProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mIntMutatePbName, new Double(0.1), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Maximum values assigned to vector's integers. ";
		lOSS << "Value can be a scalar, which limit the value for all integers ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the maximum value is smaller than the ";
		lOSS << "integer vector size, the limit used for the last values of the integer vector ";
		lOSS << "is equal to the last value of the maximum value vector.";
		Register::Description lDescription(
			"Maximum integer values",
			"IntArray",
			int2str(INT_MAX),
			lOSS.str());
		mMaxValue = castHandleT<IntArray>(
			ioSystem.getRegister().insertEntry("intvec.int.maxvalue", new IntArray(1, INT_MAX), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Minimum values assigned to vector's integers. ";
		lOSS << "Value can be a scalar, which limit the value for all integer ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the minimum value is smaller than the ";
		lOSS << "integer vector size, the limit used for the last values of the integer vector ";
		lOSS << "is equal to the last value of the minimum value vector.";
		Register::Description lDescription(
			"Minimum integer values",
			"IntArray",
			int2str(INT_MIN),
			lOSS.str());
		mMinValue = castHandleT<IntArray>(
			ioSystem.getRegister().insertEntry("intvec.int.minvalue", new IntArray(1, INT_MIN), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `mutationpb` and `mutintpb` attributes.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether XML output should be indented.
 */
void IntVec::MutationUniformOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("mutintpb", mIntMutatePbName);
	Beagle_StackTraceEndM();
}
