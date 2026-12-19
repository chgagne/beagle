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
 *  \file   Beagle/FltVec/MutationGaussianQROp.cpp
 *  \brief  Source code of class FltVec::MutationGaussianQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/FltVec.hpp"

#include <cfloat>
#include <float.h>    // To get FLT_MAX on Borland C++ Builder
#include <cmath>
#include <algorithm>
#include <string>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a quasi-random Gaussian mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability.
 *  \param inMutateFloatPbName Register key of the probability of mutating each value.
 *  \param inMutateGaussMuName Register key of the means of the noise.
 *  \param inMutateGaussSigmaName Register key of the standard deviations of the noise.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 *
 *  The arguments are passed to Beagle::FltVec::MutationGaussianOp.
 */
FltVec::MutationGaussianQROp::MutationGaussianQROp(std::string inMutationPbName,
                                                   std::string inMutateFloatPbName,
                                                   std::string inMutateGaussMuName,
                                                   std::string inMutateGaussSigmaName,
                                                   std::string inName) :
	FltVec::MutationGaussianOp(inMutationPbName,
	                           inMutateFloatPbName,
	                           inMutateGaussMuName,
	                           inMutateGaussSigmaName,
	                           inName)
{ }


/*!
 *  \brief Registers the parameters of Beagle::FltVec::MutationGaussianOp and adds the quasi-random component.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Adds a Beagle::QuasiRandom component, without dimension, to the System if it
 *  has none named `QuasiRandom`.
 */
void FltVec::MutationGaussianQROp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	FltVec::MutationGaussianOp::registerParams(ioSystem);
	Component::Handle lQRComponent = ioSystem.haveComponent("QuasiRandom");
	if(lQRComponent == NULL) ioSystem.addComponent(new QuasiRandom);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets up the quasi-random component if it has no dimension yet.
 *  \param ioSystem System holding the `QuasiRandom` component.
 *  \throw Beagle::RunTimeException If the component must be set up and
 *    `fltvec.init.vectorsize` is not registered (no float vector initialization
 *    operator in the evolver).
 *
 *  Calls Beagle::FltVec::MutationGaussianOp::init(); then, if the component's
 *  dimension is 0, resets it to the dimension `fltvec.init.vectorsize`, with
 *  bases scrambled by the system's randomizer. A component already set up is
 *  left as is.
 */
void FltVec::MutationGaussianQROp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	FltVec::MutationGaussianOp::init(ioSystem);
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioSystem.getComponent("QuasiRandom"));
	if(lQRComponent->getDimensionality() == 0) {
		if(ioSystem.getRegister().isRegistered("fltvec.init.vectorsize")) {
			UInt::Handle lFloatVectorSize =
				castHandleT<UInt>(ioSystem.getRegister()["fltvec.init.vectorsize"]);
			lQRComponent->reset(lFloatVectorSize->getWrappedValue(), ioSystem.getRandomizer());
		} else {
			std::ostringstream lOSS;
			lOSS << "Could not post-initialize operator '" << getName() << "'. Looking for ";
			lOSS << "setting up the QuasiRandom component with a dimensionality equal to ";
			lOSS << "initial vector size parameter ('fltvec.init.vectorsize'), but this parameter ";
			lOSS << "is not present in the register.";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds quasi-random Gaussian noise to some values of each float vector of an individual.
 *  \param ioIndividual Individual to mutate; all its genotypes must be float vectors.
 *  \param ioContext Evolutionary context; the system's `QuasiRandom` component,
 *    randomizer and logger are used.
 *  \return True if at least one value was mutated.
 *  \throw Beagle::ValidationException If a bound, increment, mean or deviation
 *    array is empty, or if a deviation used is negative.
 *  \throw Beagle::RunTimeException If a vector is longer than the dimension of the
 *    quasi-random component.
 *
 *  See the class description for the algorithm. A vector shorter than the
 *  dimension uses the first coordinates of the point; Debug builds stop on it
 *  with an assertion. As in Beagle::FltVec::MutationGaussianOp, after a first
 *  mutated vector the following ones are logged as mutated.
 */
bool FltVec::MutationGaussianQROp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(!mMaxValue->empty(), "fltvec.float.maxvalue", "empty");
	Beagle_ValidateParameterM(!mMinValue->empty(), "fltvec.float.minvalue", "empty");
	Beagle_ValidateParameterM(!mIncValue->empty(), "fltvec.float.inc", "empty");
	Beagle_ValidateParameterM(!mMutateGaussMu->empty(), mMutateGaussMuName, "empty");
	Beagle_ValidateParameterM(!mMutateGaussSigma->empty(), mMutateGaussSigmaName, "empty");
	bool lMutated = false;
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Derandomized Gaussian mutations with mean of " << *mMutateGaussMu << ", and standard deviation of " << *mMutateGaussSigma);

	Randomizer& lRandom = ioContext.getSystem().getRandomizer();
	const float lMutateFloatPb = mMutateFloatPb->getWrappedValue();
	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		FltVec::FloatVector* lVector = &castObjectT<FltVec::FloatVector&>(*ioIndividual[i]);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Gaussian derandomized mutation the " << uint2ordinal(i + 1) << " float vector");
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);

		QuasiRandom::Handle lQRComponent =
			castHandleT<QuasiRandom>(ioContext.getSystem().getComponent("QuasiRandom"));
		Eigen::VectorXd lQRValues(lVector->size());
#pragma omp critical(Beagle_QuasiRandom)
		lQRComponent->getGaussianVector(lQRValues);
		if(lVector->size() > (unsigned int)lQRValues.size()) {
			std::ostringstream lOSS;
			lOSS << "The " << uint2ordinal(i + 1) << " float vector to mutate by '" << getName() << "' has ";
			lOSS << lVector->size() << " values, more than the dimensionality of the QuasiRandom component (";
			lOSS << lQRValues.size() << ", set from 'fltvec.init.vectorsize' at initialization)!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		Beagle_AssertM(lVector->size() == (unsigned int)lQRValues.size());

		bool lGenotypeMutated = false;
		for(unsigned int j = 0; j < lVector->size(); j++) {
			const double lRolledPb = lRandom.rollUniform();
			if(lRolledPb <= lMutateFloatPb) {
				const double lMaxVal = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
				const double lMinVal = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
				const double lIncVal = j < mIncValue->size() ? (*mIncValue)[j] : mIncValue->back();
				const double lMu =
					j < mMutateGaussMu->size() ? (*mMutateGaussMu)[j] : mMutateGaussMu->back();
				const double lSigma =
					j < mMutateGaussSigma->size() ? (*mMutateGaussSigma)[j] : mMutateGaussSigma->back();
				Beagle_ValidateParameterM(lSigma >= 0.0, mMutateGaussSigmaName, "<0");
				const double lMValue = (lQRValues[j] * lSigma) + lMu;
				(*lVector)[j] += lMValue;
				if((*lVector)[j] > lMaxVal) (*lVector)[j] = lMaxVal;
				if((*lVector)[j] < lMinVal) (*lVector)[j] = lMinVal;
				if(std::fabs(lIncVal) > 1e-12) {
					(*lVector)[j] = lIncVal * round((*lVector)[j] / lIncVal);
					if((*lVector)[j] > lMaxVal) (*lVector)[j] -= lIncVal;
					if((*lVector)[j] < lMinVal) (*lVector)[j] += lIncVal;
				}
				lMutated = true;
				lGenotypeMutated = true;
				Beagle_LogDebugM(
					ioContext.getSystem().getLogger(),
					"Gaussian mutating by adding " << lMValue << " to the value at the index " << j << " of the float vector");
			}
		}
		if(lGenotypeMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The float vector has been mutated");
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				*lVector);
		} else {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The float vector has not been mutated");
		}
	}
	return lMutated;
	Beagle_StackTraceEndM();
}
