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
 *  \file   Beagle/SAES/InitializationQROp.cpp
 *  \brief  Source code of class SAES::InitializationQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/SAES.hpp"

#include <cfloat>
#include <float.h>
#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs a quasi-random SA-ES initialization operator.
 *  \param inVectorSize Default number of pairs, used as the default of
 *    `saes.init.vectorsize` unless a package set another.
 *  \param inReproProbaName Register key of the reproduction probability, passed
 *    to Beagle::EC::InitializationOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SAES::InitializationQROp::InitializationQROp(unsigned int inVectorSize,
                                             std::string  inReproProbaName,
                                             std::string  inName) :
	SAES::InitializationOp(inVectorSize, inReproProbaName, inName)
{ }


/*!
 *  \brief Registers the parameters of the base class and adds the QuasiRandom
 *    component if the system has none.
 *  \param ioSystem System whose register and components are used.
 */
void SAES::InitializationQROp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SAES::InitializationOp::registerParams(ioSystem);
	Component::Handle lQRComponent = ioSystem.haveComponent("QuasiRandom");
	if(lQRComponent == NULL) ioSystem.addComponent(new QuasiRandom);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Makes the QuasiRandom component at least as large as the vector size.
 *  \param ioSystem System whose QuasiRandom component is resized.
 *
 *  Calls the base class's init(), then, if the component has fewer than
 *  `saes.init.vectorsize` dimensions, resets it to that many, which restarts
 *  its sequence with a new scrambling drawn from the system's randomizer.
 */
void SAES::InitializationQROp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SAES::InitializationOp::init(ioSystem);
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioSystem.getComponent("QuasiRandom"));
	// One N(0,1) component per value. The QuasiRandom component is shared with other
	// operators (SAES::MutationQROp needs 2n + 1 components): enlarge it only if it is
	// too small; the first n components of a larger vector are used.
	if(lQRComponent->getDimensionality() < mVectorSize->getWrappedValue()) {
		lQRComponent->reset(mVectorSize->getWrappedValue(), ioSystem.getRandomizer());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the genotypes of an individual by one new PairVector drawn
 *    from the quasi-random sequence.
 *  \param outIndividual Individual whose genotypes are cleared and replaced.
 *  \param ioContext Evolutionary context; its factory and QuasiRandom component
 *    are used.
 *  \throw Beagle::ValidationException If `saes.init.vectorsize` is 0 or a bound,
 *    mean or strategy array is empty.
 *  \throw Beagle::RunTimeException If the QuasiRandom component has fewer
 *    dimensions than `saes.init.vectorsize`.
 *
 *  Takes the next point of the QuasiRandom component as N(0,1) values
 *  \f$z_i\f$, and sets each pair to \f$(\mu_i + s_i z_i, s_i)\f$, the value
 *  clamped to the bounds (see the class description).
 */
void SAES::InitializationQROp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mVectorSize->getWrappedValue() > 0, "saes.init.vectorsize", "0");
	Beagle_ValidateParameterM(!mMaxValue->empty(), "saes.value.max", "empty");
	Beagle_ValidateParameterM(!mMinValue->empty(), "saes.value.min", "empty");
	Beagle_ValidateParameterM(!mMeanInitValue->empty(), "saes.init.mean", "empty");
	Beagle_ValidateParameterM(!mInitStrategyValue->empty(), "saes.init.strategy", "empty");

	const Factory&                  lFactory = ioContext.getSystem().getFactory();
	SAES::PairVector::Alloc::Handle lVectorAlloc =
		castHandleT<SAES::PairVector::Alloc>(lFactory.getConceptAllocator("Genotype"));
	SAES::PairVector::Handle lVector = castHandleT<SAES::PairVector>(lVectorAlloc->allocate());
	lVector->resize(mVectorSize->getWrappedValue());
	outIndividual.clear();
	outIndividual.push_back(lVector);
	Eigen::VectorXd     lQRValues(mVectorSize->getWrappedValue());
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioContext.getSystem().getComponent("QuasiRandom"));
#pragma omp critical(Beagle_QuasiRandom)
	lQRComponent->getGaussianVector(lQRValues);
	if(mVectorSize->getWrappedValue() > (unsigned int)lQRValues.size()) {
		std::ostringstream lOSS;
		lOSS << "'" << getName() << "' initializes SA-ES vectors of " << mVectorSize->getWrappedValue();
		lOSS << " pairs, more than the dimensionality of the QuasiRandom component (" << lQRValues.size() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	for(unsigned int j = 0; j < lVector->size(); ++j) {
		const double lMaxVal = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
		const double lMinVal = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
		const double lMeanVal = j < mMeanInitValue->size() ? (*mMeanInitValue)[j] : mMeanInitValue->back();
		const double lStrategy = j < mInitStrategyValue->size() ? (*mInitStrategyValue)[j] : mInitStrategyValue->back();
		// N(mean, strategy) from the quasi-random N(0,1) component, as in InitializationOp.
		(*lVector)[j].mValue = (lQRValues[j] * lStrategy) + lMeanVal;
		if((*lVector)[j].mValue > lMaxVal) (*lVector)[j].mValue = lMaxVal;
		if((*lVector)[j].mValue < lMinVal) (*lVector)[j].mValue = lMinVal;
		(*lVector)[j].mStrategy = lStrategy;
	}
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);
	Beagle_StackTraceEndM();
}
