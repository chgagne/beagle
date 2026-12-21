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
#include <cmath>
#include <cstdint>
#include <limits>
#include <typeinfo>

using namespace Beagle;


namespace
{

/*
 *  Dominance relations found by NSGA2Op::sortFastND(), stored as a P x P bit
 *  matrix: bit j of row i is set when individual i dominates individual j.
 *  Row i is read in increasing j, which is the order in which Open BEAGLE 4.0.0
 *  appended the dominated individuals of i to its list (entries j < i at outer
 *  iteration j, then entries j > i at iteration i), so the fronts keep the
 *  4.0.0 order. Rows are separate words, so threads that fill different rows
 *  never write the same word.
 */
class DominanceBits
{
public:
	// A P x P matrix with no relation set.
	explicit DominanceBits(unsigned int inSize) :
		mWords((inSize + 63) / 64),
		mBits(std::size_t(inSize) * mWords, 0)
	{ }
	// Records that individual inI dominates individual inJ.
	inline void set(unsigned int inI, unsigned int inJ)
	{
		mBits[std::size_t(inI) * mWords + (inJ >> 6)] |= (std::uint64_t(1) << (inJ & 63));
	}
	// Calls ioFunc(j) for each j dominated by inI, in increasing j.
	template <class F>
	inline void forEach(unsigned int inI, F& ioFunc) const
	{
		const std::uint64_t* lRow = &mBits[std::size_t(inI) * mWords];
		for(std::size_t w = 0; w < mWords; ++w) {
			std::uint64_t lWord = lRow[w];
			while(lWord != 0) {
				ioFunc((unsigned int)(w * 64 + lowestBit(lWord)));
				lWord &= (lWord - 1);
			}
		}
	}

private:
	// Index of the lowest set bit of a non-zero word.
	static inline unsigned int lowestBit(std::uint64_t inWord)
	{
#if defined(__GNUC__) || defined(__clang__)
		return (unsigned int)__builtin_ctzll(inWord);
#else
		unsigned int lIndex = 0;
		while((inWord & 1) == 0) {
			inWord >>= 1;
			++lIndex;
		}
		return lIndex;
#endif
	}

	std::size_t                mWords;  // Words per row.
	std::vector<std::uint64_t> mBits;   // Row-major bits.
};

/*
 *  Largest pool stored in a DominanceBits (P^2 / 8 bytes, 128 MiB at this
 *  size). A larger pool keeps the per-individual lists of 4.0.0, whose size
 *  follows the number of dominance relations.
 */
const unsigned int gMaxBitMatrixSize = 32768;

/*
 *  Smallest pool, and smallest number of threads, for which the fast path of
 *  NSGA2Op::sortFastND() fills the rows of the matrix in an OpenMP parallel
 *  loop. Each row is computed in full (P - 1 tests instead of (P - 1) / 2), so
 *  the row loop does about twice the work of the serial pair loop: with one
 *  thread it took twice the time of the pair loop (nsga2 with 2000 individuals,
 *  g++-16), with two threads about the same time on twice the CPU, and it is
 *  faster from three threads on. The result does not depend on the loop taken
 *  nor on the number of threads.
 */
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
const unsigned int gMinParallelSize = 512;
const int          gMinParallelThreads = 3;
#endif

/*
 *  Objectives of a pool whose fitnesses are all exactly EMO::FitnessMultiObj
 *  or all exactly EMO::FitnessMultiObjMin, valid, of the same size and without
 *  NaN, copied row by row (P x M doubles). Objectives of FitnessMultiObjMin
 *  are negated, which is exact, so that one test serves both types: i
 *  dominates j when it is at least as large on every objective and larger on
 *  one, which is what FitnessMultiObj::isDominated() and
 *  FitnessMultiObjMin::isDominated() compute for these pools. Returns false,
 *  and leaves outObjectives unspecified, for any other pool (the generic path
 *  then calls Fitness::isDominated()).
 */
bool copyObjectives(std::vector<double>&               outObjectives,
                    unsigned int&                      outNbObjectives,
                    const std::vector<const Fitness*>& inFitnesses)
{
	if(inFitnesses.empty() || (inFitnesses[0] == NULL)) return false;
	const Fitness&        lFirst = *inFitnesses[0];
	const std::type_info& lType = typeid(lFirst);
	double                lSign = 1.0;
	if(lType == typeid(EMO::FitnessMultiObjMin))
		lSign = -1.0;
	else if(lType != typeid(EMO::FitnessMultiObj))
		return false;
	outNbObjectives = (unsigned int)static_cast<const EMO::FitnessMultiObj*>(inFitnesses[0])->size();
	outObjectives.resize(inFitnesses.size() * std::size_t(outNbObjectives));
	for(std::size_t i = 0; i < inFitnesses.size(); ++i) {
		if(inFitnesses[i] == NULL) return false;
		const Fitness& lAny = *inFitnesses[i];
		if(typeid(lAny) != lType) return false;
		const EMO::FitnessMultiObj& lFitness = static_cast<const EMO::FitnessMultiObj&>(lAny);
		if((lFitness.isValid() == false) || (lFitness.size() != outNbObjectives)) return false;
		for(unsigned int k = 0; k < outNbObjectives; ++k) {
			if(std::isnan(lFitness[k])) return false;
			outObjectives[i * outNbObjectives + k] = lSign * lFitness[k];
		}
	}
	return true;
}

/*
 *  Dominance between rows inA and inB of the objectives of copyObjectives():
 *  1 if inA dominates inB, -1 if inB dominates inA, 0 otherwise (equal
 *  vectors, or each better on some objective).
 */
inline int compareRows(const double* inA, const double* inB, unsigned int inNbObjectives)
{
	bool lGreater = false;
	bool lLess = false;
	for(unsigned int k = 0; k < inNbObjectives; ++k) {
		if(inA[k] > inB[k])
			lGreater = true;
		else if(inA[k] < inB[k])
			lLess = true;
		if(lGreater && lLess) return 0;
	}
	if(lGreater) return 1;
	if(lLess) return -1;
	return 0;
}

/*
 *  Non-dominated sort of a two-objective pool, given as the objectives of
 *  copyObjectives() (inSize rows of two doubles, to be maximized), in
 *  O(P log P): the efficient non-dominated sort with binary search (ENS-BS,
 *  Zhang, Tian, Cheng and Jin, IEEE TEVC 2015), specialized to two objectives.
 *
 *  The individuals are visited in decreasing lexicographic order (objective 0,
 *  then objective 1; equal points by increasing index), so that every
 *  individual that dominates p is visited before p. Within a front, the
 *  members visited so far are mutually non-dominated, so their objective 1 does
 *  not decrease in visiting order, and the last member visited has the largest
 *  objective 1 and the smallest objective 0 of its front: the front dominates
 *  p exactly when that member does, which takes one comparison. If front k
 *  does not dominate p, no later front does (a member of front k + 1 that
 *  dominated p would be dominated by a member of front k, which would then
 *  dominate p by transitivity), so a binary search over the fronts finds the
 *  first one that does not dominate p, which is p's front; p becomes its last
 *  member, or starts a new front. Equal points share a front. The fronts are
 *  those of Deb's algorithm, as the relation is the same.
 *
 *  outRanks receives the front of each individual, from 0; the return value is
 *  the number of fronts.
 */
unsigned int rankTwoObjectives(std::vector<unsigned int>& outRanks, const std::vector<double>& inObjectives, unsigned int inSize)
{
	std::vector<unsigned int> lOrder(inSize);
	for(unsigned int i = 0; i < inSize; ++i) lOrder[i] = i;
	std::sort(lOrder.begin(), lOrder.end(), [&inObjectives](unsigned int inA, unsigned int inB) {
		const double* lA = &inObjectives[std::size_t(inA) * 2];
		const double* lB = &inObjectives[std::size_t(inB) * 2];
		if(lA[0] != lB[0]) return lA[0] > lB[0];
		if(lA[1] != lB[1]) return lA[1] > lB[1];
		return inA < inB;
	});
	// Last member visited of each front.
	std::vector<unsigned int> lLast;
	outRanks.assign(inSize, 0);
	for(unsigned int lIndexP : lOrder) {
		const double* lP = &inObjectives[std::size_t(lIndexP) * 2];
		// First front whose last member does not dominate p. That member is at
		// least as large as p on objective 0 (visiting order), so it dominates p
		// when it is larger on objective 1, or equal on objective 1 and larger on
		// objective 0.
		std::size_t lLow = 0;
		std::size_t lHigh = lLast.size();
		while(lLow < lHigh) {
			const std::size_t lMiddle = (lLow + lHigh) / 2;
			const double*     lQ = &inObjectives[std::size_t(lLast[lMiddle]) * 2];
			if((lQ[1] > lP[1]) || ((lQ[1] == lP[1]) && (lQ[0] > lP[0])))
				lLow = lMiddle + 1;
			else
				lHigh = lMiddle;
		}
		if(lLow == lLast.size())
			lLast.push_back(lIndexP);
		else
			lLast[lLow] = lIndexP;
		outRanks[lIndexP] = (unsigned int)lLow;
	}
	return (unsigned int)lLast.size();
}

}


namespace Beagle
{
namespace EMO
{

/*!
 *  \brief Record sorted by NSGA2Op::evalCrowdingDistance(): the value of the
 *    objective being sorted and the index of the individual in the front.
 *
 *  Before 4.1.0 the sort used (index, Beagle::Fitness::Handle) pairs and read
 *  the objective through the handle at each comparison. The records give
 *  std::sort the same comparison outcomes on the same input order, so the same
 *  permutation, ties included: neither libc++ nor libstdc++ chooses its
 *  algorithm from the element type when the comparator is not std::less
 *  (libc++'s branchless sort is for arithmetic types only), and their
 *  thresholds are constants. The seeded NSGA-II tests check it.
 */
struct CrowdingRecord
{
	double       mKey;    //!< Value of the objective sorted.
	unsigned int mIndex;  //!< Index of the individual in the front.
};

/*!
 *  \brief Orders crowding records by increasing key (a function object, so that
 *    std::sort inlines the comparison).
 */
struct IsLessCrowdingRecord
{
	/*!
	 *  \brief Compares two records.
	 *  \param inLeft Left record.
	 *  \param inRight Right record.
	 *  \return True if the key of \p inLeft is strictly less than that of \p inRight.
	 */
	bool operator()(const CrowdingRecord& inLeft, const CrowdingRecord& inRight) const
	{
		return inLeft.mKey < inRight.mKey;
	}
};

/*!
 *  \brief Orders crowding distances by decreasing distance, then decreasing
 *    index, with NaN distances last.
 *
 *  Internal to NSGA2Op::evalCrowdingDistance(). Without NaN it is
 *  `std::greater<std::pair<double, unsigned int>>`, the order of 4.0.0; a NaN
 *  distance (an individual with a NaN objective) goes after every number, and
 *  NaN distances are ordered by decreasing index, so that the order is a strict
 *  weak ordering, as `std::sort` requires.
 */
class IsGreaterDistancePredicate
{
public:
	/*!
	 *  \brief Compares two (distance, index) pairs.
	 *  \param inLeft Left pair.
	 *  \param inRight Right pair.
	 *  \return True if \p inLeft comes before \p inRight.
	 */
	inline bool operator()(const std::pair<double, unsigned int>& inLeft,
	                       const std::pair<double, unsigned int>& inRight) const
	{
		const bool lLeftNaN = std::isnan(inLeft.first);
		const bool lRightNaN = std::isnan(inRight.first);
		if(lLeftNaN || lRightNaN) {
			if(lLeftNaN && lRightNaN) return inLeft.second > inRight.second;
			return lRightNaN;
		}
		return inLeft > inRight;
	}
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
	breedOffspring(ioDeme, lLambda, lRoulette, lOffsprings, ioContext);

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
	// The parents and offspring not kept become spares of the deme.
	lLastFrontIndiv.clear();
	recycle(lOffsprings, ioDeme);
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
 *    Individuals with a NaN objective come last, by decreasing index, with a
 *    NaN distance.
 *  \param inIndividualPool Individuals of the front; their fitnesses must be
 *    valid and have the same number of objectives.
 *
 *  Each objective's contribution is divided by its range on the front, as
 *  described in the class description. With one or two individuals, all
 *  distances are infinite; an empty pool gives an empty result. The number of
 *  objectives is read from the last individual's fitness.
 *
 *  Since 4.1.0, an individual with a NaN objective takes no part in the
 *  computation: the other individuals get the distances they would get without
 *  it, and it is placed after all of them. In 4.0.0 a NaN made the comparisons
 *  of `std::sort` inconsistent (undefined behaviour). Pools without NaN give
 *  the 4.0.0 result.
 */
void EMO::NSGA2Op::evalCrowdingDistance(NSGA2Op::Distances&    outDistances,
                                        const Individual::Bag& inIndividualPool) const
{
	Beagle_StackTraceBeginM();
	outDistances.clear();
	if(inIndividualPool.size() == 0) return;
	outDistances.resize(inIndividualPool.size());
	const unsigned int lNumberObjectives = inIndividualPool.back()->getFitness()->getNumberOfObjectives();
	// Individuals with a NaN objective take no part (their distance is NaN). The
	// objectives of the others are read once (one getObjective() call each, so
	// any fitness type works) into lObjectives, a row of lNumberObjectives values
	// per record; the records carry the key of the objective being sorted.
	std::vector<double>         lObjectives;
	std::vector<CrowdingRecord> lCrowdingSet;
	lObjectives.reserve(std::size_t(inIndividualPool.size()) * lNumberObjectives);
	lCrowdingSet.reserve(inIndividualPool.size());
	for(unsigned int i = 0; i < inIndividualPool.size(); ++i) {
		outDistances[i].first = 0.;
		outDistances[i].second = i;
		const Fitness*    lFitness = inIndividualPool[i]->getFitnessPointer();
		const std::size_t lStart = lObjectives.size();
		bool              lHasNaN = false;
		for(unsigned int j = 0; j < lNumberObjectives; ++j) {
			const double lObj = lFitness->getObjective(j);
			if(std::isnan(lObj)) {
				lHasNaN = true;
				break;
			}
			lObjectives.push_back(lObj);
		}
		if(lHasNaN) {
			lObjectives.resize(lStart);
			outDistances[i].first = std::numeric_limits<double>::quiet_NaN();
		} else {
			CrowdingRecord lRecord;
			lRecord.mKey = 0.;
			lRecord.mIndex = i;
			lCrowdingSet.push_back(lRecord);
		}
	}
	// Row of each record's objectives in lObjectives, by record position at the start.
	std::vector<std::size_t> lRow(inIndividualPool.size(), 0);
	for(std::size_t r = 0; r < lCrowdingSet.size(); ++r) lRow[lCrowdingSet[r].mIndex] = r * lNumberObjectives;
	for(unsigned int j = 0; (j < lNumberObjectives) && (lCrowdingSet.empty() == false); ++j) {
		for(std::size_t r = 0; r < lCrowdingSet.size(); ++r)
			lCrowdingSet[r].mKey = lObjectives[lRow[lCrowdingSet[r].mIndex] + j];
		std::sort(lCrowdingSet.begin(), lCrowdingSet.end(), IsLessCrowdingRecord());
		outDistances[lCrowdingSet.front().mIndex].first = DBL_MAX;
		outDistances[lCrowdingSet.back().mIndex].first = DBL_MAX;
		// Each objective's contribution is divided by its range on the front (Deb et
		// al. 2002); an objective with a zero range contributes nothing.
		const double lRange = lCrowdingSet.back().mKey - lCrowdingSet.front().mKey;
		if(lRange <= 0.0) continue;
		for(unsigned int k = 1; k < (lCrowdingSet.size() - 1); ++k) {
			if(outDistances[lCrowdingSet[k].mIndex].first < DBL_MAX) {
				const double lObjDiff = lCrowdingSet[k + 1].mKey - lCrowdingSet[k - 1].mKey;
				outDistances[lCrowdingSet[k].mIndex].first += (lObjDiff / lRange);
			}
		}
	}
	std::sort(outDistances.begin(), outDistances.end(), IsGreaterDistancePredicate());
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
 *
 *  \par Implementation (since 4.1.0)
 *  The fitnesses are read once. When every fitness of the pool is exactly a
 *  Beagle::EMO::FitnessMultiObj, or every one exactly a
 *  Beagle::EMO::FitnessMultiObjMin, all valid, with the same number of
 *  objectives and no NaN objective, the objectives are copied into one
 *  contiguous array and each pair is compared in one pass that gives both
 *  directions; any other pool (a subclass, an invalid fitness, a NaN, mixed
 *  sizes) calls Beagle::Fitness::isDominated() as before. The sets
 *  \f$S_p\f$ are a bit matrix of \f$N^2/8\f$ bytes (lists, as before 4.1.0,
 *  above 32768 individuals), read in increasing index, which is the order in
 *  which 4.0.0 filled its lists: the fronts and their order are those of 4.0.0.
 *  In an OpenMP build, the fast path fills the matrix in a parallel loop over
 *  its rows for pools of 512 individuals or more when at least three threads
 *  are available (omp_get_max_threads(), outside any parallel region); each
 *  row is computed by one thread, so the result does not depend on the number
 *  of threads. That loop compares each pair twice, so with one or two threads
 *  the serial loop over pairs is used.
 *
 *  \par Two objectives (since 4.1.0)
 *  A pool that takes the fast path with exactly two objectives is not sorted
 *  by pairs: a lexicographic sort and a binary search over the fronts (ENS-BS,
 *  Zhang et al. 2015) rank it in \f$O(N \log N)\f$, serially. The fronts, and
 *  the front at which the sort stops, are those of Deb's algorithm; each front
 *  lists its individuals in increasing index. For the first front this is the
 *  4.0.0 order; 4.0.0 listed the later fronts in order of discovery, so the
 *  order of the individuals copied into the deme, and the crowding tie-break
 *  by index, can differ from 4.0.0: the fronts kept are the same, but the
 *  individuals taken from the last front can differ.
 *
 *  If a front comes out empty while individuals are left, the relation of
 *  Beagle::Fitness::isDominated() has a cycle among them (it is not transitive,
 *  as with NaN objectives, whose comparisons are skipped). The individuals left
 *  then form the last front, in increasing index, and the sort ends; 4.0.0
 *  looped forever in that case.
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
	unsigned int       lParetoSorted = 0;
	const unsigned int lPoolSize = inIndividualPool.size();
	// Fitnesses taken once, without a handle copy per pair.
	std::vector<const Fitness*> lFitnesses(lPoolSize);
	for(unsigned int i = 0; i < lPoolSize; ++i) lFitnesses[i] = inIndividualPool[i]->getFitnessPointer();
	std::vector<double> lObjectives;
	unsigned int        lNbObjectives = 0;
	const bool          lFastPath = copyObjectives(lObjectives, lNbObjectives, lFitnesses);

	// Two objectives on the fast path: O(P log P) sort, each front in
	// increasing index, as many fronts as Deb's loop below would give.
	if(lFastPath && (lNbObjectives == 2)) {
		std::vector<unsigned int> lRanks;
		const unsigned int        lNbFronts = rankTwoObjectives(lRanks, lObjectives, lPoolSize);
		std::vector<unsigned int> lFrontSizes(lNbFronts, 0);
		for(unsigned int i = 0; i < lPoolSize; ++i) ++lFrontSizes[lRanks[i]];
		// Fronts kept: the first, then the next while fewer than inSortStop
		// individuals are sorted.
		unsigned int lNbKept = 1;
		lParetoSorted = lFrontSizes[0];
		while((lNbKept < lNbFronts) && (lParetoSorted < inSortStop)) lParetoSorted += lFrontSizes[lNbKept++];
		outParetoFronts.resize(lNbKept);
		for(unsigned int k = 0; k < lNbKept; ++k) outParetoFronts[k].reserve(lFrontSizes[k]);
		for(unsigned int i = 0; i < lPoolSize; ++i) {
			if(lRanks[i] < lNbKept) outParetoFronts[lRanks[i]].push_back(i);
		}
		for(unsigned int k = 0; k < lNbKept; ++k) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				uint2ordinal(k + 1) + std::string(" Pareto front consists of ") +
					uint2str(outParetoFronts[k].size()) + " individuals");
		}
		return;
	}

	// N: Number of dominating individuals
	std::vector<unsigned int> lN(lPoolSize, 0);
	// S: Set of dominated individuals, as a bit matrix (rows read in increasing
	// index), or as lists for very large pools. Both give the 4.0.0 order.
	const bool    lUseBits = (lPoolSize <= gMaxBitMatrixSize);
	DominanceBits lBits(lUseBits ? lPoolSize : 0);
	Fronts        lS(lUseBits ? 0 : lPoolSize);

	// First pass to get first Pareto front and domination sets
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	// The team of the loop below has omp_get_max_threads() threads, or one
	// inside an active parallel region (nested parallelism is off by default).
	if(lFastPath && lUseBits && (lPoolSize >= gMinParallelSize) && (omp_get_max_threads() >= gMinParallelThreads) && !ThreadIndex::inParallel()) {
		// Row i alone: the individuals i dominates and the number that dominate i.
		const int lSize = (int)lPoolSize;
#pragma omp parallel for schedule(static)
		for(int i = 0; i < lSize; ++i) {
			const double* lRowI = &lObjectives[std::size_t(i) * lNbObjectives];
			unsigned int  lDominators = 0;
			for(int j = 0; j < lSize; ++j) {
				if(j == i) continue;
				const int lRelation = compareRows(lRowI, &lObjectives[std::size_t(j) * lNbObjectives], lNbObjectives);
				if(lRelation > 0)
					lBits.set(i, j);
				else if(lRelation < 0)
					++lDominators;
			}
			lN[i] = lDominators;
		}
	} else
#endif
	{
		for(unsigned int i = 0; i < lPoolSize; ++i) {
			for(unsigned int j = (i + 1); j < lPoolSize; ++j) {
				int lRelation = 0;
				if(lFastPath) {
					lRelation = compareRows(&lObjectives[std::size_t(i) * lNbObjectives],
					                        &lObjectives[std::size_t(j) * lNbObjectives], lNbObjectives);
				} else if(lFitnesses[j]->isDominated(*lFitnesses[i])) {
					lRelation = 1;
				} else if(lFitnesses[i]->isDominated(*lFitnesses[j])) {
					lRelation = -1;
				}
				if(lRelation > 0) {
					// Add index j to dominated set of i, increment domination counter of j
					if(lUseBits)
						lBits.set(i, j);
					else
						lS[i].push_back(j);
					++lN[j];
				} else if(lRelation < 0) {
					// Add index i to dominated set of j, increment domination counter of i
					if(lUseBits)
						lBits.set(j, i);
					else
						lS[j].push_back(i);
					++lN[i];
				}
			}
		}
	}
	// A front that comes out empty while individuals are left means that the
	// relation has a cycle (a fitness whose isDominated() is not transitive, such
	// as one with NaN objectives); 4.0.0 then added empty fronts forever. The
	// individuals left form the front, in increasing index, and the sort ends.
	auto lTakeCycles = [&](std::vector<unsigned int>& ioFront) {
		if(ioFront.empty() && (lParetoSorted < lPoolSize)) {
			for(unsigned int i = 0; i < lPoolSize; ++i) {
				if(lN[i] != 0) ioFront.push_back(i);
			}
			lParetoSorted = lPoolSize;
		}
	};

	// Non-dominated individuals, in increasing index.
	for(unsigned int i = 0; i < lPoolSize; ++i) {
		if(lN[i] == 0) {
			outParetoFronts.back().push_back(i);
			++lParetoSorted;
		}
	}
	lTakeCycles(outParetoFronts.back());

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		uint2ordinal(1) + std::string(" Pareto front consists of ") +
			uint2str(outParetoFronts.back().size()) + " individuals");

	// Continue ranking until individual pool is empty or stop criterion reach
	while((lParetoSorted < lPoolSize) && (lParetoSorted < inSortStop)) {
		unsigned int lIndexLastFront = outParetoFronts.size() - 1;
		outParetoFronts.resize(outParetoFronts.size() + 1);
		std::vector<unsigned int>& lNewFront = outParetoFronts.back();
		auto                       lRelease = [&](unsigned int inIndexSl) {
			if(--lN[inIndexSl] == 0) {
				lNewFront.push_back(inIndexSl);
				++lParetoSorted;
			}
		};
		for(unsigned int k = 0; k < outParetoFronts[lIndexLastFront].size(); ++k) {
			unsigned int lIndexPk = outParetoFronts[lIndexLastFront][k];
			if(lUseBits) {
				lBits.forEach(lIndexPk, lRelease);
			} else {
				for(unsigned int l = 0; l < lS[lIndexPk].size(); ++l) lRelease(lS[lIndexPk][l]);
			}
		}
		lTakeCycles(lNewFront);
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
