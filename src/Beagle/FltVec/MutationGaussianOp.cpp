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
 *  \file   Beagle/FltVec/MutationGaussianOp.cpp
 *  \brief  Source code of class FltVec::MutationGaussianOp.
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
 *  \brief Constructs a Gaussian mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability,
 *    passed to Beagle::EC::MutationOp.
 *  \param inMutateFloatPbName Register key of the probability of mutating each value.
 *  \param inMutateGaussMuName Register key of the means of the noise.
 *  \param inMutateGaussSigmaName Register key of the standard deviations of the noise.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
FltVec::MutationGaussianOp::MutationGaussianOp(std::string inMutationPbName,
                                               std::string inMutateFloatPbName,
                                               std::string inMutateGaussMuName,
                                               std::string inMutateGaussSigmaName,
                                               std::string inName) :
	MutationOp(inMutationPbName, inName),
	mMutateFloatPbName(inMutateFloatPbName),
	mMutateGaussMuName(inMutateGaussMuName),
	mMutateGaussSigmaName(inMutateGaussSigmaName)
{ }


/*!
 *  \brief Registers the probabilities, the noise parameters, the bounds and the increments.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the individual mutation probability (default 1.0) before calling
 *  Beagle::EC::MutationOp::registerParams(), so that this default prevails over
 *  the base class's 0.1, then the value probability, the means, the deviations,
 *  `fltvec.float.maxvalue`, `fltvec.float.minvalue` and `fltvec.float.inc` (see
 *  the class description). An entry that already exists is taken as is.
 */
void FltVec::MutationGaussianOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Indiv. Gaussian mutation prob.",
			"Double",
			"1.0",
			"Gaussian mutation probability for each real-valued individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(1.0), lDescription));
	}
	MutationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Value's Gaussian mutation prob.",
			"Float",
			"0.1",
			"Single value Gaussian mutation probability for the real-valued individual.");
		mMutateFloatPb = castHandleT<Float>(
			ioSystem.getRegister().insertEntry(mMutateFloatPbName, new Float(0.1f), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Mean of values added to real-values vector numbers at each Gaussian mutation. ";
		lOSS << "Value can be a scalar, which state the mu value for all float ";
		lOSS << "vector parameters, or a vector which state the mu for the parameters ";
		lOSS << "individually. If the mu vector size is smaller than the ";
		lOSS << "float vector size, the mu used for the last values of the float vector ";
		lOSS << "is equal to the last value of the mu vector.";
		Register::Description lDescription(
			"Gaussian mutation mean",
			"DoubleArray",
			"0.0",
			lOSS.str());
		mMutateGaussMu = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry(mMutateGaussMuName, new DoubleArray(1, 0.0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Standard deviation of values added to real-values vector numbers at ";
		lOSS << "each Gaussian mutation. Value can be a scalar, which state the sigma for ";
		lOSS << "all float vector parameters, or a vector which state the sigma ";
		lOSS << "for the parameters individually. If the sigma vector size is smaller than the ";
		lOSS << "float vector size, the sigma used for the last values of the ";
		lOSS << "float vector is equal to the last value of the sigma vector.";
		Register::Description lDescription(
			"Gaussian mutation std deviation",
			"DoubleArray",
			"0.1",
			lOSS.str());
		mMutateGaussSigma = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry(mMutateGaussSigmaName, new DoubleArray(1, 0.1), lDescription));
	}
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
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds Gaussian noise to some values of each float vector of an individual.
 *  \param ioIndividual Individual to mutate; all its genotypes must be float vectors.
 *  \param ioContext Evolutionary context; the system's randomizer and logger are used.
 *  \return True if at least one value was mutated.
 *  \throw Beagle::ValidationException If a bound, increment, mean or deviation
 *    array is empty, or if a deviation used is negative.
 *
 *  See the class description for the algorithm. Each value costs one uniform
 *  draw, and each mutated value one Gaussian draw. The per-vector log message
 *  "has been mutated" is based on the flag for the whole individual, so after a
 *  first mutated vector, the following vectors are also reported as mutated.
 */
bool FltVec::MutationGaussianOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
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
		string("Gaussian mutations with mean of ") +
			mMutateGaussMu->serialize() +
			string(", and standard deviation of ") +
			mMutateGaussSigma->serialize());

	Randomizer& lRandom = ioContext.getSystem().getRandomizer();
	const float lMutateFloatPb = mMutateFloatPb->getWrappedValue();
	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		FltVec::FloatVector* lVector = &castObjectT<FltVec::FloatVector&>(*ioIndividual[i]);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			string("Gaussian mutation the ") + uint2ordinal(i + 1) + " float vector");
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);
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
				const double lMValue = lRandom.rollGaussian(lMu, lSigma);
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
					string("Gaussian mutating by adding ") + dbl2str(lMValue) +
						string(" to the value at the index ") + uint2str(j) +
						string(" of the float vector"));
			}
		}
		if(lGenotypeMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The float vector has been mutated");
			Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);
		} else {
			Beagle_LogVerboseM(ioContext.getSystem().getLogger(), "The float vector has not been mutated");
		}
	}
	return lMutated;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's register keys from its XML element.
 *  \param inIter XML node of the operator's element.
 *  \param ioSystem Evolutionary system (unused).
 *  \throw Beagle::IOException If the node is not an element named after the operator.
 *
 *  The attributes `mutationpb`, `mutfloatpb`, `mutgaussmu` and `mutgausssigma`,
 *  when present and not empty, replace the keys of the individual probability,
 *  the value probability, the means and the deviations.
 */
void FltVec::MutationGaussianOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	string lMutationPbReadName = inIter->getAttribute("mutationpb");
	if(lMutationPbReadName.empty() == false) mMutationPbName = lMutationPbReadName;
	string lMutateFloatPbReadName = inIter->getAttribute("mutfloatpb");
	if(lMutateFloatPbReadName.empty() == false) mMutateFloatPbName = lMutateFloatPbReadName;
	string lMutateGaussMuReadName = inIter->getAttribute("mutgaussmu");
	if(lMutateGaussMuReadName.empty() == false) mMutateGaussMuName = lMutateGaussMuReadName;
	string lMutateGaussSigmaReadName = inIter->getAttribute("mutgausssigma");
	if(lMutateGaussSigmaReadName.empty() == false) mMutateGaussSigmaName = lMutateGaussSigmaReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes `mutationpb`, `mutfloatpb`, `mutgaussmu` and `mutgausssigma`.
 *  \param ioStreamer XML streamer, positioned in the operator's open element.
 *  \param inIndent Whether XML output should be indented.
 */
void FltVec::MutationGaussianOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("mutfloatpb", mMutateFloatPbName);
	ioStreamer.insertAttribute("mutgaussmu", mMutateGaussMuName);
	ioStreamer.insertAttribute("mutgausssigma", mMutateGaussSigmaName);
	Beagle_StackTraceEndM();
}
