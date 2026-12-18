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
 *  \file   Beagle/FltVec/InitUniformOp.cpp
 *  \brief  Source code of class FltVec::InitUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/FltVec.hpp"

#include <cmath>
#include <sstream>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs the operator.
 *  \param inFloatVectorSize Size of the vectors; becomes the default of
 *    `fltvec.init.vectorsize` if the key is not registered yet and the package
 *    gave it no default.
 *  \param inReproProbaName Register key of the reproduction probability, passed to
 *    Beagle::EC::InitializationOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
FltVec::InitUniformOp::InitUniformOp(unsigned int inFloatVectorSize,
                                     std::string  inReproProbaName,
                                     std::string  inName) :
	EC::InitializationOp(inReproProbaName, inName),
	mFloatVectorSize(new UInt(inFloatVectorSize))
{ }


/*!
 *  \brief Registers the vector size, the bounds and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::InitializationOp::registerParams(), then registers
 *  `fltvec.init.vectorsize` (UInt, default the constructor argument, or the
 *  package's default), `fltvec.initunif.maxvalue` (DoubleArray, 1.0),
 *  `fltvec.initunif.minvalue` (-1.0) and `fltvec.float.inc` (0.0), or takes the
 *  existing entries. From then on the operator's handles are the register's
 *  entries.
 */
void FltVec::InitUniformOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::InitializationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Initial float vectors sizes",
			"UInt",
			mFloatVectorSize->serialize(),
			"Float vector size of initialized individuals.");
		mFloatVectorSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("fltvec.init.vectorsize", mFloatVectorSize, lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Maximum initialization values assigned to vector's floats. ";
		lOSS << "Value can be a scalar, which limit the initialization value for all float ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the maximum initialization value is smaller than the ";
		lOSS << "float vector size, the limit used for the last values of the float vector ";
		lOSS << "is equal to the last value of the maximum initialization value vector.";
		Register::Description lDescription(
			"Maximum initialization values",
			"DoubleArray",
			"1.0",
			lOSS.str());
		mMaxInitValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.initunif.maxvalue", new DoubleArray(1, 1.0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Minimum initialization values assigned to vector's floats. ";
		lOSS << "Value can be a scalar, which limit the initialization value for all float ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the minimum initialization value is smaller than the ";
		lOSS << "float vector size, the limit used for the last values of the float vector ";
		lOSS << "is equal to the last value of the minimum initialization value vector.";
		Register::Description lDescription(
			"Minimum initialization values",
			"DoubleArray",
			"-1.0",
			lOSS.str());
		mMinInitValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.initunif.minvalue", new DoubleArray(1, -1.0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Increments of valid values assigned to vector's floats. ";
		lOSS << "Value can be a scalar, which limit the value for all float ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the value is not evenly divisible by the ";
		lOSS << "increment, the value will be set to the closest valid ";
		lOSS << "value.";
		Register::Description lDescription(
			"Increments of valid values",
			"DoubleArray",
			"0.0",
			lOSS.str());
		mIncValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.float.inc", new DoubleArray(1, 0.0), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the genotypes of an individual by one random float vector.
 *  \param outIndividual Individual to initialize; its genotypes are removed and
 *    replaced by one vector of `fltvec.init.vectorsize` values.
 *  \param ioContext Evolutionary context; the system's factory, randomizer and
 *    logger are used.
 *  \throw Beagle::ValidationException If `fltvec.init.vectorsize` is 0 or a
 *    bound, increment array is empty.
 *
 *  The vector is allocated through the factory's `Genotype` concept. Each value is
 *  drawn uniformly between its position's initialization bounds, then rounded to
 *  the increment grid; see the class description.
 */
void FltVec::InitUniformOp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mFloatVectorSize->getWrappedValue() > 0, "fltvec.init.vectorsize", "0");
	Beagle_ValidateParameterM(!mMaxInitValue->empty(), "fltvec.initunif.maxvalue", "empty");
	Beagle_ValidateParameterM(!mMinInitValue->empty(), "fltvec.initunif.minvalue", "empty");
	Beagle_ValidateParameterM(!mIncValue->empty(), "fltvec.float.inc", "empty");
	const Factory&                     lFactory = ioContext.getSystem().getFactory();
	FltVec::FloatVector::Alloc::Handle lFloatVectorAlloc =
		castHandleT<FltVec::FloatVector::Alloc>(lFactory.getConceptAllocator("Genotype"));
	FltVec::FloatVector::Handle lFloatVector =
		castHandleT<FltVec::FloatVector>(lFloatVectorAlloc->allocate());
	lFloatVector->resize(mFloatVectorSize->getWrappedValue());
	outIndividual.clear();
	outIndividual.push_back(lFloatVector);
	for(unsigned int j = 0; j < lFloatVector->size(); ++j) {
		const double lMaxVal = j < mMaxInitValue->size() ? (*mMaxInitValue)[j] : mMaxInitValue->back();
		const double lMinVal = j < mMinInitValue->size() ? (*mMinInitValue)[j] : mMinInitValue->back();
		const double lIncVal = j < mIncValue->size() ? (*mIncValue)[j] : mIncValue->back();
		(*lFloatVector)[j] = ioContext.getSystem().getRandomizer().rollUniform(lMinVal, lMaxVal);
		if(std::fabs(lIncVal) > 1e-12) {
			(*lFloatVector)[j] = lIncVal * round((*lFloatVector)[j] / lIncVal);
			if((*lFloatVector)[j] > lMaxVal) (*lFloatVector)[j] -= lIncVal;
			if((*lFloatVector)[j] < lMinVal) (*lFloatVector)[j] += lIncVal;
		}
	}

	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lFloatVector);
	Beagle_StackTraceEndM();
}
