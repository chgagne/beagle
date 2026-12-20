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
 *  \file   Beagle/IntVec/MutationUniformQROp.cpp
 *  \brief  Source code of class IntVec::MutationUniformQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a quasi-random uniform mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability.
 *  \param inIntMutatePbName Register key of the probability per value.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::MutationUniformQROp::MutationUniformQROp(std::string inMutationPbName,
                                                 std::string inIntMutatePbName,
                                                 std::string inName) :
	IntVec::MutationUniformOp(inMutationPbName, inIntMutatePbName, inName)
{ }


/*!
 *  \brief Sets up the QuasiRandom component with the vector size, if it is not set up.
 *  \param ioSystem System of the evolution; its register, QuasiRandom component
 *    and randomizer are used.
 *  \throw Beagle::RunTimeException If the component has no dimensionality yet
 *    and `intvec.init.vectorsize` is not registered.
 *
 *  Calls the base class init(); then, if the component's dimensionality is 0,
 *  resets it to the value of `intvec.init.vectorsize`, scrambling its bases with
 *  the system's randomizer.
 */
void IntVec::MutationUniformQROp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	IntVec::MutationUniformOp::init(ioSystem);
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioSystem.getComponent("QuasiRandom"));
	if(lQRComponent->getDimensionality() == 0) {
		if(ioSystem.getRegister().isRegistered("intvec.init.vectorsize")) {
			UInt::Handle lIntVectorSize =
				castHandleT<UInt>(ioSystem.getRegister()["intvec.init.vectorsize"]);
			lQRComponent->reset(lIntVectorSize->getWrappedValue(), ioSystem.getRandomizer());
		} else {
			std::ostringstream lOSS;
			lOSS << "Could not post-initialize operator '" << getName() << "'. Looking for ";
			lOSS << "setting up the QuasiRandom component with a dimensionality equal to ";
			lOSS << "initial vector size parameter ('intvec.init.vectorsize'), but this parameter ";
			lOSS << "is not present in the register.";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces values of the individual's integer vectors by coordinates of quasi-random points.
 *  \param ioIndividual Individual to mutate; every genotype must be a
 *    Beagle::IntVec::IntegerVector.
 *  \param ioContext Evolutionary context; its system's QuasiRandom component,
 *    randomizer and logger are used.
 *  \return True if at least one value was replaced.
 *  \throw Beagle::ValidationException If the probability per value is negative,
 *    if a bound array is empty, or if a maximum is below its minimum.
 *  \throw Beagle::RunTimeException If the dimensionality of the `QuasiRandom`
 *    component differs from the size of a vector (since 4.0 in every build).
 *
 *  See the class description for the algorithm and the precondition.
 */
bool IntVec::MutationUniformQROp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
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

		std::vector<long> lMaxValue(lIV->size());
		std::vector<long> lMinValue(lIV->size());
		for(unsigned int j = 0; j < lIV->size(); ++j) {
			lMaxValue[j] = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
			lMinValue[j] = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
			Beagle_ValidateParameterM(lMaxValue[j] >= lMinValue[j], "intvec.int.maxvalue", "below intvec.int.minvalue");
			// getIntegerSequence() draws from [min, max); the bounds are inclusive, as in
			// the non-quasi-random operators, so the upper bound is passed as max+1
			// (a long: no overflow for INT_MAX). min == max gives min.
			lMaxValue[j] += 1;
		}

		std::vector<long>   lQRValues(lIV->size());
		QuasiRandom::Handle lQRComponent =
			castHandleT<QuasiRandom>(ioContext.getSystem().getComponent("QuasiRandom"));
		if(lQRComponent->getDimensionality() != lIV->size()) {
			std::ostringstream lOSS;
			lOSS << "The " << uint2ordinal(i + 1) << " integer vector to mutate by '" << getName() << "' has ";
			lOSS << lIV->size() << " values, but the QuasiRandom component has dimensionality ";
			lOSS << lQRComponent->getDimensionality() << " (set from 'intvec.init.vectorsize' at initialization)!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
#pragma omp critical(Beagle_QuasiRandom)
		lQRComponent->getIntegerSequence(lQRValues, lMinValue, lMaxValue);
		for(unsigned int j = 0; j < lIV->size(); j++) {
			double lRolledPb = lRandom.rollUniform();
			if(lRolledPb <= lIntMutateProba) {
				(*lIV)[j] = lQRValues[j];
				lMutated = true;
			}
		}

		if(lMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The integer vector has been mutated using quasi-random numbers");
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
 *  \brief Registers the parameters of the base class and adds a QuasiRandom component if needed.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::IntVec::MutationUniformOp::registerParams(), then adds a
 *  Beagle::QuasiRandom component to \p ioSystem if it has none.
 */
void IntVec::MutationUniformQROp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	IntVec::MutationUniformOp::registerParams(ioSystem);
	Component::Handle lQRComponent = ioSystem.haveComponent("QuasiRandom");
	if(lQRComponent == NULL) ioSystem.addComponent(new QuasiRandom);
	Beagle_StackTraceEndM();
}
