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
 *  \file   Beagle/FltVec/CrossoverBlendOp.cpp
 *  \brief  Source code of class FltVec::CrossoverBlendOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/FltVec.hpp"

#include <cfloat>
#include <float.h>
#include <cmath>
#include <algorithm>
#include <initializer_list>
#include <string>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a blend crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
Beagle::FltVec::CrossoverBlendOp::CrossoverBlendOp(string inMatingPbName, string inName) :
	EC::CrossoverOp(inMatingPbName, inName)
{ }


/*!
 *  \brief Registers the mating probability, the bounds, the increments and \f$\alpha\f$.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mating probability (default 0.3) before calling
 *  Beagle::EC::CrossoverOp::registerParams(), so that this default prevails over
 *  the base class's 0.5, then `fltvec.float.maxvalue`, `fltvec.float.minvalue`,
 *  `fltvec.float.inc` and `fltvec.cxblend.alpha` (see the class description).
 *  An entry that already exists is taken as is.
 */
void Beagle::FltVec::CrossoverBlendOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual blend crossover prob.",
			"Double",
			"0.3",
			"Real-valued FltVec blend crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	CrossoverOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Maximum values assigned to vector's floats. ";
		lOSS << "Value can be a scalar, which limit the value for all float ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the maximum value is smaller than the ";
		lOSS << "float vector size, the limit used for the last values of the float vector ";
		lOSS << "is equal to the last value of the maximum value vector.";
		Register::Description lDescription(
			"Maximum vector values",
			"DoubleArray",
			dbl2str(DBL_MAX),
			lOSS.str());
		mMaxValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.float.maxvalue", new DoubleArray(1, DBL_MAX), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Minimum  values assigned to vector's floats. ";
		lOSS << "Value can be a scalar, which limit the value for all float ";
		lOSS << "vector parameters, or a vector which limit the value for the parameters ";
		lOSS << "individually. If the minimum value is smaller than the ";
		lOSS << "float vector size, the limit used for the last values of the float vector ";
		lOSS << "is equal to the last value of the minimum value vector.";
		Register::Description lDescription(
			"Minimum values",
			"DoubleArray",
			dbl2str(-DBL_MAX),
			lOSS.str());
		mMinValue = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry("fltvec.float.minvalue", new DoubleArray(1, -DBL_MAX), lDescription));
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
		Register::Description lDescription(
			"Blend crossover alpha value",
			"Double",
			"0.5",
			"FltVec blend crossover alpha parameter moduling amplitude of operation.");
		mAlpha = castHandleT<Double>(
			ioSystem.getRegister().insertEntry("fltvec.cxblend.alpha", new Double(0.5), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the values of two individuals by blends of them.
 *  \param ioIndiv1 First individual; its genotypes must be float vectors.
 *  \param ioContext1 Evolutionary context of the first individual; its system's
 *    randomizer and logger are used.
 *  \param ioIndiv2 Second individual; its genotypes must be float vectors.
 *  \param ioContext2 Evolutionary context of the second individual (unused).
 *  \return False if either individual has no genotype, true otherwise.
 *  \throw Beagle::ValidationException If a bound or increment array is empty.
 *
 *  See the class description for the algorithm. Positions past the shorter
 *  vector of a pair, and genotypes past the shorter count, are left unchanged.
 */
bool Beagle::FltVec::CrossoverBlendOp::mate(Beagle::Individual& ioIndiv1,
                                            Beagle::Context&    ioContext1,
                                            Beagle::Individual& ioIndiv2,
                                            Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;
	Beagle_ValidateParameterM(!mMaxValue->empty(), "fltvec.float.maxvalue", "empty");
	Beagle_ValidateParameterM(!mMinValue->empty(), "fltvec.float.minvalue", "empty");
	Beagle_ValidateParameterM(!mIncValue->empty(), "fltvec.float.inc", "empty");

	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv1);
	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv2);

	Randomizer&  lRandom = ioContext1.getSystem().getRandomizer();
	const double lAlpha = mAlpha->getWrappedValue();
	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		FltVec::FloatVector* lFloatVector1 = &castObjectT<FloatVector&>(*ioIndiv1[i]);
		FltVec::FloatVector* lFloatVector2 = &castObjectT<FloatVector&>(*ioIndiv2[i]);
		const unsigned int   lSize = minOf<unsigned int>(lFloatVector1->size(), lFloatVector2->size());
		for(unsigned int j = 0; j < lSize; ++j) {
			const double lMaxVal = j < mMaxValue->size() ? (*mMaxValue)[j] : mMaxValue->back();
			const double lMinVal = j < mMinValue->size() ? (*mMinValue)[j] : mMinValue->back();
			const double lIncVal = j < mIncValue->size() ? (*mIncValue)[j] : mIncValue->back();
			const double lU_i = lRandom.rollUniform();
			const double lGamma_i = ((1.0 + 2.0 * lAlpha) * lU_i) - lAlpha;
			const double lX1_i = (*lFloatVector1)[j];
			const double lX2_i = (*lFloatVector2)[j];
			(*lFloatVector1)[j] = ((1.0 - lGamma_i) * lX1_i) + (lGamma_i * lX2_i);
			(*lFloatVector2)[j] = (lGamma_i * lX1_i) + ((1.0 - lGamma_i) * lX2_i);
			// Clamp to the bounds, then round to the increment and step back
			// inside the bounds, as FltVec::MutationGaussianOp does, so that
			// the values stay on the increment grid.
			for(double* lValue : {&(*lFloatVector1)[j], &(*lFloatVector2)[j]}) {
				if(*lValue > lMaxVal) *lValue = lMaxVal;
				if(*lValue < lMinVal) *lValue = lMinVal;
				if(std::fabs(lIncVal) > 1e-12) {
					*lValue = lIncVal * round(*lValue / lIncVal);
					if(*lValue > lMaxVal) *lValue -= lIncVal;
					if(*lValue < lMinVal) *lValue += lIncVal;
				}
			}
		}
	}

	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv1);
	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv2);

	return true;
	Beagle_StackTraceEndM();
}
