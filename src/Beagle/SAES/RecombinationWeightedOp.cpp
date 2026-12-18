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
 *  \file   Beagle/SAES/RecombinationWeightedOp.cpp
 *  \brief  Source code of class SAES::RecombinationWeightedOp.
 *  \author Christian Gagne
 */

#include "Beagle/SAES.hpp"

#include <cfloat>
#include <cmath>
#include <float.h>
#include <algorithm>
#include <string>

using namespace Beagle;

namespace
{

/*!
 *  \brief Orders individuals best first, those without a valid fitness last.
 *  \param inLeft First individual (an element of a Beagle::Individual::Bag).
 *  \param inRight Second individual.
 *  \return True if \p inLeft has a valid fitness and \p inRight has none, or if
 *    both are valid and \p inLeft is better (Beagle::IsMorePointerPredicate).
 *
 *  An invalid fitness is neither less nor more than any other, so
 *  Beagle::IsMorePointerPredicate alone is not a strict weak order on a pool
 *  that mixes valid and invalid fitnesses. This one is; on valid fitnesses it
 *  gives the same order, and individuals without a valid fitness are all
 *  equivalent (a stable sort keeps their pool order).
 */
bool isBetterRanked(const Pointer& inLeft, const Pointer& inRight)
{
	const Fitness::Handle lLeftFitness = castObjectT<const Individual&>(*inLeft).getFitness();
	const Fitness::Handle lRightFitness = castObjectT<const Individual&>(*inRight).getFitness();
	const bool            lLeftValid = (lLeftFitness != NULL) && lLeftFitness->isValid();
	const bool            lRightValid = (lRightFitness != NULL) && lRightFitness->isValid();
	if(lLeftValid != lRightValid) return lLeftValid;
	if(lLeftValid == false) return false;
	return IsMorePointerPredicate()(inLeft, inRight);
}

} // namespace


/*!
 *  \brief Constructs an SA-ES weighted intermediate recombination operator.
 *  \param inRecombPbName Register key of the recombination probability; it can
 *    also be set by the XML attribute `recombpb`.
 *  \param inNumberRecombName Register key of the number of parents; it can also
 *    be set by the XML attribute `nbrindrecomb`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SAES::RecombinationWeightedOp::RecombinationWeightedOp(std::string inRecombPbName,
                                                       std::string inNumberRecombName,
                                                       std::string inName) :
	EC::RecombinationOp(inRecombPbName, inNumberRecombName, inName)
{ }


/*!
 *  \brief Makes one child whose values and strategies are the rank-weighted
 *    means of the parents'.
 *  \param inIndivPool Parents; their genotypes must be Beagle::SAES::PairVector.
 *    Neither the bag nor the parents are modified (a copy of the bag is sorted).
 *  \param ioContext Evolutionary context; its factory makes the child.
 *  \return The new child, as described in the class description.
 */
Individual::Handle SAES::RecombinationWeightedOp::recombine(Individual::Bag& inIndivPool,
                                                            Context&         ioContext)
{
	Beagle_StackTraceBeginM();

	// The rank weights go from the best parent to the worst: sort a copy of the
	// pool by fitness, best first, invalid fitnesses last (stable, so that equal
	// fitnesses keep their order).
	Individual::Bag lPool(inIndivPool);
	std::stable_sort(lPool.begin(), lPool.end(), isBetterRanked);

	// Compute recombination weights.
	std::vector<double> lWeights(lPool.size());
	for(unsigned int i = 0; i < lWeights.size(); ++i) {
		lWeights[i] = std::log(double(lWeights.size() + 1));
		lWeights[i] -= std::log(double(i + 1));
	}

	// Recombine parents to generate new individual.
	const Factory&            lFactory = ioContext.getSystem().getFactory();
	Individual::Alloc::Handle lIndivAlloc =
		castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
	Genotype::Alloc::Handle lGenotypeAlloc =
		castHandleT<Genotype::Alloc>(lFactory.getConceptAllocator("Genotype"));
	Individual::Handle               lChildIndiv = castHandleT<Individual>(lIndivAlloc->allocate());
	std::vector<std::vector<double>> lCountGenoSum;
	for(unsigned int i = 0; i < lPool.size(); ++i) {
		const unsigned int lPoolISize = lPool[i]->size();
		const unsigned int lChildSize = lChildIndiv->size();
		if(lPoolISize > lChildSize) {
			lCountGenoSum.resize(lPoolISize);
			lChildIndiv->resize(lPoolISize);
			for(unsigned int j = lChildSize; j < lPoolISize; ++j) {
				(*lChildIndiv)[j] = castHandleT<Genotype>(lGenotypeAlloc->allocate());
			}
		}
		for(unsigned int j = 0; j < lPoolISize; ++j) {
			SAES::PairVector::Handle lChildGenoJ = castHandleT<SAES::PairVector>((*lChildIndiv)[j]);
			SAES::PairVector::Handle lPoolIGenoJ = castHandleT<SAES::PairVector>((*lPool[i])[j]);
			const unsigned int       lPoolIGenoJSize = lPoolIGenoJ->size();
			if(lPoolIGenoJSize > lChildGenoJ->size()) {
				// Both sums start at zero (a default Pair has strategy 1.0).
				lChildGenoJ->resize(lPoolIGenoJSize, SAES::Pair(0.0, 0.0));
				lCountGenoSum[j].resize(lPoolIGenoJSize, 0);
			}
			for(unsigned int k = 0; k < lPoolIGenoJSize; ++k) {
				(*lChildGenoJ)[k].mValue += (lWeights[i] * (*lPoolIGenoJ)[k].mValue);
				(*lChildGenoJ)[k].mStrategy += (lWeights[i] * (*lPoolIGenoJ)[k].mStrategy);
				lCountGenoSum[j][k] += lWeights[i];
			}
		}
	}
	for(unsigned int i = 0; i < lChildIndiv->size(); ++i) {
		SAES::PairVector::Handle lChildGenoI = castHandleT<SAES::PairVector>((*lChildIndiv)[i]);
		for(unsigned int j = 0; j < lChildGenoI->size(); ++j) {
			(*lChildGenoI)[j].mValue /= lCountGenoSum[i][j];
			(*lChildGenoI)[j].mStrategy /= lCountGenoSum[i][j];
		}
	}

	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lChildIndiv);

	return lChildIndiv;
	Beagle_StackTraceEndM();
}
