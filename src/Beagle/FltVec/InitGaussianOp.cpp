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
 *  \file   Beagle/FltVec/InitGaussianOp.cpp
 *  \brief  Source code of class FltVec::InitGaussianOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/FltVec.hpp"

#include <cmath>
#include <cfloat>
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
FltVec::InitGaussianOp::InitGaussianOp(unsigned int inFloatVectorSize,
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
 *  package's default), `fltvec.initgauss.maxvalue` (DoubleArray, `DBL_MAX`),
 *  `fltvec.initgauss.minvalue` (`-DBL_MAX`), `fltvec.float.inc` (0.0),
 *  `fltvec.initgauss.mean` (0.0) and `fltvec.initgauss.stdev` (1.0), or takes the
 *  existing entries. From then on the operator's handles are the register's
 *  entries.
 */
void FltVec::InitGaussianOp::registerParams(System& ioSystem)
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
			dbl2str(DBL_MAX),
			lOSS.str());
		mMaxInitValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.initgauss.maxvalue", new DoubleArray(1, DBL_MAX), lDescription));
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
			dbl2str(-DBL_MAX),
			lOSS.str());
		mMinInitValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.initgauss.minvalue", new DoubleArray(1, -DBL_MAX), lDescription));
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
	{
		std::ostringstream lOSS;
		lOSS << "Mean of Gaussian distribution used to initialize the vector's floats. ";
		lOSS << "Value can be a scalar, which parametrizes the initialization value for all float ";
		lOSS << "vector parameters, or a vector which parametrizes the value for the parameters ";
		lOSS << "individually. If the minimum initialization value is smaller than the ";
		lOSS << "float vector size, the mean used for the last values of the float vector ";
		lOSS << "is equal to the last value of the mu vector.";
		Register::Description lDescription(
			"Gaussian mean initialization values",
			"DoubleArray",
			"0.0",
			lOSS.str());
		mMean = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.initgauss.mean", new DoubleArray(1, 0.0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Standard deviation of Gaussian distribution used to initialize the vector's floats. ";
		lOSS << "Value can be a scalar, which parametrizes the initialization value for all float ";
		lOSS << "vector parameters, or a vector which parametrizes the value for the parameters ";
		lOSS << "individually. If the minimum initialization value is smaller than the ";
		lOSS << "float vector size, the mean used for the last values of the float vector ";
		lOSS << "is equal to the last value of the mu vector.";
		Register::Description lDescription(
			"Gaussian stdev initialization values",
			"DoubleArray",
			"1.0",
			lOSS.str());
		mStdev = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.initgauss.stdev", new DoubleArray(1, 1.0), lDescription));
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
 *    bound, increment, mean or deviation array is empty.
 *
 *  The vector is allocated through the factory's `Genotype` concept. Each value is
 *  drawn from its position's normal distribution, clamped to the initialization
 *  bounds and rounded to the increment grid; see the class description.
 */
void FltVec::InitGaussianOp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mFloatVectorSize->getWrappedValue() > 0, "fltvec.init.vectorsize", "0");
	Beagle_ValidateParameterM(!mMaxInitValue->empty(), "fltvec.initgauss.maxvalue", "empty");
	Beagle_ValidateParameterM(!mMinInitValue->empty(), "fltvec.initgauss.minvalue", "empty");
	Beagle_ValidateParameterM(!mIncValue->empty(), "fltvec.float.inc", "empty");
	Beagle_ValidateParameterM(!mMean->empty(), "fltvec.initgauss.mean", "empty");
	Beagle_ValidateParameterM(!mStdev->empty(), "fltvec.initgauss.stdev", "empty");
	const Factory&                     lFactory = ioContext.getSystem().getFactory();
	FltVec::FloatVector::Alloc::Handle lVectorAlloc =
		castHandleT<FltVec::FloatVector::Alloc>(lFactory.getConceptAllocator("Genotype"));
	FltVec::FloatVector::Handle lVector =
		castHandleT<FltVec::FloatVector>(lVectorAlloc->allocate());
	lVector->resize(mFloatVectorSize->getWrappedValue());
	outIndividual.clear();
	outIndividual.push_back(lVector);
	for(unsigned int j = 0; j < lVector->size(); ++j) {
		const double lMaxVal = j < mMaxInitValue->size() ? (*mMaxInitValue)[j] : mMaxInitValue->back();
		const double lMinVal = j < mMinInitValue->size() ? (*mMinInitValue)[j] : mMinInitValue->back();
		const double lIncVal = j < mIncValue->size() ? (*mIncValue)[j] : mIncValue->back();
		const double lMean = j < mMean->size() ? (*mMean)[j] : mMean->back();
		const double lStdev = j < mStdev->size() ? (*mStdev)[j] : mStdev->back();
		(*lVector)[j] = ioContext.getSystem().getRandomizer().rollGaussian(lMean, lStdev);
		if((*lVector)[j] > lMaxVal) (*lVector)[j] = lMaxVal;
		if((*lVector)[j] < lMinVal) (*lVector)[j] = lMinVal;
		if(std::fabs(lIncVal) > 1e-12) {
			(*lVector)[j] = lIncVal * round((*lVector)[j] / lIncVal);
			if((*lVector)[j] > lMaxVal) (*lVector)[j] -= lIncVal;
			if((*lVector)[j] < lMinVal) (*lVector)[j] += lIncVal;
		}
	}

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		*lVector);
	Beagle_StackTraceEndM();
}
