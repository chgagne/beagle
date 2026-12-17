/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/GA/src/MuWCommaLambdaCMAFltVecOp.cpp
 *  \brief  Source code of class MuWCommaLambdaCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"

#include <cfloat>
#include <float.h>
#include <cmath>
#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Build CMA-ES (Mu_W,Lambda) replacement strategy operator.
 *  \param inLMRatioName Lamda over Mu parameter name used in the register.
 *  \param inName Name of the CMA-ES (Mu_W,Lambda) operator.
 */
CMA::MuWCommaLambdaCMAFltVecOp::MuWCommaLambdaCMAFltVecOp(std::string inLMRatioName,
                                                          std::string inName) :
	MuCommaLambdaOp(inLMRatioName, inName)
{ }


/*!
 *  \brief Generate children from the breeder tree.
 *  \param ioDeme Deme to generate children from.
 *  \param ioContext Evolutionary context.
 *  \param lNbChildren Number of children to generate.
 *  \param inN Dimensionality of the problem.
 *  \param ioCMAValues CMA values to use to generate new individual.
 *  \param inSelectionWeights Selection weights used to generate children.
 */
void CMA::MuWCommaLambdaCMAFltVecOp::generateChildren(Deme&         ioDeme,
                                                      Context&      ioContext,
                                                      unsigned int  inNbChildren,
                                                      unsigned int  inN,
                                                      CMAValues&    ioCMAValues,
                                                      const Vector& inSelectionWeights) const
{
	Beagle_StackTraceBeginM();
	// Check parameters and log some information
	Beagle_NonNullPointerAssertM(mElitismKeepSize);
	Beagle_ValidateParameterM(mLMRatio->getWrappedValue() >= 1.0,
	                          mLMRatioName,
	                          "The LM ratio must be higher or equal to 1.0.");
	Beagle_ValidateParameterM(mElitismKeepSize->getWrappedValue() <= ioDeme.size(),
	                          "ec.elite.keepsize",
	                          "The elistism keepsize must be less than the deme size!");

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Using CMA-ES (mu_w,lambda) replacement strategy to process the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_LogTraceM(ioContext.getSystem().getLogger(), (*this));
	const Factory& lFactory = ioContext.getSystem().getFactory();

	// Create weighted mean individual.
	std::sort(ioDeme.begin(), ioDeme.end(), IsMorePointerPredicate());

	Individual::Alloc::Handle lIndividualAlloc =
		castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
	Individual::Handle      lMeanInd = castHandleT<Individual>(lIndividualAlloc->allocate());
	Genotype::Alloc::Handle lGenotypeAlloc =
		castHandleT<Genotype::Alloc>(lFactory.getConceptAllocator("Genotype"));
	FltVec::FloatVector::Handle lMeanFloatVec =
		castHandleT<FltVec::FloatVector>(lGenotypeAlloc->allocate());
	lMeanFloatVec->resize(inN);
	lMeanInd->push_back(lMeanFloatVec);

	for(unsigned int i = 0; i < inN; ++i) (*lMeanFloatVec)[i] = 0.0;
	if(ioDeme.size() == 1) {
		Beagle_AssertM(ioDeme[0]->size() == 1);
		FltVec::FloatVector::Handle lInd = castHandleT<FltVec::FloatVector>((*ioDeme[0])[0]);
		(*lMeanFloatVec) = *lInd;
	} else {
		for(unsigned int i = 0; i < ioDeme.size(); ++i) {
			Beagle_AssertM(ioDeme[i]->size() == 1);
			FltVec::FloatVector::Handle lVecI = castHandleT<FltVec::FloatVector>((*ioDeme[i])[0]);
			Beagle_AssertM(lVecI->size() == inN);
			for(unsigned int j = 0; j < inN; ++j) (*lMeanFloatVec)[j] += (inSelectionWeights.eigen()[i] * (*lVecI)[j]);
		}
	}
	ioCMAValues.mXmean.eigen().resize(inN);
	for(unsigned int i = 0; i < inN; ++i) ioCMAValues.mXmean.eigen()[i] = (*lMeanFloatVec)[i];

	// Generate lambda children with breeder tree, first build breeder roulette
	RouletteT<unsigned int> lRoulette;
	buildRoulette(lRoulette, ioContext);

	// Keep best individuals if elitism is used
	const unsigned int lElitismKS = mElitismKeepSize->getWrappedValue();
	if(lElitismKS > 0) {
		Individual::Bag lBestInd;
		History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
		std::make_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
		for(unsigned int i = 0; i < lElitismKS; ++i) {
			if(lHistory != NULL) {
				HistoryID::Handle      lHID = castHandleT<HistoryID>(ioDeme[0]->getMember("HistoryID"));
				std::vector<HistoryID> lParent;
				if(lHID != NULL) lParent.push_back(*lHID);
				lHistory->allocateNewID(*ioDeme[0]);
				lHistory->trace(ioContext, lParent, ioDeme[0], getName(), "elitism");
			}
			lBestInd.push_back(ioDeme[0]);
			std::pop_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
			ioDeme.pop_back();
		}
		ioDeme.clear();
		ioDeme.insert(ioDeme.end(), lBestInd.begin(), lBestInd.end());
	} else
		ioDeme.clear();

	// Generate the children
	Individual::Bag lBagWithMeanInd;
	lBagWithMeanInd.push_back(lMeanInd);
	for(unsigned int i = 0; i < inNbChildren; ++i) {
		unsigned int        lIndexBreeder = lRoulette.select(ioContext.getSystem().getRandomizer());
		BreederNode::Handle lSelectedBreeder = getRootNode();
		for(unsigned int j = 0; j < lIndexBreeder; ++j)
			lSelectedBreeder = lSelectedBreeder->getNextSibling();
		Beagle_NonNullPointerAssertM(lSelectedBreeder);
		Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
		Individual::Handle lBredIndiv =
			lSelectedBreeder->getBreederOp()->breed(lBagWithMeanInd,
			                                        lSelectedBreeder->getFirstChild(),
			                                        ioContext);
		Beagle_NonNullPointerAssertM(lBredIndiv);
		ioDeme.push_back(lBredIndiv);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Generate selection weights for creating weighted mean individual.
 *  \param inPopSize Population size.
 *  \param outSelectionWeight Generated selection weights.
 *  \return Effective mu value.
 */
double CMA::MuWCommaLambdaCMAFltVecOp::generateSelectionWeights(unsigned int inPopSize,
                                                                Vector&      outSelectionWeights) const
{
	Beagle_StackTraceBeginM();
	Eigen::VectorXd& lWeights = outSelectionWeights.eigen();
	lWeights.resize(inPopSize);
	double lSumWeight = 0.0;
	double lSumSquareWeight = 0.0;
	for(unsigned int i = 0; i < inPopSize; ++i) {
		lWeights[i] = std::log(double(inPopSize + 1));
		lWeights[i] -= std::log(double(i + 1));
		lSumWeight += lWeights[i];
		lSumSquareWeight += (lWeights[i] * lWeights[i]);
	}
	for(unsigned int i = 0; i < inPopSize; ++i) lWeights[i] /= lSumWeight;
	return ((lSumWeight * lSumWeight) / lSumSquareWeight);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Get CMA values at the given index.
 *  \param inIndex Index of the CMA values to initialize.
 *  \param inN Dimensionality of the problem to solve.
 *  \param ioContext Reference to the evolutionary context.
 *  \throw Beagle::ValidationException If a parameter is invalid.
 */
CMA::CMAValues& CMA::MuWCommaLambdaCMAFltVecOp::getCMAValues(unsigned int inIndex,
                                                             unsigned int inN,
                                                             Context&     ioContext) const
{
	Beagle_StackTraceBeginM();
	// Get the appropriate CMA values from the CMA holder component.
	Component::Handle lHolderComponent = ioContext.getSystem().getComponent("CMAHolder");
	if(lHolderComponent == NULL)
		throw Beagle_RunTimeExceptionM("No CMA holder component found in the system!");
	CMA::CMAHolder::Handle lCMAHolder = castHandleT<CMA::CMAHolder>(lHolderComponent);
	if(lCMAHolder == NULL)
		throw Beagle_RunTimeExceptionM("Component named 'CMAHolder' found is not of the good type!");
	CMA::CMAHolder::iterator lIterVal = lCMAHolder->find(ioContext.getDemeIndex());
	if((ioContext.getGeneration() <= 1) || (lIterVal == lCMAHolder->end())) {
		CMA::CMAValues& lValues = (*lCMAHolder)[inIndex];
		lValues.initialize(inN, mSigma->getWrappedValue());
		return lValues;
	}
	return lIterVal->second;
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Register the parameters of the operator.
 *  \param ioSystem Reference to the evolutionary system.
 */
void CMA::MuWCommaLambdaCMAFltVecOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MuCommaLambdaOp::registerParams(ioSystem);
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
 *  \brief Apply the CMA-ES (Mu_W+Lambda) replacement strategy operation on a deme.
 *  \param ioDeme Reference to the deme on which the operation takes place.
 *  \param ioContext Evolutionary context of the operation.
 *  \throw Beagle::ValidationException If a parameter is missing or have a bad value.
 *  \throw Beagle::AssertException If an invalid condition appears.
 */
void CMA::MuWCommaLambdaCMAFltVecOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// Get real popsize and size of float vectors from register.
	UIntArray::Handle lPopSize;
	if(ioContext.getSystem().getRegister().isRegistered("ec.pop.size")) {
		lPopSize = castHandleT<UIntArray>(ioContext.getSystem().getRegister()["ec.pop.size"]);
	} else {
		std::ostringstream lOSS;
		lOSS << "Population size parameter 'ec.pop.size' is not found in register!";
		throw ValidationException(lOSS.str());
	}

	const unsigned int lDemeSize = (*lPopSize)[ioContext.getDemeIndex()];
	UInt::Handle       lFloatVectorSize;
	if(ioContext.getSystem().getRegister().isRegistered("fltvec.init.vectorsize")) {
		lFloatVectorSize = castHandleT<UInt>(ioContext.getSystem().getRegister()["fltvec.init.vectorsize"]);
	} else {
		std::ostringstream lOSS;
		lOSS << "GA::MuWCommaLambdaCMAFltVecOp must be used in fixed-lenght float vector ";
		lOSS << "individuals. Parameter 'fltvec.init.vectorsize' is not in register, ";
		lOSS << "while it is needed to set initial size of the different CMA-ES matrices ";
		lOSS << "and vectors.";
		throw ValidationException(lOSS.str());
	}
	const unsigned int lN = lFloatVectorSize->getWrappedValue();

	// Get the appropriate CMA values from the CMA holder component.
	CMA::CMAValues& lValues = getCMAValues(ioContext.getDemeIndex(), lN, ioContext);

	// Compute weights and effective mu. Both are for the lDemeSize parents that the
	// update uses, even when the deme holds a single individual before breeding
	// (the default initialization); with lDemeSize = 1, mu_eff is 1.
	Vector lWeight;
	double lMuEff = 0.0;
	lMuEff = generateSelectionWeights(lDemeSize, lWeight);

	// If the replacement strategy possess a breeder tree
	if(getRootNode() != NULL) {
		// Generate new children.
		const unsigned int lLambda =
			(unsigned int)std::ceil(mLMRatio->getWrappedValue() * double(lDemeSize));
		generateChildren(ioDeme, ioContext, lLambda, lN, lValues, lWeight);

		// Check if all individuals have known fitness.
		for(unsigned int i = 0; i < ioDeme.size(); ++i) {
			// If there is one invalid fitness, we should exit.
			// Evaluation will be taken elsewhere (we hope), and actual operator will be recalled.
			if((ioDeme[i]->getFitness() == NULL) || (ioDeme[i]->getFitness()->isValid() == false)) return;
		}
	}

	// Keep mu best children
	Beagle_AssertM(ioDeme.size() > lDemeSize);
	std::sort(ioDeme.begin(), ioDeme.end(), IsMorePointerPredicate());
	ioDeme.resize(lDemeSize);

	// Update CMA-ES values.
	updateValues(ioDeme, ioContext, lN, lMuEff, lWeight, lValues);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Update covariance matrix, cumulation path and other CMA values.
 *  \param ioDeme Deme to use to update CMA values.
 *  \param ioContext Evolutionary context.
 *  \param inN Dimensionality of the problem.
 *  \param inMuEff Effective mu.
 *  \param inSelectionWeights Selection weights.
 *  \param ioCMAValues Reference to CMA values.
 *
 *  This routine is mostly inspired from matlab routine cmaes.m and the document
 *  "The CMA Evolution Strategy: A Tutorial" (October 15, 2004), both
 *  from Nikolaus Hansen.
 *  See http://www.bionik.tu-berlin.de/user/niko/cmaes_inmatlab.html
 */
void CMA::MuWCommaLambdaCMAFltVecOp::updateValues(Deme&           ioDeme,
                                                  Context&        ioContext,
                                                  unsigned int    inN,
                                                  double          inMuEff,
                                                  const Vector&   inSelectionWeights,
                                                  CMA::CMAValues& ioCMAValues) const
{
	Beagle_StackTraceBeginM();

	// Log messages
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Updating covariance matrix, sigma, and cumulation paths of CMA-ES.");

	// Compute some constants
	const double lCC = 4.0 / (double(inN) + 4.0);
	const double lCS = (inMuEff + 2.0) / (double(inN) + inMuEff + 3.0);
	const double lMuCov = inMuEff;
	double       lCCov = ((2.0 * inMuEff) - 1.0) / (((double(inN) + 2.0) * (double(inN) + 2.0)) + inMuEff);
	lCCov = ((1.0 / lMuCov) * (2.0 / ((double(inN) + 1.414) * (double(inN) + 1.414)))) +
		((1.0 - (1.0 / lMuCov)) * minOf(1.0, lCCov));
	double lDamps = std::sqrt((inMuEff - 1.0) / (double(inN) + 1.0)) - 1.0;
	lDamps = 1.0 + (2.0 * maxOf(0.0, lDamps)) + lCS;
	const double lChiN = std::sqrt(double(inN)) *
		(1.0 - (0.25 / double(inN)) + (1.0 / (21.0 * double(inN) * double(inN))));

	const Eigen::VectorXd& lW = inSelectionWeights.eigen();
	const Eigen::VectorXd& lXmean = ioCMAValues.mXmean.eigen();
	const Eigen::MatrixXd& lB = ioCMAValues.mB.eigen();
	const Eigen::VectorXd& lD = ioCMAValues.mD.eigen();
	Eigen::VectorXd&       lPC = ioCMAValues.mPC.eigen();
	Eigen::VectorXd&       lPS = ioCMAValues.mPS.eigen();

	// Compute new xmean
	Eigen::VectorXd lXmean_new = Eigen::VectorXd::Zero(inN);
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {
		FltVec::FloatVector::Handle lVecI = castHandleT<FltVec::FloatVector>((*ioDeme[i])[0]);
		for(unsigned int j = 0; j < inN; ++j) lXmean_new[j] += (lW[i] * (*lVecI)[j]);
	}

	// Compute zmean = D^-1 B^T (xmean_new - xmean) / sigma
	const double    lSigma = ioCMAValues.mSigma.getWrappedValue();
	Eigen::VectorXd lZmean = (lXmean_new - lXmean) / lSigma;
	lZmean = (lB.transpose() * lZmean).eval();
	lZmean.array() /= lD.array();

	// Update cumulation paths
	const Eigen::MatrixXd lBD = lB * lD.asDiagonal();
	Eigen::VectorXd       lBZm = lB * lZmean;
	lBZm *= std::sqrt(lCS * (2.0 - lCS) * inMuEff);
	lPS *= (1.0 - lCS);
	lPS += lBZm;

	const double lPSnorm = lPS.norm();
	const double lHLeft =
		lPSnorm / std::sqrt(1.0 - std::pow(1.0 - lCS, 2.0 * double(ioContext.getGeneration())));
	const double lHRight = (1.5 + (1.0 / (double(inN) - 0.5))) * lChiN;
	const bool   lHSig = (lHLeft < lHRight);

	lPC *= (1.0 - lCC);
	if(lHSig) {
		lPC += (lXmean_new - lXmean) * (std::sqrt(lCC * (2.0 - lCC) * inMuEff) / lSigma);
	} else {
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			"CMA-ES p_c cumulation path update stalled");
	}

	// Adapt covariance matrix C
	Eigen::MatrixXd lC = lBD * lBD.transpose();

	double lAttnC = (1.0 - lCCov);    // Attenuation factor
	if(lHSig == false) lAttnC += (lCCov * lCC * (2.0 - lCC) / lMuCov);

	// Rank one update
	const Eigen::MatrixXd lR1Upd = (lPC * lPC.transpose()) * (lCCov / lMuCov);

	Eigen::MatrixXd lRMuUpd = Eigen::MatrixXd::Zero(inN, inN);    // Rank Mu update
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {
		FltVec::FloatVector::Handle lVecI = castHandleT<FltVec::FloatVector>((*ioDeme[i])[0]);
		Eigen::VectorXd             lX_I(lVecI->size());
		for(unsigned int j = 0; j < lVecI->size(); ++j) lX_I[j] = (*lVecI)[j];
		lX_I -= lXmean;
		lRMuUpd += (lX_I * (lX_I.transpose() * lW[i]));
	}
	lRMuUpd *= (lCCov * (1.0 - (1.0 / lMuCov)) / (lSigma * lSigma));

	lC *= lAttnC;                   // Attenuate old matrix
	lC += lR1Upd;                   // Add rank one update
	lC += lRMuUpd;                  // Add rank mu update

	// Adapt step size sigma
	ioCMAValues.mSigma.getWrappedValue() *= std::exp((lCS / lDamps) * ((lPSnorm / lChiN) - 1.0));

	// Update B and D from C
	for(unsigned int i = 1; i < inN; ++i) {
		for(unsigned int j = 0; j < i; ++j) lC(i, j) = lC(j, i);  // Enforce symetry
	}
	// Principal component analysis, largest eigenvalue first (see CMAValues::decompose).
	// If the decomposition fails (a covariance matrix with NaN or infinite values),
	// B and D keep their previous values.
	if(ioCMAValues.decompose(lC) == false) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			"WARNING: the eigen decomposition of the CMA-ES covariance matrix failed; B and D are not updated");
	}

	// Log updated parameters.
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("CMA-ES updated B matrix (principal components): ") + ioCMAValues.mB.serialize());
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("CMA-ES updated D vector (standard deviations): ") + ioCMAValues.mD.serialize());
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("CMA-ES updated sigma: ") + ioCMAValues.mSigma.serialize());
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("CMA-ES updated p_c vector (covariance cumulation path): ") + ioCMAValues.mPC.serialize());
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("CMA-ES updated p_s vector (sigma cumulation path): ") + ioCMAValues.mPS.serialize());
	Beagle_StackTraceEndM();
}
