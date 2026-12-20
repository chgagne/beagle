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
 *  \file   Beagle/CMA/MutationCMAFltVecOp.cpp
 *  \brief  Source code of class CMA::MutationCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"

#include <cfloat>
#include <float.h>

using namespace Beagle;


/*!
 *  \brief Constructs the CMA-ES mutation operator.
 *  \param inMutationPbName Register key of the mutation probability, passed to
 *    Beagle::EC::MutationOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
CMA::MutationCMAFltVecOp::MutationCMAFltVecOp(std::string inMutationPbName,
                                              std::string inName) :
	EC::MutationOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Registers the float bounds and the mutation probability.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::MutationOp::registerParams() (mutation probability), then
 *  registers `fltvec.float.maxvalue` (DoubleArray, DBL_MAX) and
 *  `fltvec.float.minvalue` (DoubleArray, -DBL_MAX), or takes the existing
 *  entries.
 */
void CMA::MutationCMAFltVecOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MutationOp::registerParams(ioSystem);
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
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Keeps a handle to the system's `CMAHolder` component.
 *  \param ioSystem System of the evolution.
 *
 *  Calls Beagle::EC::MutationOp::init(), then keeps the component named
 *  `CMAHolder` if it is a Beagle::CMA::CMAHolder, or a null handle otherwise
 *  (getDemeValues() then looks it up at each call), and the address of
 *  \p ioSystem. See "Threading and life cycle" in the class description.
 */
void CMA::MutationCMAFltVecOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::MutationOp::init(ioSystem);
	Component::Handle lComponent = ioSystem.haveComponent("CMAHolder");
	mHolder = dynamic_cast<CMA::CMAHolder*>(lComponent.getPointer());
	mHolderSystem = &ioSystem;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the strategy values of the deme of a context.
 *  \param ioContext Evolutionary context; gives the system and the deme index.
 *  \return The entry of the deme in the `CMAHolder` component.
 *  \throw Beagle::RunTimeException If the system has no `CMAHolder` component
 *    or it is not a Beagle::CMA::CMAHolder, or if the holder has no entry for the
 *    deme (no CMA replacement strategy has run on it).
 *
 *  Uses the component kept by init() when there is one and the context's system
 *  is the one given to init(); otherwise looks it up by name in the context's
 *  system. Writes nothing (see the class description, Threading).
 */
CMA::CMAValues& CMA::MutationCMAFltVecOp::getDemeValues(Context& ioContext)
{
	Beagle_StackTraceBeginM();
	CMA::CMAHolder* lCMAHolder = (&ioContext.getSystem() == mHolderSystem) ? mHolder.getPointer() : NULL;
	if(lCMAHolder == NULL) {
		// getComponent() throws if the system has no component of that name.
		Component::Handle lHolderComponent = ioContext.getSystem().getComponent("CMAHolder");
		lCMAHolder = dynamic_cast<CMA::CMAHolder*>(lHolderComponent.getPointer());
		if(lCMAHolder == NULL)
			throw Beagle_RunTimeExceptionM("Component named 'CMAHolder' found is not of the good type!");
	}
	// The component kept by init() must still be the system's (see the class description).
	Beagle_AssertM(lCMAHolder == ioContext.getSystem().haveComponent("CMAHolder").getPointer());
	CMA::CMAHolder::iterator lIterVal = lCMAHolder->find(ioContext.getDemeIndex());
	if(lIterVal == lCMAHolder->end()) {
		std::ostringstream lOSS;
		lOSS << "CMA values of index '" << ioContext.getDemeIndex() << "' not found in CMA holder ";
		lOSS << "component. Consider having a breeding pipeline with an appropriate CMA replacement ";
		lOSS << "strategy that would correctly initialize the CMA values at the given index.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return lIterVal->second;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a CMA-ES step \f$\sigma B D z\f$ to the float vector of an individual.
 *  \param ioIndividual Individual to mutate; must hold one
 *    Beagle::FltVec::FloatVector, which is changed in place.
 *  \param ioContext Evolutionary context; gives the deme index, the system's
 *    randomizer, components and logger.
 *  \return Always true.
 *  \throw Beagle::RunTimeException If the individual does not hold exactly one
 *    genotype, if the system has no `CMAHolder` component or it is not a
 *    Beagle::CMA::CMAHolder, if the holder has no entry for the deme (no CMA
 *    replacement strategy has run on it), if the vector size differs from
 *    the dimension of the deme's strategy, or if \f$B\f$ is not a square matrix
 *    of that dimension (since 4.1.0; Debug builds asserted it before).
 *
 *  See the class description for the draw and the bounds.
 */
bool CMA::MutationCMAFltVecOp::mutate(Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Applying CMA-ES mutation"));

	if(ioIndividual.size() != 1) throw Beagle_RunTimeExceptionM(
		"CMA-ES mutation can't be applied on individuals composed by more than one float vector");

	CMA::CMAValues& lValues = getDemeValues(ioContext);

	FltVec::FloatVector::Handle lVector = castHandleT<FltVec::FloatVector>(ioIndividual[0]);
	if(lVector->size() != (unsigned int)lValues.mD.eigen().size()) {
		std::ostringstream lOSS;
		lOSS << "CMA-ES mutation of a float vector of " << lVector->size() << " values with a strategy of dimension ";
		lOSS << lValues.mD.eigen().size() << " (deme " << ioContext.getDemeIndex() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	if((lValues.mB.eigen().rows() != lValues.mD.eigen().size()) || (lValues.mB.eigen().cols() != lValues.mD.eigen().size())) {
		std::ostringstream lOSS;
		lOSS << "CMA-ES mutation with a matrix B of " << lValues.mB.eigen().rows() << " x " << lValues.mB.eigen().cols();
		lOSS << " and a vector D of " << lValues.mD.eigen().size() << " values (deme " << ioContext.getDemeIndex() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	const unsigned int     lN = lVector->size();
	const double           lSigma = lValues.mSigma.getWrappedValue();
	const Eigen::VectorXd& lD = lValues.mD.eigen();
	Randomizer&            lRandom = ioContext.getSystem().getRandomizer();
	// The draw z (scaled by sigma D) and the step B D z: on the stack up to
	// MaxStackDimension elements, so that no heap vector is made per child, and
	// in vectors local to the call above. Eigen::Map keeps the product of the
	// Eigen::VectorXd operands it replaces (same kernel, same summation order).
	double          lStackArz[MaxStackDimension];
	double          lStackMutFactor[MaxStackDimension];
	Eigen::VectorXd lHeapArz, lHeapMutFactor;
	double*         lArzData = lStackArz;
	double*         lMutFactorData = lStackMutFactor;
	if(lN > MaxStackDimension) {
		lHeapArz.resize(lN);
		lHeapMutFactor.resize(lN);
		lArzData = lHeapArz.data();
		lMutFactorData = lHeapMutFactor.data();
	}
	Eigen::Map<Eigen::VectorXd> lArz(lArzData, lN);
	Eigen::Map<Eigen::VectorXd> lMutFactor(lMutFactorData, lN);
	for(unsigned int i = 0; i < lN; ++i) {
		double lStdErr = lSigma * lD[i];
		if(isNaN(lStdErr) || (lStdErr < 0.)) {
			lArz[i] = 0.0;
			std::ostringstream lOSS;
			lOSS << "WARNING: standard deviation for CMA-ES mutation over the " << uint2ordinal(i + 1);
			lOSS << " principal component is NaN or negative (" << lStdErr << "). ";
			lOSS << "Mutation of this component has been cancelled.";
			Beagle_LogBasicM(ioContext.getSystem().getLogger(), lOSS.str());
		} else
			lArz[i] = lRandom.rollGaussian(0.0, lStdErr);
	}
	// B D z: column i of B goes with D[i], whatever the order of the eigenvalues.
	lMutFactor.noalias() = lValues.mB.eigen() * lArz;
	for(unsigned int i = 0; i < lN; ++i) {
		const double lMaxVal = i < mMaxValue->size() ? (*mMaxValue)[i] : mMaxValue->back();
		const double lMinVal = i < mMinValue->size() ? (*mMinValue)[i] : mMinValue->back();
		(*lVector)[i] += lMutFactor[i];
		if((*lVector)[i] > lMaxVal) (*lVector)[i] = lMaxVal;
		if((*lVector)[i] < lMinVal) (*lVector)[i] = lMinVal;
	}


	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lVector);
	return true;
	Beagle_StackTraceEndM();
}
