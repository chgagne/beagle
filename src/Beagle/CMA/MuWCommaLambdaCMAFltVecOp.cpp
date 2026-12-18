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
 *  \file   Beagle/CMA/MuWCommaLambdaCMAFltVecOp.cpp
 *  \brief  Source code of class CMA::MuWCommaLambdaCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"

#include <cfloat>
#include <float.h>
#include <cmath>
#include <algorithm>

using namespace Beagle;

namespace
{

/*!
 *  \brief Returns the float vector of an individual of a CMA-ES deme, after
 *    checking its shape.
 *  \param inIndividual Individual of the deme.
 *  \param inIndex Index of the individual in the deme, for the message.
 *  \param inN Dimension \e n (`fltvec.init.vectorsize`).
 *  \param inOpName Name of the operator, for the message.
 *  \return The individual's only genotype.
 *  \throw Beagle::RunTimeException If the individual does not hold exactly one
 *    Beagle::FltVec::FloatVector of \p inN values (since 4.0 in every build;
 *    the shape was a Debug assertion, and a Release build read out of bounds).
 */
FltVec::FloatVector::Handle checkedVector(Individual::Handle inIndividual,
                                          unsigned int       inIndex,
                                          unsigned int       inN,
                                          const std::string& inOpName)
{
	FltVec::FloatVector* lVector =
		(inIndividual->size() == 1) ? dynamic_cast<FltVec::FloatVector*>((*inIndividual)[0].getPointer()) : NULL;
	if((lVector == NULL) || (lVector->size() != inN)) {
		std::ostringstream lOSS;
		lOSS << "The " << uint2ordinal(inIndex + 1) << " individual of the deme processed by '" << inOpName;
		lOSS << "' must hold one float vector of " << inN << " values ('fltvec.init.vectorsize'), but it holds ";
		lOSS << inIndividual->size() << " genotype(s)";
		if(lVector != NULL) lOSS << ", a float vector of " << lVector->size() << " values";
		lOSS << "!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return lVector;
}

} // namespace


/*!
 *  \brief Constructs the CMA-ES replacement strategy.
 *  \param inLMRatioName Register key of the ratio \f$\lambda / \mu\f$, passed to
 *    Beagle::EC::MuCommaLambdaOp; the XML attribute `ratio_name` can change it.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
CMA::MuWCommaLambdaCMAFltVecOp::MuWCommaLambdaCMAFltVecOp(std::string inLMRatioName,
                                                          std::string inName) :
	MuCommaLambdaOp(inLMRatioName, inName)
{ }


/*!
 *  \brief Computes the mean of the parents and breeds the children from it (step 3 of the class description).
 *  \param ioDeme Deme of the parents; on return it holds the `ec.elite.keepsize`
 *    best parents followed by the \p inNbChildren children.
 *  \param ioContext Evolutionary context; the system's factory, randomizer,
 *    History component and logger are used.
 *  \param inNbChildren Number \f$\lambda\f$ of children to breed.
 *  \param inN Dimension \e n of the float vectors.
 *  \param ioCMAValues State of the deme; its `mXmean` is set to the mean.
 *  \param inSelectionWeights Recombination weights \f$w_i\f$ of the \f$\mu\f$
 *    parents, by rank.
 *  \throw Beagle::ValidationException If the ratio \f$\lambda / \mu\f$ is below
 *    1 or `ec.elite.keepsize` exceeds the deme size.
 *  \throw Beagle::RunTimeException If an individual used for the mean does not
 *    hold exactly one float vector of \p inN values (since 4.0 in every build).
 *
 *  Sorts the deme, best first, and builds the mean individual from the
 *  `Individual` and `Genotype` concepts: the deme's only individual if it holds
 *  one, otherwise \f$\sum_i w_i x_i\f$ over its \f$\mu\f$ best individuals.
 *  A deme of \e k individuals, \f$1 < k < \mu\f$ (for example the first deme
 *  made by another initializer), is weighted with the weights of \e k parents
 *  (since 4.0; the \f$\mu\f$ weights did not sum to 1 over it, and a deme larger
 *  than \f$\mu\f$ read past them). Keeps the elite (each kept individual
 *  gets a new history ID, traced as "elitism", when the system has a History
 *  component), then calls breed() on a breeder branch drawn from the roulette of
 *  breeding probabilities for each child, with a pool holding only the mean
 *  individual.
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
		FltVec::FloatVector::Handle lInd = checkedVector(ioDeme[0], 0, inN, getName());
		(*lMeanFloatVec) = *lInd;
	} else {
		// The mu best (all of them if the deme is smaller, for example when another
		// initializer made the first deme), with the weights of that many parents.
		const unsigned int lNbParents = minOf<unsigned int>(ioDeme.size(), inSelectionWeights.eigen().size());
		Vector             lOwnWeights;
		if(lNbParents != (unsigned int)inSelectionWeights.eigen().size()) generateSelectionWeights(lNbParents, lOwnWeights);
		const Eigen::VectorXd& lWeights =
			(lNbParents != (unsigned int)inSelectionWeights.eigen().size()) ? lOwnWeights.eigen() : inSelectionWeights.eigen();
		for(unsigned int i = 0; i < lNbParents; ++i) {
			FltVec::FloatVector::Handle lVecI = checkedVector(ioDeme[i], i, inN, getName());
			for(unsigned int j = 0; j < inN; ++j) (*lMeanFloatVec)[j] += (lWeights[i] * (*lVecI)[j]);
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
 *  \brief Computes the recombination weights and the variance effective selection mass.
 *  \param inPopSize Number \f$\mu\f$ of parents.
 *  \param outSelectionWeights Resized to \f$\mu\f$ and filled with the weights
 *    \f$w_i \propto \ln(\mu + 1) - \ln i\f$, normalized to sum 1, largest first.
 *  \return \f$\mu_{\mathrm{eff}} = (\sum_i w_i)^2 / \sum_i w_i^2\f$, between 1 and
 *    \f$\mu\f$; 1 when \f$\mu = 1\f$.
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
 *  \brief Returns the strategy state of the context's deme, reset if needed (step 1 of the class description).
 *  \param inIndex Index of the entry to create and reset; operate() passes the
 *    deme index, which is also the index looked up.
 *  \param inN Dimension \e n, the size given to a reset state.
 *  \param ioContext Evolutionary context; gives the deme index and the generation.
 *  \return Reference to the entry in the Beagle::CMA::CMAHolder component.
 *  \throw Beagle::RunTimeException If the system has no `CMAHolder` component,
 *    or if the component of that name is not a Beagle::CMA::CMAHolder.
 *
 *  At generation 0 or 1, or when the holder has no entry for the deme, the entry
 *  \p inIndex is reset with Beagle::CMA::CMAValues::initialize() and `cma.sigma`.
 */
CMA::CMAValues& CMA::MuWCommaLambdaCMAFltVecOp::getCMAValues(unsigned int inIndex,
                                                             unsigned int inN,
                                                             Context&     ioContext) const
{
	Beagle_StackTraceBeginM();
	// Get the appropriate CMA values from the CMA holder component.
	// getComponent() throws if the system has no component of that name.
	Component::Handle      lHolderComponent = ioContext.getSystem().getComponent("CMAHolder");
	CMA::CMAHolder::Handle lCMAHolder = dynamic_cast<CMA::CMAHolder*>(lHolderComponent.getPointer());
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
 *  \brief Registers `ec.elite.keepsize` (default 0), `cma.sigma`, the float
 *    bounds and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  First registers `ec.elite.keepsize` (UInt) with a default of 0, the pure
 *  comma selection of Hansen's CMA-ES, or takes the existing entry. Then calls
 *  Beagle::EC::MuCommaLambdaOp::registerParams() (breeder tree, ratio), which
 *  takes that entry instead of registering its own default of 1. Finally
 *  registers `cma.sigma` (Double, 0.5), `fltvec.float.maxvalue` (DoubleArray,
 *  DBL_MAX) and `fltvec.float.minvalue` (DoubleArray, -DBL_MAX), or takes the
 *  existing entries.
 *
 *  As for any shared key, the first operator to register `ec.elite.keepsize`
 *  sets its default (see the class description); a value read from a
 *  configuration file or the command line replaces the default in all cases.
 */
void CMA::MuWCommaLambdaCMAFltVecOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Elitism keep size",
			"UInt",
			"0",
			"Number of individuals keep as is with strong n-elitism. CMA-ES default: 0, "
			"a pure (mu_w,lambda) comma selection.");
		mElitismKeepSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.elite.keepsize", new UInt(0), lDescription));
	}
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
 *  \brief Runs one CMA-ES generation on a deme: breeding, selection of the \f$\mu\f$ best and update.
 *  \param ioDeme Deme processed; on return it holds the \f$\mu\f$ selected
 *    individuals, best first (or, when the children are not evaluated yet, the
 *    elite and the children).
 *  \param ioContext Evolutionary context.
 *  \throw Beagle::ValidationException If `ec.pop.size` or
 *    `fltvec.init.vectorsize` is not registered, if `ec.pop.size` has no value
 *    for the deme, or if the deme holds fewer than \f$\mu\f$ individuals
 *    before the selection (since 4.0 in every build; \f$\lambda = \mu\f$ is
 *    accepted, which a Debug assertion rejected before).
 *  \throw Beagle::RunTimeException If an individual of the deme does not hold
 *    exactly one float vector of `fltvec.init.vectorsize` values (see
 *    generateChildren() and updateValues()).
 *
 *  Follows the steps of the class description.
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

	Beagle_ValidateParameterM(ioContext.getDemeIndex() < lPopSize->size(), "ec.pop.size", "no size for the deme");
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
	Beagle_ValidateParameterM(ioDeme.size() >= lDemeSize,
	                          mLMRatioName,
	                          "the children and the elite are fewer than mu = ec.pop.size");
	std::sort(ioDeme.begin(), ioDeme.end(), IsMorePointerPredicate());
	ioDeme.resize(lDemeSize);

	// Update CMA-ES values.
	updateValues(ioDeme, ioContext, lN, lMuEff, lWeight, lValues);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Updates the evolution paths, the covariance matrix and the step size (step 5 of the class description).
 *  \param ioDeme The \f$\mu\f$ selected individuals, best first; not modified.
 *  \param ioContext Evolutionary context; gives the generation \e g and the logger.
 *  \param inN Dimension \e n.
 *  \param inMuEff Variance effective selection mass \f$\mu_{\mathrm{eff}}\f$.
 *  \param inSelectionWeights Recombination weights \f$w_i\f$, one per individual
 *    of \p ioDeme.
 *  \param ioCMAValues State of the deme: `mXmean` is the old mean \f$m\f$ and is
 *    left unchanged; \f$p_\sigma\f$, \f$p_c\f$, \f$\sigma\f$, \f$B\f$ and
 *    \f$D\f$ are updated.
 *  \throw Beagle::RunTimeException If an individual of \p ioDeme does not hold
 *    exactly one float vector of \p inN values (since 4.0 in every build).
 *
 *  Computes the equations of the class description, following Hansen's
 *  `cmaes.m` and his tutorial "The CMA Evolution Strategy: A Tutorial" (October
 *  15, 2004). If the eigendecomposition of the new \f$C\f$ fails, \f$B\f$ and
 *  \f$D\f$ keep their values and a warning is logged at the basic level; the
 *  paths and \f$\sigma\f$ are updated anyway.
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
		FltVec::FloatVector::Handle lVecI = checkedVector(ioDeme[i], i, inN, getName());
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
