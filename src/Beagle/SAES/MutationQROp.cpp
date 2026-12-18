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
 *  \file   Beagle/SAES/MutationQROp.cpp
 *  \brief  Source code of class SAES::MutationQROp.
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
 *  \brief Constructs a quasi-random self-adaptive mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; it can also
 *    be set by the XML attribute `mutationpb`.
 *  \param inMinStrategyName Register key of the minimum step sizes; it can also
 *    be set by the XML attribute `minstrategy`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SAES::MutationQROp::MutationQROp(std::string inMutationPbName,
                                 std::string inMinStrategyName,
                                 std::string inName) :
	SAES::MutationOp(inMutationPbName, inMinStrategyName, inName)
{ }


/*!
 *  \brief Registers the parameters of the base class and adds the QuasiRandom
 *    component if the system has none.
 *  \param ioSystem System whose register and components are used.
 */
void SAES::MutationQROp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SAES::MutationOp::registerParams(ioSystem);
	Component::Handle lQRComponent = ioSystem.haveComponent("QuasiRandom");
	if(lQRComponent == NULL) ioSystem.addComponent(new QuasiRandom);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Makes the QuasiRandom component large enough for one mutation.
 *  \param ioSystem System whose QuasiRandom component is resized.
 *  \throw Beagle::RunTimeException If `saes.init.vectorsize` is not registered
 *    and the component has no dimension.
 *
 *  Calls the base class's init(). If `saes.init.vectorsize` (\e n) is
 *  registered and the component has fewer than \f$2n+1\f$ dimensions, resets it
 *  to \f$2n+1\f$, which restarts its sequence with a new scrambling drawn from
 *  the system's randomizer. Without that key, an already sized component is
 *  kept as it is.
 */
void SAES::MutationQROp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SAES::MutationOp::init(ioSystem);
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioSystem.getComponent("QuasiRandom"));
	// A vector of n pairs needs 2n + 1 N(0,1) components: n for the strategy updates,
	// one for the global strategy factor and n for the steps. The QuasiRandom component
	// is shared with SAES::InitializationQROp (n components): enlarge it if too small.
	if(ioSystem.getRegister().isRegistered("saes.init.vectorsize")) {
		UInt::Handle lVectorSize =
			castHandleT<UInt>(ioSystem.getRegister()["saes.init.vectorsize"]);
		const unsigned int lDimensionality = (2 * lVectorSize->getWrappedValue()) + 1;
		if(lQRComponent->getDimensionality() < lDimensionality) {
			lQRComponent->reset(lDimensionality, ioSystem.getRandomizer());
		}
	} else if(lQRComponent->getDimensionality() == 0) {
		std::ostringstream lOSS;
		lOSS << "Could not post-initialize operator '" << getName() << "'. Looking for ";
		lOSS << "setting up the QuasiRandom component with a dimensionality equal to ";
		lOSS << "twice the initial vector size parameter ('saes.init.vectorsize') plus one, but this ";
		lOSS << "parameter is not present in the register.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Mutates the step sizes, then the values, of every genotype of an
 *    individual, from quasi-random draws.
 *  \param ioIndividual Individual mutated in place; its genotypes must be
 *    Beagle::SAES::PairVector with at most `saes.init.vectorsize` pairs.
 *  \param ioContext Evolutionary context; its QuasiRandom component is used.
 *  \return Always true.
 *  \throw Beagle::ValidationException If a bound or minimum strategy array is
 *    empty.
 *  \throw Beagle::RunTimeException If a genotype needs more quasi-random
 *    dimensions (\f$2n+1\f$ for \e n pairs) than the component has.
 *
 *  Takes one point of the component per genotype and applies the rule of
 *  Beagle::SAES::MutationOp with the components listed in the class
 *  description.
 */
bool SAES::MutationQROp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(!mMaxValue->empty(), "saes.value.max", "empty");
	Beagle_ValidateParameterM(!mMinValue->empty(), "saes.value.min", "empty");
	Beagle_ValidateParameterM(!mMinStrategy->empty(), mMinStrategyName, "empty");

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Applying SA-ES derandomized mutation to an individual");

	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		PairVector::Handle lVector = castHandleT<PairVector>(ioIndividual[i]);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Mutating the " << uint2ordinal(i + 1) << " SA-ES vector");
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);

		Eigen::VectorXd     lQRValues((2 * lVector->size()) + 1);
		QuasiRandom::Handle lQRComponent =
			castHandleT<QuasiRandom>(ioContext.getSystem().getComponent("QuasiRandom"));
#pragma omp critical(Beagle_QuasiRandom)
		lQRComponent->getGaussianVector(lQRValues);
		if(((2 * lVector->size()) + 1) > (unsigned int)lQRValues.size()) {
			std::ostringstream lOSS;
			lOSS << "The " << uint2ordinal(i + 1) << " SA-ES vector to mutate by '" << getName() << "' has ";
			lOSS << lVector->size() << " pairs; it needs " << ((2 * lVector->size()) + 1);
			lOSS << " quasi-random dimensions, more than the QuasiRandom component has (" << lQRValues.size() << ")!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}

		const double lT = 1.0 / std::sqrt(2.0 * std::sqrt(double(lVector->size())));
		const double lTPrime = 1.0 / std::sqrt(2.0 * lVector->size());
		const double lN = lQRValues[lVector->size()];
		for(unsigned int j = 0; j < lVector->size(); j++) {
			const double lMaxVal = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
			const double lMinVal = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
			const double lMinStrategy = j < mMinStrategy->size() ? (*mMinStrategy)[j] : mMinStrategy->back();
			const double lNi = lQRValues[j];
			const double lZi = lQRValues[lVector->size() + 1 + j];    // independent of lNi (Schwefel)

			(*lVector)[j].mStrategy *= std::exp((lTPrime * lN) + (lT * lNi));
			if((*lVector)[j].mStrategy < lMinStrategy) (*lVector)[j].mStrategy = lMinStrategy;
			(*lVector)[j].mValue += (*lVector)[j].mStrategy * lZi;
			if((*lVector)[j].mValue > lMaxVal) (*lVector)[j].mValue = lMaxVal;
			if((*lVector)[j].mValue < lMinVal) (*lVector)[j].mValue = lMinVal;

			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"SA-ES mutating by adding " << (*lVector)[j].mStrategy * lZi << " to the value and multiplying the strategy by " << std::exp((lTPrime * lN) + (lT * lNi)) << " to mutate the pair " << j << " of the ES vector");
		}

		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);
	}
	return true;
	Beagle_StackTraceEndM();
}
