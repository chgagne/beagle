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
 *  \file   Beagle/CMA/MutationQRCMAFltVecOp.cpp
 *  \brief  Source code of class CMA::MutationQRCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"

#include <cfloat>
#include <float.h>

using namespace Beagle;


/*!
 *  \brief Constructs the quasi-random CMA-ES mutation operator.
 *  \param inMutationPbName Register key of the mutation probability, passed to
 *    Beagle::EC::MutationOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
CMA::MutationQRCMAFltVecOp::MutationQRCMAFltVecOp(std::string inMutationPbName,
                                                  std::string inName) :
	MutationCMAFltVecOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Registers the parameters of the base class and adds the QuasiRandom component if missing.
 *  \param ioSystem System whose register receives the parameters and which
 *    receives a new Beagle::QuasiRandom component (of dimensionality 0) if it has
 *    no component named `QuasiRandom`.
 */
void CMA::MutationQRCMAFltVecOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	CMA::MutationCMAFltVecOp::registerParams(ioSystem);
	Component::Handle lQRComponent = ioSystem.haveComponent("QuasiRandom");
	if(lQRComponent == NULL) ioSystem.addComponent(new QuasiRandom);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the dimensionality of the QuasiRandom component if no operator set it yet.
 *  \param ioSystem System of the evolution; its QuasiRandom component, register
 *    and randomizer are used.
 *  \throw Beagle::RunTimeException If the component's dimensionality is 0 and
 *    `fltvec.init.vectorsize` is not registered.
 *
 *  Calls Beagle::CMA::MutationCMAFltVecOp::init(); then, if the component's
 *  dimensionality is 0, resets it to `fltvec.init.vectorsize`, with scrambling
 *  drawn from the system's randomizer.
 */
void CMA::MutationQRCMAFltVecOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	CMA::MutationCMAFltVecOp::init(ioSystem);
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioSystem.getComponent("QuasiRandom"));
	if(lQRComponent->getDimensionality() == 0) {
		if(ioSystem.getRegister().isRegistered("fltvec.init.vectorsize")) {
			UInt::Handle lFloatVectorSize =
				castHandleT<UInt>(ioSystem.getRegister()["fltvec.init.vectorsize"]);
			lQRComponent->reset(lFloatVectorSize->getWrappedValue(), ioSystem.getRandomizer());
		} else {
			std::ostringstream lOSS;
			lOSS << "Could not post-initialize operator '" << getName() << "'. Looking for ";
			lOSS << "setting up the QuasiRandom component with a dimensionality equal to ";
			lOSS << "initial vector size parameter ('fltvec.init.vectorsize'), but this parameter ";
			lOSS << "is not present in the register.";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a CMA-ES step \f$\sigma B D z\f$ to the float vector, with a quasi-random \f$z\f$.
 *  \param ioIndividual Individual to mutate; must hold one
 *    Beagle::FltVec::FloatVector, which is changed in place.
 *  \param ioContext Evolutionary context; gives the deme index, the system's
 *    components and logger.
 *  \return Always true.
 *  \throw Beagle::RunTimeException If the individual does not hold exactly one
 *    genotype, if the system has no `CMAHolder` component or it is not a
 *    Beagle::CMA::CMAHolder, if the holder has no entry for the deme, or if the
 *    vector size differs from the dimension of the deme's strategy or from the
 *    dimensionality of the QuasiRandom component.
 *
 *  Takes the next Gaussian vector of the QuasiRandom component (inside the
 *  OpenMP critical section `Beagle_QuasiRandom`), scales element \e i by
 *  \f$\sigma D_i\f$, then proceeds as Beagle::CMA::MutationCMAFltVecOp::mutate().
 *  The vector's size must equal the component's dimensionality (checked in
 *  every build since 4.0; Debug builds only before).
 */
bool CMA::MutationQRCMAFltVecOp::mutate(Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	if(ioIndividual.size() != 1) throw Beagle_RunTimeExceptionM(
		"CMA-ES mutation can't be applied on individuals composed by more than one float vector");

	// Get the appropriate CMA values from the CMA holder component.
	// getComponent() throws if the system has no component of that name.
	Component::Handle      lHolderComponent = ioContext.getSystem().getComponent("CMAHolder");
	CMA::CMAHolder::Handle lCMAHolder = dynamic_cast<CMA::CMAHolder*>(lHolderComponent.getPointer());
	if(lCMAHolder == NULL)
		throw Beagle_RunTimeExceptionM("Component named 'CMAHolder' found is not of the good type!");
	CMA::CMAHolder::iterator lIterVal = lCMAHolder->find(ioContext.getDemeIndex());
	if(lIterVal == lCMAHolder->end()) {
		std::ostringstream lOSS;
		lOSS << "CMA values of index '" << ioContext.getDemeIndex() << "' not found in CMA holder ";
		lOSS << "component. Consider having a breeding pipeline with an appropriate CMA replacement ";
		lOSS << "strategy that would correctly initialize the CMA values at the given index.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	CMA::CMAValues& lValues = lIterVal->second;

	FltVec::FloatVector::Handle lVector = castHandleT<FltVec::FloatVector>(ioIndividual[0]);
	if(lVector->size() != (unsigned int)lValues.mD.eigen().size()) {
		std::ostringstream lOSS;
		lOSS << "CMA-ES mutation of a float vector of " << lVector->size() << " values with a strategy of dimension ";
		lOSS << lValues.mD.eigen().size() << " (deme " << ioContext.getDemeIndex() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	const double           lSigma = lValues.mSigma.getWrappedValue();
	const Eigen::VectorXd& lD = lValues.mD.eigen();
	Eigen::VectorXd        lArz(lVector->size());
	QuasiRandom::Handle    lQRComponent =
		castHandleT<QuasiRandom>(ioContext.getSystem().getComponent("QuasiRandom"));
#pragma omp critical(Beagle_QuasiRandom)
	lQRComponent->getGaussianVector(lArz);
	if(lVector->size() != (unsigned int)lArz.size()) {
		std::ostringstream lOSS;
		lOSS << "CMA-ES quasi-random mutation of a float vector of " << lVector->size() << " values, but the ";
		lOSS << "QuasiRandom component has dimensionality " << lArz.size() << "!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	for(unsigned int i = 0; i < lVector->size(); ++i) {
		double lStdErr = lSigma * lD[i];
		if(isNaN(lStdErr) || (lStdErr < 0.)) {
			lArz[i] = 0.0;
			std::ostringstream lOSS;
			lOSS << "WARNING: standard deviation for derandomized CMA-ES mutation over the ";
			lOSS << uint2ordinal(i + 1);
			lOSS << " principal component is NaN or negative (" << lStdErr << "). ";
			lOSS << "Mutation of this component has been cancelled.";
			Beagle_LogBasicM(ioContext.getSystem().getLogger(), lOSS.str());
		} else
			lArz[i] *= lStdErr;
	}
	// B D z: column i of B goes with D[i], whatever the order of the eigenvalues.
	const Eigen::VectorXd lMutFactor = lValues.mB.eigen() * lArz;
	Beagle_AssertM((unsigned int)lMutFactor.size() == lVector->size());
	for(unsigned int i = 0; i < lVector->size(); ++i) {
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
