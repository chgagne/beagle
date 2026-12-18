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
 *  \file   Beagle/IntVec/InitializationQROp.cpp
 *  \brief  Source code of class IntVec::InitializationQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"

#include <cmath>
#include <sstream>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a quasi-random integer vector initialization operator.
 *  \param inIntVectorSize Size of the vectors, registered as the default of
 *    `intvec.init.vectorsize` unless a default was already set.
 *  \param inReproProbaName Register key of the reproduction probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::InitializationQROp::InitializationQROp(unsigned int inIntVectorSize,
                                               std::string  inReproProbaName,
                                               std::string  inName) :
	IntVec::InitializationOp(inIntVectorSize, inReproProbaName, inName)
{ }


/*!
 *  \brief Registers the parameters of the base class and adds a QuasiRandom component if needed.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::IntVec::InitializationOp::registerParams(), then adds a
 *  Beagle::QuasiRandom component to \p ioSystem if it has none.
 */
void IntVec::InitializationQROp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	IntVec::InitializationOp::registerParams(ioSystem);
	Component::Handle lQRComponent = ioSystem.haveComponent("QuasiRandom");
	if(lQRComponent == NULL) ioSystem.addComponent(new QuasiRandom);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets up the QuasiRandom component with the vector size, if it is not set up.
 *  \param ioSystem System of the evolution; its QuasiRandom component and
 *    randomizer are used.
 *
 *  Calls the base class init(); then, if the component's dimensionality is 0,
 *  resets it to `intvec.init.vectorsize`, scrambling its bases with the system's
 *  randomizer.
 */
void IntVec::InitializationQROp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	IntVec::InitializationOp::init(ioSystem);
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioSystem.getComponent("QuasiRandom"));
	if(lQRComponent->getDimensionality() == 0) {
		lQRComponent->reset(mIntVectorSize->getWrappedValue(), ioSystem.getRandomizer());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the genotypes of an individual by one integer vector taken from the quasi-random sequence.
 *  \param outIndividual Individual to initialize; its genotypes are removed first.
 *  \param ioContext Evolutionary context; its system's factory, QuasiRandom
 *    component and logger are used.
 *  \throw Beagle::ValidationException If `intvec.init.vectorsize` is 0,
 *    if a bound array is empty, or if a maximum is below its minimum.
 *  \throw Beagle::RunTimeException If the dimensionality of the `QuasiRandom`
 *    component differs from `intvec.init.vectorsize` (since 4.0 in every build).
 *
 *  See the class description for the scaling and the precondition on the
 *  component's dimensionality.
 */
void IntVec::InitializationQROp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mIntVectorSize->getWrappedValue() > 0, "intvec.init.vectorsize", "0");
	const Factory&                       lFactory = ioContext.getSystem().getFactory();
	IntVec::IntegerVector::Alloc::Handle lIntegerVectorAlloc =
		castHandleT<IntVec::IntegerVector::Alloc>(lFactory.getConceptAllocator("Genotype"));
	IntVec::IntegerVector::Handle lIntegerVector = castHandleT<IntVec::IntegerVector>(lIntegerVectorAlloc->allocate());
	lIntegerVector->resize(mIntVectorSize->getWrappedValue());
	Beagle_ValidateParameterM(!mMaxInitValue->empty(), "intvec.init.maxvalue", "empty");
	Beagle_ValidateParameterM(!mMinInitValue->empty(), "intvec.init.minvalue", "empty");
	outIndividual.clear();
	outIndividual.push_back(lIntegerVector);
	std::vector<long> lMaxValue(mIntVectorSize->getWrappedValue());
	std::vector<long> lMinValue(mIntVectorSize->getWrappedValue());
	for(unsigned int j = 0; j < lIntegerVector->size(); ++j) {
		lMaxValue[j] = j < mMaxInitValue->size() ? (*mMaxInitValue)[j] : mMaxInitValue->back();
		lMinValue[j] = j < mMinInitValue->size() ? (*mMinInitValue)[j] : mMinInitValue->back();
		Beagle_ValidateParameterM(lMaxValue[j] >= lMinValue[j], "intvec.init.maxvalue", "below intvec.init.minvalue");
		// getIntegerSequence() draws from [min, max); the bounds are inclusive, as in
		// the non-quasi-random operators, so the upper bound is passed as max+1
		// (a long: no overflow for INT_MAX). min == max gives min.
		lMaxValue[j] += 1;
	}
	std::vector<long>   lQRValues(mIntVectorSize->getWrappedValue());
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioContext.getSystem().getComponent("QuasiRandom"));
	if(lQRComponent->getDimensionality() != mIntVectorSize->getWrappedValue()) {
		std::ostringstream lOSS;
		lOSS << "'" << getName() << "' initializes integer vectors of " << mIntVectorSize->getWrappedValue();
		lOSS << " values, but the QuasiRandom component has dimensionality " << lQRComponent->getDimensionality();
		lOSS << " (set up by another operator with another 'intvec.init.vectorsize')!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
#pragma omp critical(Beagle_QuasiRandom)
	lQRComponent->getIntegerSequence(lQRValues, lMinValue, lMaxValue);
	for(unsigned int j = 0; j < lIntegerVector->size(); ++j) (*lIntegerVector)[j] = lQRValues[j];
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Integer vector initialized as: " << *lIntegerVector);
	Beagle_StackTraceEndM();
}
