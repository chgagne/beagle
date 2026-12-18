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
 *  \file   Beagle/EMO/NSGA2Op.cpp
 *  \brief  Source code of class NSGA2Op.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EMO.hpp"

#include <cfloat>
#include <float.h>     // To get FLT_MAX on Borland C++ Builder
#include <algorithm>

using namespace Beagle;


namespace Beagle
{
namespace EMO
{

//! Index of an individual in the front and its fitness; used by NSGA2Op::evalCrowdingDistance().
typedef std::pair<unsigned int, Fitness::Handle> CrowdingPair;

/*!
 *  \brief Orders CrowdingPair values by increasing value of one objective.
 *
 *  Internal to NSGA2Op::evalCrowdingDistance(), which sorts the front by each
 *  objective in turn.
 */
class IsLessCrowdingPairPredicate
{
public:
	/*!
	 *  \brief Constructs a predicate on one objective.
	 *  \param inSortingObj Index of the objective compared, from 0.
	 */
	IsLessCrowdingPairPredicate(unsigned int inSortingObj = 0) :
		mSortingObj(inSortingObj)
	{ }
	//! Destructor.
	~IsLessCrowdingPairPredicate()
	{ }
	/*!
	 *  \brief Compares two pairs on the objective of the predicate.
	 *  \param inLeftPair Left pair.
	 *  \param inRightPair Right pair.
	 *  \return True if the objective value of \p inLeftPair is strictly less than
	 *    that of \p inRightPair.
	 */
	inline bool operator()(const CrowdingPair& inLeftPair, const CrowdingPair& inRightPair) const
	{
		Beagle_StackTraceBeginM();
		return inLeftPair.second->getObjective(mSortingObj) <
			inRightPair.second->getObjective(mSortingObj);
		Beagle_StackTraceEndM();
	}
private:
	unsigned int mSortingObj;  //!< Index of the objective compared.
};

}
}


/*!
 *  \brief Constructs an NSGA-II replacement strategy.
 *  \param inLMRatioName Register key of the ratio of offspring to parents; the
 *    XML attribute `ratio_name` can change it.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
EMO::NSGA2Op::NSGA2Op(std::string inLMRatioName, std::string inName) :
	ReplacementStrategyOp(inName),
	mLMRatioName(inLMRatioName)
{ }


/*!
 *  \brief Breeds offspring and replaces the deme by the best of parents and
 *    offspring.
 *  \param ioDeme Deme to process; it keeps its size.
 *  \param ioContext Evolutionary context; its randomizer chooses the breeder
 *    branches.
 *  \throw Beagle::RunTimeException If the deme is empty.
 *
 *  Steps 1 to 5 of the algorithm in the class description: breeds
 *  \f$\lceil r \mu \rceil\f$ offspring from the deme with the breeder tree, sorts
 *  parents and offspring with sortFastND() until \f$\mu\f$ are ranked, copies the
 *  complete fronts, and completes the deme from the last front by decreasing
 *  crowding distance (evalCrowdingDistance()).
 */
void EMO::NSGA2Op::applyAsReplacementStrategy(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Processing using NSGA2 replacement strategy the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_LogTraceM(ioContext.getSystem().getLogger(), (*this));

	if(ioDeme.empty()) {
		throw Beagle_RunTimeExceptionM(std::string("NSGA2 replacement strategy '") + getName() +
		                               "' cannot be applied to the " + uint2ordinal(ioContext.getDemeIndex() + 1) +
		                               " deme, which is empty!");
	}

	// Generate a new generation of individuals, merged with the actual one.
	const unsigned int lLambda =
		(unsigned int)std::ceil(mLMRatio->getWrappedValue() * float(ioDeme.size()));
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Generating " << lLambda << " offsprings using breeder tree");
	RouletteT<unsigned int> lRoulette;
	buildRoulette(lRoulette, ioContext);
	Individual::Bag lOffsprings(ioDeme);
	for(unsigned int i = 0; i < lLambda; ++i) {
		unsigned int        lIndexBreeder = lRoulette.select(ioContext.getSystem().getRandomizer());
		BreederNode::Handle lSelectedBreeder = getRootNode();
		for(unsigned int j = 0; j < lIndexBreeder; ++j)
			lSelectedBreeder = lSelectedBreeder->getNextSibling();
		Beagle_NonNullPointerAssertM(lSelectedBreeder);
		Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
		Individual::Handle lBredIndiv =
			lSelectedBreeder->getBreederOp()->breed(ioDeme, lSelectedBreeder->getFirstChild(), ioContext);
		Beagle_NonNullPointerAssertM(lBredIndiv);
		lOffsprings.push_back(lBredIndiv);
	}

	// Fast non-dominated sorting, followed by insertion of the first Pareto fronts.
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Applying fast non-dominated sorting on the union of parents and offsprings individual");
	NSGA2Op::Fronts lParetoFronts;
	sortFastND(lParetoFronts, ioDeme.size(), lOffsprings, ioContext);
	unsigned int lIndexDeme = 0;
	for(unsigned int j = 0; j < (lParetoFronts.size() - 1); ++j) {
		for(unsigned int k = 0; k < lParetoFronts[j].size(); ++k) {
			ioDeme[lIndexDeme++] = lOffsprings[lParetoFronts[j][k]];
		}
	}

	// Insertion of the last Pareto front, using crowding distance
	Individual::Bag lLastFrontIndiv;
	for(unsigned int l = 0; l < lParetoFronts.back().size(); ++l) {
		lLastFrontIndiv.push_back(lOffsprings[lParetoFronts.back()[l]]);
	}
	NSGA2Op::Distances lDistances;
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Computing crowding distance on the " << uint2ordinal(lParetoFronts.size()) << " Pareto front, which is made of " << lParetoFronts.back().size() << " individuals");
	evalCrowdingDistance(lDistances, lLastFrontIndiv);
	for(unsigned int m = 0; lIndexDeme < ioDeme.size(); ++m) {
		ioDeme[lIndexDeme++] = lLastFrontIndiv[lDistances[m].second];
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Cuts the deme down to its `ec.pop.size` entry by non-dominated sorting
 *    and crowding distance.
 *  \param ioDeme Deme to process; it is resized to its entry of `ec.pop.size`.
 *  \param ioContext Evolutionary context; gives the deme index.
 *  \throw Beagle::RunTimeException If `ec.pop.size` has no entry for the deme,
 *    or if the entry is 0 or larger than the deme.
 *
 *  The deme is typically enlarged by a Beagle::EC::OversizeOp earlier in the
 *  main loop. Steps 3 to 5 of the algorithm in the class description, with
 *  \f$\mu\f$ the entry of `ec.pop.size`.
 */
void EMO::NSGA2Op::applyAsStandardOperator(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	// Fast non-dominated sorting, followed by insertion of the first Pareto fronts.
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Applying fast non-dominated sorting on the whole population");
	NSGA2Op::Fronts lParetoFronts;
	if(ioContext.getDemeIndex() >= mPopSize->size()) {
		std::ostringstream lOSS;
		lOSS << "NSGA2 operator '" << getName() << "' used as a standard operator found no 'ec.pop.size' entry ";
		lOSS << "for the " << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme ('ec.pop.size' has ";
		lOSS << mPopSize->size() << " entries)!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	const unsigned int lDesiredPopSize = (*mPopSize)[ioContext.getDemeIndex()];
	if((lDesiredPopSize == 0) || (ioDeme.size() < lDesiredPopSize)) {
		std::ostringstream lOSS;
		lOSS << "NSGA2 operator '" << getName() << "' used as a standard operator keeps the ";
		lOSS << "number of individuals given by 'ec.pop.size' (" << lDesiredPopSize << ") for the ";
		lOSS << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme, which must be greater than 0 ";
		lOSS << "and at most the size of the deme (" << ioDeme.size() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	Individual::Bag lSortedPop(ioDeme);
	sortFastND(lParetoFronts, lDesiredPopSize, lSortedPop, ioContext);
	unsigned int lIndexDeme = 0;
	for(unsigned int j = 0; j < (lParetoFronts.size() - 1); ++j) {
		for(unsigned int k = 0; k < lParetoFronts[j].size(); ++k) {
			ioDeme[lIndexDeme++] = lSortedPop[lParetoFronts[j][k]];
		}
	}

	// Insertion of the last Pareto front, using crowding distance
	Individual::Bag lLastFrontIndiv;
	for(unsigned int l = 0; l < lParetoFronts.back().size(); ++l) {
		lLastFrontIndiv.push_back(lSortedPop[lParetoFronts.back()[l]]);
	}
	NSGA2Op::Distances lDistances;
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		"Computing crowding distance on the " << uint2ordinal(lParetoFronts.size()) << " Pareto front, which is made of " << lParetoFronts.back().size() << " individuals");
	evalCrowdingDistance(lDistances, lLastFrontIndiv);
	for(unsigned int m = 0; lIndexDeme < lDesiredPopSize; ++m) {
		ioDeme[lIndexDeme++] = lLastFrontIndiv[lDistances[m].second];
	}
	ioDeme.resize(lDesiredPopSize);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Computes the crowding distance of each individual of a front and
 *    sorts them by decreasing distance.
 *  \param outDistances Cleared, then filled with one pair (distance, index in
 *    \p inIndividualPool) per individual, by decreasing distance; equal
 *    distances by decreasing index. Infinite distances are `DBL_MAX`.
 *  \param inIndividualPool Individuals of the front; their fitnesses must be
 *    valid and have the same number of objectives.
 *
 *  Each objective's contribution is divided by its range on the front, as
 *  described in the class description. With one or two individuals, all
 *  distances are infinite; an empty pool gives an empty result. The number of
 *  objectives is read from the last individual's fitness.
 */
void EMO::NSGA2Op::evalCrowdingDistance(NSGA2Op::Distances&    outDistances,
                                        const Individual::Bag& inIndividualPool) const
{
	Beagle_StackTraceBeginM();
	outDistances.clear();
	if(inIndividualPool.size() == 0) return;
	outDistances.resize(inIndividualPool.size());
	std::vector<CrowdingPair> lCrowdingSet(inIndividualPool.size());
	for(unsigned int i = 0; i < inIndividualPool.size(); ++i) {
		outDistances[i].first = 0.;
		outDistances[i].second = i;
		lCrowdingSet[i].first = i;
		lCrowdingSet[i].second = inIndividualPool[i]->getFitness();
	}
	const unsigned int lNumberObjectives = lCrowdingSet.back().second->getNumberOfObjectives();
	for(unsigned int j = 0; j < lNumberObjectives; ++j) {
		std::sort(lCrowdingSet.begin(), lCrowdingSet.end(), IsLessCrowdingPairPredicate(j));
		outDistances[lCrowdingSet.front().first].first = DBL_MAX;
		outDistances[lCrowdingSet.back().first].first = DBL_MAX;
		// Each objective's contribution is divided by its range on the front (Deb et
		// al. 2002); an objective with a zero range contributes nothing.
		const double lRange = lCrowdingSet.back().second->getObjective(j) -
			lCrowdingSet.front().second->getObjective(j);
		if(lRange <= 0.0) continue;
		for(unsigned int k = 1; k < (lCrowdingSet.size() - 1); ++k) {
			if(outDistances[lCrowdingSet[k].first].first < DBL_MAX) {
				const double lObjDiff = lCrowdingSet[k + 1].second->getObjective(j) -
					lCrowdingSet[k - 1].second->getObjective(j);
				outDistances[lCrowdingSet[k].first].first += (lObjDiff / lRange);
			}
		}
	}
	std::sort(outDistances.begin(), outDistances.end(),
	          std::greater<std::pair<double, unsigned int>>());
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Registers the ratio and the deme sizes, and the parameters of the
 *    breeder tree.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::ReplacementStrategyOp::registerParams() (the breeder tree), then
 *  registers `ec.pop.size` (UIntArray, default 100) and the ratio under
 *  mLMRatioName (Float, default 1.0), or takes the existing entries (an entry
 *  registered first by Beagle::EC::MuCommaLambdaOp or Beagle::EC::MuPlusLambdaOp
 *  keeps their default of 7.0).
 */
void EMO::NSGA2Op::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	ReplacementStrategyOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Number of demes and size of each deme of the population. ";
		lOSS << "The format of an UIntArray is S1,S2,...,Sn, where Si is the ith value. ";
		lOSS << "The size of the UIntArray is the number of demes present in the ";
		lOSS << "vivarium, while each value of the vector is the size of the corresponding ";
		lOSS << "deme.";
		Register::Description lDescription(
			"Vivarium and demes sizes",
			"UIntArray",
			"100",
			lOSS.str());
		mPopSize = castHandleT<UIntArray>(
			ioSystem.getRegister().insertEntry("ec.pop.size", new UIntArray(1, 100), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "(Lambda / Mu) ratio, which mean how much bigger is the child population from ";
		lOSS << "the parent population during a (Mu+Lambda), (Mu,Lambda) or NSGA2 ";
		lOSS << "replacement process.";
		Register::Description lDescription(
			"(Lambda / Mu) ratio",
			"Float",
			"1.0",
			lOSS.str());
		mLMRatio = castHandleT<Float>(
			ioSystem.getRegister().insertEntry(mLMRatioName, new Float(1.0f), lDescription));
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Applies NSGA-II replacement to a deme.
 *  \param ioDeme Deme to process.
 *  \param ioContext Evolutionary context.
 *
 *  Calls applyAsReplacementStrategy() if the operator has a breeder tree,
 *  applyAsStandardOperator() otherwise.
 */
void EMO::NSGA2Op::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(getRootNode() == NULL)
		applyAsStandardOperator(ioDeme, ioContext);
	else
		applyAsReplacementStrategy(ioDeme, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the breeder tree and warns about a hall-of-fame.
 *  \param ioSystem Evolutionary system.
 *
 *  Calls Beagle::ReplacementStrategyOp::init(), then, unless the `HallOfFame`
 *  concept of the factory is a Beagle::EMO::ParetoFrontHOF (the EMO package's
 *  default, which holds the Pareto front), logs a warning (at the info level)
 *  for each of `ec.hof.vivasize` and `ec.hof.demesize` that is registered and
 *  greater than 0.
 */
void EMO::NSGA2Op::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	ReplacementStrategyOp::init(ioSystem);

	// A Pareto-front hall-of-fame is meaningful in a multiobjective EA.
	Allocator::Handle lHOFAlloc = ioSystem.getFactory().getConceptAllocator("HallOfFame");
	if(lHOFAlloc != NULL) {
		Object::Handle lHOF = lHOFAlloc->allocate();
		if(dynamic_cast<ParetoFrontHOF*>(lHOF.getPointer()) != NULL) return;
	}

	if(ioSystem.getRegister().isRegistered("ec.hof.vivasize")) {
		UInt::Handle lVivaHOFSize =
			castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.hof.vivasize"));
		if(lVivaHOFSize->getWrappedValue() > 0) {
			Beagle_LogInfoM(
				ioSystem.getLogger(),
				"WARNING: the vivarium hall-of-fame size (parameter 'ec.hof.vivasize') " << "is non-zero; the hall-of-fame is not meaningful in a multiobjective " << "EA context");
		}
	}
	if(ioSystem.getRegister().isRegistered("ec.hof.demesize")) {
		UInt::Handle lVivaHOFSize =
			castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.hof.demesize"));
		if(lVivaHOFSize->getWrappedValue() > 0) {
			Beagle_LogInfoM(
				ioSystem.getLogger(),
				"WARNING: the demes hall-of-fame size (parameter 'ec.hof.demesize') " << "is non-zero; the hall-of-fame is not meaningful in a multiobjective " << "EA context");
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator and its breeder tree from an XML element.
 *  \param inIter Element named after the operator.
 *  \param ioSystem Evolutionary system; its factory allocates the breeder
 *    operators.
 *  \throw Beagle::IOException If the element is not named after the operator, or
 *    if a child is not a known breeder operator.
 *
 *  A non-empty `ratio_name` attribute replaces the register key of the ratio;
 *  the children, if any, become the branches of the breeder tree
 *  (Beagle::ReplacementStrategyOp::readWithSystem()). Without children the
 *  operator has no breeder tree and works as a standard operator.
 */
void EMO::NSGA2Op::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lLMRatioReadName = inIter->getAttribute("ratio_name");
	if(lLMRatioReadName.empty() == false) mLMRatioName = lLMRatioReadName;

	ReplacementStrategyOp::readWithSystem(inIter, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sorts a pool of individuals into Pareto fronts, until enough are ranked.
 *  \param outParetoFronts Cleared, then filled with the fronts, from the first;
 *    each front holds indices in \p inIndividualPool.
 *  \param inSortStop The sort stops once the fronts hold at least this many
 *    individuals (or the whole pool); 0 gives no front at all.
 *  \param inIndividualPool Individuals to sort; their fitnesses must implement
 *    Beagle::Fitness::isDominated().
 *  \param ioContext Evolutionary context; its logger receives the size of each
 *    front.
 *
 *  Fast non-dominated sorting of Deb et al. (2002), as described in the class
 *  description. The last front returned is the one that reaches
 *  \p inSortStop; it can hold more individuals than are needed.
 */
void EMO::NSGA2Op::sortFastND(NSGA2Op::Fronts&          outParetoFronts,
                              unsigned int              inSortStop,
                              const Individual::Bag&    inIndividualPool,
                              [[maybe_unused]] Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	outParetoFronts.clear();
	if(inSortStop == 0) return;
	outParetoFronts.resize(1);
	unsigned int lParetoSorted = 0;
	// N: Number of dominating individuals
	std::vector<unsigned int> lN(inIndividualPool.size(), 0);
	// S: Set of dominated individuals
	Fronts lS(inIndividualPool.size());

	// First pass to get first Pareto front and domination sets
	for(unsigned int i = 0; i < inIndividualPool.size(); ++i) {
		Fitness::Handle lFitI = inIndividualPool[i]->getFitness();
		for(unsigned int j = (i + 1); j < inIndividualPool.size(); ++j) {
			Fitness::Handle lFitJ = inIndividualPool[j]->getFitness();
			if(lFitJ->isDominated(*lFitI)) {
				lS[i].push_back(j);  // Add index j to dominated set of i
				++lN[j];             // Increment domination counter of j
			} else if(lFitI->isDominated(*lFitJ)) {
				lS[j].push_back(i);  // Add index i to dominated set of j
				++lN[i];             // Increment domination counter of i
			}
		}
		if(lN[i] == 0) {         // If i is non-dominated
			outParetoFronts.back().push_back(i);
			++lParetoSorted;
		}
	}

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		uint2ordinal(1) + std::string(" Pareto front consists of ") +
			uint2str(outParetoFronts.back().size()) + " individuals");

	// Continue ranking until individual pool is empty or stop criterion reach
	while((lParetoSorted < inIndividualPool.size()) && (lParetoSorted < inSortStop)) {
		unsigned int lIndexLastFront = outParetoFronts.size() - 1;
		outParetoFronts.resize(outParetoFronts.size() + 1);
		for(unsigned int k = 0; k < outParetoFronts[lIndexLastFront].size(); ++k) {
			unsigned int lIndexPk = outParetoFronts[lIndexLastFront][k];
			for(unsigned int l = 0; l < lS[lIndexPk].size(); ++l) {
				unsigned int lIndexSl = lS[lIndexPk][l];
				if(--lN[lIndexSl] == 0) {
					outParetoFronts.back().push_back(lIndexSl);
					++lParetoSorted;
				}
			}
		}
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			uint2ordinal(outParetoFronts.size()) + std::string(" Pareto front consists of ") +
				uint2str(outParetoFronts.back().size()) + " individuals");
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator and its breeder tree into an XML streamer.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes the element named after the operator, with the attribute `ratio_name`,
 *  and the branches of the breeder tree as children.
 */
void EMO::NSGA2Op::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("ratio_name", mLMRatioName);
	for(BreederNode::Handle lNode = getRootNode(); lNode != NULL; lNode = lNode->getNextSibling()) {
		lNode->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
