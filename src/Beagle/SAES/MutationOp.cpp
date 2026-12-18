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
 *  \file   Beagle/SAES/MutationOp.cpp
 *  \brief  Source code of class SAES::MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/SAES.hpp"

#include <cfloat>
#include <cmath>
#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a self-adaptive mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; it can also
 *    be set by the XML attribute `mutationpb`.
 *  \param inMinStrategyName Register key of the minimum step sizes; it can also
 *    be set by the XML attribute `minstrategy`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SAES::MutationOp::MutationOp(std::string inMutationPbName,
                             std::string inMinStrategyName,
                             std::string inName) :
	EC::MutationOp(inMutationPbName, inName),
	mMinStrategyName(inMinStrategyName)
{ }


/*!
 *  \brief Registers the mutation parameters and those of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mutation probability (default 1.0) first, then calls
 *  Beagle::EC::MutationOp::registerParams(), which finds the entry already
 *  there, then registers the minimum step sizes, `saes.value.max` and
 *  `saes.value.min`, or takes the existing entries (see the class description).
 */
void SAES::MutationOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual ES mutation prob.",
			"Double",
			"1.0",
			"SA-ES mutation probability for each individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(1.0), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	{
		mMinStrategy = new DoubleArray(1, 0.01);
		Register::Description lDescription(
			"Minimum SA-ES strategy parameter",
			"DoubleArray",
			"0.01",
			"Minimum mutation strategy value allowed.");
		mMinStrategy = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry(mMinStrategyName, new DoubleArray(1, 0.01), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "SA-ES vector maximum values. This can be a scalar, which limit the values on all dimensions, ";
		lOSS << "or a vector which limit the values individually. If the maximum value vector size is ";
		lOSS << "smaller than the vector size, the limit used for the last values of the vector ";
		lOSS << "is equal to the last value of the maximum value vector.";
		Register::Description lDescription(
			"Maximum SA-ES vector values",
			"DoubleArray",
			dbl2str(DBL_MAX),
			lOSS.str());
		mMaxValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("saes.value.max", new DoubleArray(1, DBL_MAX), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "SA-ES vector minimum values. This can be a scalar, which limit the values on all dimensions, ";
		lOSS << "or a vector which limit the values individually. If the minimum value vector size is ";
		lOSS << "smaller than the vector size, the limit used for the last values of the vector ";
		lOSS << "is equal to the last value of the minimum value vector.";
		Register::Description lDescription(
			"Minimum SA-ES vector values",
			"DoubleArray",
			dbl2str(-DBL_MAX),
			lOSS.str());
		mMinValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("saes.value.min", new DoubleArray(1, -DBL_MAX), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Mutates the step sizes, then the values, of every genotype of an
 *    individual.
 *  \param ioIndividual Individual mutated in place; its genotypes must be
 *    Beagle::SAES::PairVector.
 *  \param ioContext Evolutionary context; its randomizer is used.
 *  \return Always true.
 *  \throw Beagle::ValidationException If a bound or minimum strategy array is
 *    empty.
 *
 *  Applies the rule of the class description to each genotype, with \e n the
 *  number of pairs of that genotype.
 */
bool SAES::MutationOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(!mMaxValue->empty(), "saes.value.max", "empty");
	Beagle_ValidateParameterM(!mMinValue->empty(), "saes.value.min", "empty");
	Beagle_ValidateParameterM(!mMinStrategy->empty(), mMinStrategyName, "empty");

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Applying evolution strategy mutation to an individual");

	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		SAES::PairVector::Handle lVector = castHandleT<SAES::PairVector>(ioIndividual[i]);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Mutating the " << uint2ordinal(i + 1) << " ES vector");
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);

		const double lT = 1.0 / std::sqrt(2.0 * std::sqrt(double(lVector->size())));
		const double lTPrime = 1.0 / std::sqrt(2.0 * lVector->size());
		const double lN = ioContext.getSystem().getRandomizer().rollGaussian(0.0, 1.0);
		for(unsigned int j = 0; j < lVector->size(); j++) {
			const double lMaxVal = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
			const double lMinVal = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
			const double lMinStrategy = j < mMinStrategy->size() ? (*mMinStrategy)[j] : mMinStrategy->back();
			const double lNi = ioContext.getSystem().getRandomizer().rollGaussian(0.0, 1.0);
			// The step uses a draw independent of the one in the strategy update (Schwefel).
			const double lZi = ioContext.getSystem().getRandomizer().rollGaussian(0.0, 1.0);

			(*lVector)[j].mStrategy *= std::exp((lTPrime * lN) + (lT * lNi));
			if((*lVector)[j].mStrategy < lMinStrategy) (*lVector)[j].mStrategy = lMinStrategy;
			(*lVector)[j].mValue += (*lVector)[j].mStrategy * lZi;
			if((*lVector)[j].mValue > lMaxVal) (*lVector)[j].mValue = lMaxVal;
			if((*lVector)[j].mValue < lMinVal) (*lVector)[j].mValue = lMinVal;

			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"SA-ES mutating by adding " << ((*lVector)[j].mStrategy * lZi) << " to the value and multiplying the strategy by " << std::exp((lTPrime * lN) + (lT * lNi)) << " to mutate the pair " << j << " of the vector");
		}

		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);
	}
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter XML node of the element, whose tag must be the operator's name.
 *  \param ioSystem Evolutionary system; unused.
 *  \throw Beagle::IOException If the node is not an element named after the
 *    operator.
 *
 *  Reads the optional attributes `mutationpb` and `minstrategy`, the register
 *  keys of the mutation probability and of the minimum step sizes.
 */
void SAES::MutationOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMutationPbReadName = inIter->getAttribute("mutationpb");
	if(lMutationPbReadName.empty() == false) mMutationPbName = lMutationPbReadName;
	std::string lMinStrategyReadName = inIter->getAttribute("minstrategy");
	if(lMinStrategyReadName.empty() == false) mMinStrategyName = lMinStrategyReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes of the operator's element.
 *  \param ioStreamer XML streamer, positioned inside the opened element.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes `mutationpb` (Beagle::EC::MutationOp::writeContent()), then
 *  `minstrategy`.
 */
void SAES::MutationOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("minstrategy", mMinStrategyName);
	Beagle_StackTraceEndM();
}
