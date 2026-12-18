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
 *  \file   Beagle/CMA/TermCMAOp.cpp
 *  \brief  Source code of class CMA::TermCMAOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the CMA-ES termination operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
CMA::TermCMAOp::TermCMAOp(std::string inName) :
	EC::TerminationOp(inName)
{ }


/*!
 *  \brief Registers `cma.sigma`, `cma.tolval` and `cma.tolcond`.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls the base class registerParams(), then registers
 *  `cma.sigma` (Double, 0.5), `cma.tolval` (Double, 1e-12) and `cma.tolcond`
 *  (Double, 1e14), or takes the existing entries.
 */
void CMA::TermCMAOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	TerminationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"CMA-ES sigma value",
			"Double",
			"0.5",
			"Initial CMA-ES sigma value moduling the mutation step size.");
		mSigma = castHandleT<Double>(
			ioSystem.getRegister().insertEntry("cma.sigma", new Double(0.5), lDescription));
	}
	{
		Register::Description lDescription(
			"CMA-ES tolerance on values",
			"Double",
			"1e-12",
			"Tolerance on variations of the values, used in the CMA-ES termination criterion.");
		mTolX = castHandleT<Double>(
			ioSystem.getRegister().insertEntry("cma.tolval", new Double(1e-12), lDescription));
	}
	{
		Register::Description lDescription(
			"CMA-ES tolerance on condition",
			"Double",
			"1e14",
			"Tolerance on condition number of matrix C, used in the CMA-ES termination criterion.");
		mTolCond = castHandleT<Double>(
			ioSystem.getRegister().insertEntry("cma.tolcond", new Double(1e14), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests the CMA-ES termination criteria on the state of the context's deme.
 *  \param inDeme Deme being processed; not used (the state is in the CMAHolder).
 *  \param ioContext Evolutionary context; gives the generation, the deme index,
 *    the system's components and logger.
 *  \return True if one criterion of the class description holds, false
 *    otherwise and at generation 0, or when the deme has no state.
 *  \throw Beagle::RunTimeException If the system has no `CMAHolder` component,
 *    or if the component of that name is not a Beagle::CMA::CMAHolder.
 */
bool CMA::TermCMAOp::terminate(const Deme& /*ioDeme*/, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// If generation 0, termination criteria not tested.
	if(ioContext.getGeneration() == 0) {
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			"CMA-ES termination criteria are not tested at generation 0");
		return false;
	}

	// Get the appropriate CMA values from the CMA holder component.
	// getComponent() throws if the system has no component of that name.
	Component::Handle      lHolderComponent = ioContext.getSystem().getComponent("CMAHolder");
	CMA::CMAHolder::Handle lCMAHolder = dynamic_cast<CMA::CMAHolder*>(lHolderComponent.getPointer());
	if(lCMAHolder == NULL)
		throw Beagle_RunTimeExceptionM("Component named 'CMAHolder' found is not of the good type!");
	CMA::CMAHolder::iterator lIterVal = lCMAHolder->find(ioContext.getDemeIndex());
	if(lIterVal == lCMAHolder->end()) {
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			"CMA-ES termination criteria not tested as no CMA holder component are found in the system");
		return false;
	}
	CMA::CMAValues& lValues = lIterVal->second;

	// Get dimensionality of the problem.
	const unsigned int lN = lValues.mD.eigen().size();
	if(lN == 0) {
		std::ostringstream lOSS;
		lOSS << "CMA-ES termination criteria not tested as the dimensionality of CMA values for holder ";
		lOSS << "at index '" << ioContext.getDemeIndex();
		lOSS << "' is zero";
		Beagle_LogTraceM(ioContext.getSystem().getLogger(), lOSS.str());
		return false;
	}

	// Compute some general matrices used to evaluate termination conditions.
	// The tests below look at every eigenvalue and every column of B D, so they do not
	// depend on the order of the eigenvalues.
	const Eigen::VectorXd& lD = lValues.mD.eigen();
	const Eigen::VectorXd& lPC = lValues.mPC.eigen();
	const Eigen::VectorXd& lXmean = lValues.mXmean.eigen();
	const Eigen::MatrixXd  lBD = lValues.mB.eigen() * lD.asDiagonal();
	const Eigen::MatrixXd  lC = lBD * lBD.transpose();

	// conditioncov: whether condition number of matrix C exceed some value.
	double lNormC = 0.0;
	double lNormCi = 0.0;
	for(unsigned int i = 0; i < lN; ++i) {
		const double ldi2 = lD[i] * lD[i];
		if(ldi2 > lNormC) lNormC = ldi2;
		if((1.0 / ldi2) > lNormCi) lNormCi = (1.0 / ldi2);
	}
	const double lC_condition = lNormC * lNormCi;
	if(lC_condition > mTolCond->getWrappedValue()) {
		std::ostringstream lOSS;
		lOSS << "Terminating as condition number of matrix C (";
		lOSS << lC_condition << ") is higher than the TolCond tolerance (";
		lOSS << mTolCond->getWrappedValue() << ") [conditioncov]";
		Beagle_LogInfoM(ioContext.getSystem().getLogger(), lOSS.str());
		return true;
	}

	const double lTolX = mTolX->getWrappedValue();
	const double lSigma_0 = mSigma->getWrappedValue();
	const double lSigma_g = lValues.mSigma.getWrappedValue();
	const double lTolVal = lTolX * lSigma_0;

	// [(sigma_0 * sqrt(C(i,i))) < TolX, forall(i)]: whether standard deviation of the normal
	// distribution on all components is smaller than TolX.
	unsigned int lTolXCiiCount = 0;
	for(unsigned int i = 0; i < lN; ++i) {
		if((lSigma_g * std::sqrt(lC(i, i))) < lTolVal)
			++lTolXCiiCount;
		else
			break;
	}

	// [|sigma_g * P_c(i)| < TolX, forall(i)]: whether all components
	// of cumulation path p_c are smaller than TolX.
	unsigned int lTolXPcCount = 0;
	for(unsigned int i = 0; i < lN; ++i) {
		if(std::fabs(lSigma_g * lPC[i]) < lTolVal)
			++lTolXPcCount;
		else
			break;
	}
	if((lTolXCiiCount == lN) && (lTolXPcCount == lN)) {
		std::ostringstream lOSS;
		lOSS << "Terminating as all standard deviations of matrix C (i.e. C(i,i) * sigma_g) (";
		for(unsigned int i = 0; i < lN; ++i) {
			lOSS << (lSigma_g * std::sqrt(lC(i, i)));
			if(i != (lN - 1)) lOSS << ";";
		}
		lOSS << ") and all components of cumulation path (i.e. |sigma_g * P_c|) (";
		for(unsigned int i = 0; i < lN; ++i) {
			lOSS << std::fabs(lSigma_g * lPC[i]);
			if(i != (lN - 1)) lOSS << ";";
		}
		lOSS << ") are smaller than the given minimum (TolX * sigma_0) tolerance (";
		lOSS << lTolVal << ") [TolX]";
		Beagle_LogInfoM(ioContext.getSystem().getLogger(), lOSS.str());
		return true;
	}

	// noeffectaxis: whether modifications over all the principal components of C
	// does not change xmean.
	unsigned int lNoEffectAxisCount = 0;
	for(unsigned int i = 0; i < lN; ++i) {
		const Eigen::VectorXd lBDColI = lBD.col(i) * lValues.mSigma.getWrappedValue();
		unsigned int          lNoEffectAxisCountJ = 0;
		for(unsigned int j = 0; j < lN; ++j) {
			double lXModJ = lXmean[j] + lBDColI[j];
			if(lXModJ == lXmean[j])
				++lNoEffectAxisCountJ;
			else
				break;
		}
		if(lNoEffectAxisCountJ == lN)
			++lNoEffectAxisCount;
		else
			break;
	}
	if(lNoEffectAxisCount == lN) {
		std::ostringstream lOSS;
		lOSS << "Terminating as perturbations of the xmean vector (";
		lOSS << lValues.mXmean.serialize();
		lOSS << ") over all principal components of C, using a actual sigma (";
		lOSS << lValues.mSigma.getWrappedValue();
		lOSS << "), does not change values of xmean [noeffectaxis]";
		Beagle_LogInfoM(ioContext.getSystem().getLogger(), lOSS.str());
		return true;
	}

	// noeffectcoord: whether modifications over all the coordinates does not change xmean.
	unsigned int lNoEffectCoordCount = 0;
	for(unsigned int i = 0; i < lN; ++i) {
		const double lXModI =
			lXmean[i] + (lValues.mSigma.getWrappedValue() * std::sqrt(lC(i, i)));
		if(lXModI == lXmean[i])
			++lNoEffectCoordCount;
		else
			break;
	}
	if(lNoEffectCoordCount == lN) {
		std::ostringstream lOSS;
		lOSS << "Terminating as perturbations over different coordinates of xmean vector (";
		lOSS << lValues.mXmean.serialize();
		lOSS << "), using a actual sigma (" << lValues.mSigma.getWrappedValue();
		lOSS << "), does not change values of xmean [noeffectcoord]";
		Beagle_LogInfoM(ioContext.getSystem().getLogger(), lOSS.str());
		return true;
	}

	// No stop criteria reached, continuing.
	Beagle_LogTraceM(ioContext.getSystem().getLogger(), "None of the CMA-ES termination criteria reached");
	return false;
	Beagle_StackTraceEndM();
}
