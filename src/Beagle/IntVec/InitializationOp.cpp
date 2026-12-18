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
 *  \file   Beagle/IntVec/InitializationOp.cpp
 *  \brief  Source code of class IntVec::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"

#include <cmath>
#include <sstream>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a uniform integer vector initialization operator.
 *  \param inIntVectorSize Size of the vectors, registered as the default of
 *    `intvec.init.vectorsize` unless a default was already set (see the class
 *    description).
 *  \param inReproProbaName Register key of the reproduction probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::InitializationOp::InitializationOp(unsigned int inIntVectorSize,
                                           std::string  inReproProbaName,
                                           std::string  inName) :
	EC::InitializationOp(inReproProbaName, inName),
	mIntVectorSize(new UInt(inIntVectorSize))
{ }


/*!
 *  \brief Replaces the genotypes of an individual by one integer vector of uniform random values.
 *  \param outIndividual Individual to initialize; its genotypes are removed first.
 *  \param ioContext Evolutionary context; its system's factory, randomizer and
 *    logger are used.
 *  \throw Beagle::ValidationException If `intvec.init.vectorsize` is 0,
 *    if a bound array is empty, or if a maximum is below its minimum.
 *
 *  See the class description for the ranges and the draw.
 */
void IntVec::InitializationOp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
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
	for(unsigned int j = 0; j < lIntegerVector->size(); ++j) {
		const int lMaxVal = j < mMaxInitValue->size() ? (*mMaxInitValue)[j] : mMaxInitValue->back();
		const int lMinVal = j < mMinInitValue->size() ? (*mMinInitValue)[j] : mMinInitValue->back();
		Beagle_ValidateParameterM(lMaxVal >= lMinVal, "intvec.init.maxvalue", "below intvec.init.minvalue");
		// The range and the sum are computed in 64 bits: with the default bounds,
		// INT_MIN and INT_MAX, lMaxVal-lMinVal does not fit in an int.
		const long long lRange = (long long)lMaxVal - (long long)lMinVal;
		const long long lRandVal = (long long)ioContext.getSystem().getRandomizer().rollInteger(0, (unsigned long)lRange);
		(*lIntegerVector)[j] = (int)(lRandVal + lMinVal);
	}
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Integer vector initialized as: " << *lIntegerVector);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the vector size and the bounds, and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::InitializationOp::registerParams(), then registers
 *  `intvec.init.vectorsize` (UInt, the constructor's value),
 *  `intvec.init.maxvalue` (IntArray, `INT_MAX`) and `intvec.init.minvalue`
 *  (IntArray, `INT_MIN`). For each key, an existing entry, or a default set by
 *  Beagle::Register::setEntryDefaultValue(), is taken instead.
 */
void IntVec::InitializationOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::InitializationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Initial integer vectors sizes",
			"UInt",
			mIntVectorSize->serialize(),
			"Integer vector size of initialized individuals.");
		mIntVectorSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("intvec.init.vectorsize", mIntVectorSize, lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Maximum initialization values assigned to vector's integers. ";
		lOSS << "Value can be a scalar, which limit the initialization value for all integers ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the maximum initialization value is smaller than the ";
		lOSS << "integer vector size, the limit used for the last values of the integer vector ";
		lOSS << "is equal to the last value of the maximum initialization value vector.";
		Register::Description lDescription(
			"Maximum initialization values",
			"IntArray",
			int2str(INT_MAX),
			lOSS.str());
		mMaxInitValue = castHandleT<IntArray>(
			ioSystem.getRegister().insertEntry("intvec.init.maxvalue", new IntArray(1, INT_MAX), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Minimum initialization values assigned to vector's integers. ";
		lOSS << "Value can be a scalar, which limit the initialization value for all integer ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the minimum initialization value is smaller than the ";
		lOSS << "integer vector size, the limit used for the last values of the integer vector ";
		lOSS << "is equal to the last value of the minimum initialization value vector.";
		Register::Description lDescription(
			"Minimum initialization values",
			"IntArray",
			int2str(INT_MIN),
			lOSS.str());
		mMinInitValue = castHandleT<IntArray>(
			ioSystem.getRegister().insertEntry("intvec.init.minvalue", new IntArray(1, INT_MIN), lDescription));
	}
	Beagle_StackTraceEndM();
}
