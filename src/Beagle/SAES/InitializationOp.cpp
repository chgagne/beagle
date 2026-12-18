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
 *  \file   Beagle/SAES/InitializationOp.cpp
 *  \brief  Source code of class SAES::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/SAES.hpp"

#include <cfloat>
#include <float.h>
#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs an SA-ES initialization operator.
 *  \param inVectorSize Default number of pairs, used as the default of
 *    `saes.init.vectorsize` unless a package set another.
 *  \param inReproProbaName Register key of the reproduction probability, passed
 *    to Beagle::EC::InitializationOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SAES::InitializationOp::InitializationOp(unsigned int inVectorSize,
                                         std::string  inReproProbaName,
                                         std::string  inName) :
	EC::InitializationOp(inReproProbaName, inName),
	mVectorSize(new UInt(inVectorSize))
{ }


/*!
 *  \brief Registers the initialization parameters and those of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::InitializationOp::registerParams(), then registers
 *  `saes.init.vectorsize`, `saes.value.max`, `saes.value.min`, `saes.init.mean`
 *  and `saes.init.strategy`, or takes the existing entries (see the class
 *  description for types and defaults). From then on the operator's vector size
 *  is the register entry.
 */
void SAES::InitializationOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::InitializationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Initial SA-ES vectors size",
			"UInt",
			mVectorSize->serialize(),
			"SA-ES vectors size used for initialization.");
		mVectorSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("saes.init.vectorsize", mVectorSize, lDescription));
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
	{
		Register::Description lDescription(
			"Mean value for SA-ES initialization",
			"DoubleArray",
			"0.0",
			"Mean of values used when initializing SA-ES vectors.");
		mMeanInitValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("saes.init.mean", new DoubleArray(1, 0.0), lDescription));
	}
	{
		Register::Description lDescription(
			"Initial strategy parameter value",
			"DoubleArray",
			"1.0",
			"Initial strategy parameter value used to initialize SA-ES vectors.");
		mInitStrategyValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("saes.init.strategy", new DoubleArray(1, 1.0), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the genotypes of an individual by one new random PairVector.
 *  \param outIndividual Individual whose genotypes are cleared and replaced.
 *  \param ioContext Evolutionary context; its factory and randomizer are used.
 *  \throw Beagle::ValidationException If `saes.init.vectorsize` is 0 or a bound,
 *    mean or strategy array is empty.
 *
 *  Draws each value from \f$N(\mu_i, s_i^2)\f$, clamps it to the bounds and
 *  sets its strategy to \f$s_i\f$, as described in the class description.
 */
void SAES::InitializationOp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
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
	for(unsigned int j = 0; j < lVector->size(); ++j) {
		const double lMaxVal = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
		const double lMinVal = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
		const double lMeanVal = j < mMeanInitValue->size() ? (*mMeanInitValue)[j] : mMeanInitValue->back();
		const double lStrategy = j < mInitStrategyValue->size() ? (*mInitStrategyValue)[j] : mInitStrategyValue->back();
		(*lVector)[j].mValue = ioContext.getSystem().getRandomizer().rollGaussian(lMeanVal, lStrategy);
		if((*lVector)[j].mValue > lMaxVal) (*lVector)[j].mValue = lMaxVal;
		if((*lVector)[j].mValue < lMinVal) (*lVector)[j].mValue = lMinVal;
		(*lVector)[j].mStrategy = lStrategy;
	}
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);
	Beagle_StackTraceEndM();
}
