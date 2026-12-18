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
 *  \file   ipd/IPDEvalOp.cpp
 *  \brief  Implementation of the class IPDEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Coev.hpp"
#include "Beagle/BitStr.hpp"
#include "IPDEvalOp.hpp"

#include <cmath>
#include <algorithm>

using namespace Beagle;

/*!
 *  \brief Constructs the operator, named "IPDEvalOp", for one population.
 *  \param inSetID ID of the evaluation sets of the population: 0 for the first population,
 *    1 for the second. The sets are sorted by ID before evaluateSets() is called, so ioSets[0]
 *    is always the set of the first population and ioSets[1] the one of the second.
 */
IPDEvalOp::IPDEvalOp(unsigned int inSetID) :
	Coev::EvaluationOp("IPDEvalOp"),
	mSetID(inSetID)
{ }


/*!
 *  \brief Allocates an operator with the allocator's set ID.
 *  \return New IPDEvalOp.
 */
Object* IPDEvalOp::Alloc::allocate() const
{
	return new IPDEvalOp(mSetID);
}


/*!
 *  \brief Allocates a copy of an operator, set ID included.
 *  \param inOriginal Operator to copy; must be an IPDEvalOp.
 *  \return New IPDEvalOp, copy of \p inOriginal.
 */
Object* IPDEvalOp::Alloc::clone(const Object& inOriginal) const
{
	return new IPDEvalOp(castObjectT<const IPDEvalOp&>(inOriginal));
}


/*!
 *  \brief Copies an operator into another, set ID included.
 *  \param outCopy Operator written; must be an IPDEvalOp.
 *  \param inOriginal Operator copied; must be an IPDEvalOp.
 */
void IPDEvalOp::Alloc::copy(Object& outCopy, const Object& inOriginal) const
{
	castObjectT<IPDEvalOp&>(outCopy) = castObjectT<const IPDEvalOp&>(inOriginal);
}


/*!
 *  \brief Pairs the individuals of the two sets and gives each the score of its first game.
 *  \param ioSets The two sets of the round, sorted by ID: the first
 *    population's, then the second's. Their order is shuffled and the fitness
 *    of their individuals is set.
 *
 *  See the class description for the pairing. Each score is set with
 *  assignFitness(), which also counts the evaluation in the individual's
 *  population. Debug builds check that there are two non-empty sets.
 */
void IPDEvalOp::evaluateSets(Beagle::Coev::EvaluationOp::EvalSetVector& ioSets)
{
	Beagle_AssertM(ioSets.size() == 2);
	Beagle_AssertM(ioSets[0].mIndividuals.size() > 0);
	Beagle_AssertM(ioSets[1].mIndividuals.size() > 0);
	// Shuffle first population.
	randomShuffle(ioSets[0].mIndividuals.begin(), ioSets[0].mIndividuals.end(),
	              ioSets[0].mContext->getSystem().getRandomizer());
	// Shuffle second population if its size is > than first population.
	if(ioSets[1].mIndividuals.size() > ioSets[0].mIndividuals.size()) {
		randomShuffle(ioSets[1].mIndividuals.begin(), ioSets[1].mIndividuals.end(),
		              ioSets[1].mContext->getSystem().getRandomizer());
	}
	// Mate individuals one by one, until all individuals are evaluated.
	unsigned int lMaxSize = maxOf(ioSets[0].mIndividuals.size(), ioSets[1].mIndividuals.size());
	for(unsigned int i = 0; i < lMaxSize; ++i) {
		unsigned int lIndex1 = i % ioSets[0].mIndividuals.size();
		Individual&  lIndividual1 = *ioSets[0].mIndividuals[lIndex1];
		unsigned int lScore1 = 0;
		unsigned int lIndex2 = i % ioSets[1].mIndividuals.size();
		Individual&  lIndividual2 = *ioSets[1].mIndividuals[lIndex2];
		unsigned int lScore2 = 0;
		playIPD(lIndividual1, lIndividual2, lScore1, lScore2);
		if(i < ioSets[0].mIndividuals.size()) {
			assignFitness(new EC::FitnessSimple(float(lScore1)), lIndividual1, *ioSets[0].mContext);
		}
		if(i < ioSets[1].mIndividuals.size()) {
			assignFitness(new EC::FitnessSimple(float(lScore2)), lIndividual2, *ioSets[1].mContext);
		}
	}
}


/*!
 *  \brief Adds the individuals to the exchange as one set and waits for their evaluation.
 *  \param ioIndivBag Individuals to evaluate: the whole deme when called by
 *    operate(), one offspring when the operator is a breeder.
 *  \param ioContext Context of the population, kept in the set for evaluateSets().
 *
 *  The set carries the operator's set ID. The call blocks until the other
 *  population has added its set and the round has been evaluated.
 */
void IPDEvalOp::makeSets(Individual::Bag& ioIndivBag, Context::Handle ioContext)
{
	EvalSet lEvalSet(ioIndivBag, ioContext, mSetID);
	addSet(lEvalSet);
}


/*!
 *  \brief Plays a game of 8 turns between two strategies.
 *  \param inInd1 First player; must hold one bit string of at least 3 bits.
 *  \param inInd2 Second player; same requirement.
 *  \param outScoreInd1 Total payoff of the first player, between 0 and 40.
 *  \param outScoreInd2 Total payoff of the second player, between 0 and 40.
 *
 *  Turn 1 plays bit 0 of each strategy. Each of the 7 next turns plays, for
 *  each player, bit 1 if the opponent cooperated at the previous turn and bit
 *  2 if it defected; the two moves of a turn are chosen from the previous turn
 *  only, so neither player sees the other's current move. Each turn adds
 *  T = 5 (defect against a cooperator), R = 3 (both cooperate), P = 1 (both
 *  defect) or S = 0 (cooperate against a defector). For example, tit for tat
 *  (1-1-0) against always defect (0-0-0) scores 0 + 7 x 1 = 7, and its
 *  opponent 5 + 7 x 1 = 12.
 */
void IPDEvalOp::playIPD(const Beagle::Individual& inInd1, const Beagle::Individual& inInd2,
                        unsigned int& outScoreInd1, unsigned int& outScoreInd2) const
{
	Beagle_AssertM(inInd1.size() == 1);
	Beagle_AssertM(inInd2.size() == 1);
	const BitStr::BitString& lBS1 = castObjectT<const BitStr::BitString&>(*inInd1[0]);
	const BitStr::BitString& lBS2 = castObjectT<const BitStr::BitString&>(*inInd2[0]);
	bool                     lMove1 = lBS1[0];
	bool                     lMove2 = lBS2[0];
	if(lMove1) {
		if(lMove2) {        // All cooperate: reward R
			outScoreInd1 = 3;
			outScoreInd2 = 3;
		} else {              // 1: cooperate, 2: defect: sucker S, temptation T
			outScoreInd1 = 0;
			outScoreInd2 = 5;
		}
	} else {
		if(lMove2) {        // 1: defect, 2: cooperate: temptation T, sucker S
			outScoreInd1 = 5;
			outScoreInd2 = 0;
		} else {              // All defect: punishment P
			outScoreInd1 = 1;
			outScoreInd2 = 1;
		}
	}
	for(unsigned int i = 0; i < 7; ++i) {
		bool lLastMove1 = lMove1;
		if(lMove2)
			lMove1 = lBS1[1];
		else
			lMove1 = lBS1[2];
		if(lLastMove1)
			lMove2 = lBS2[1];
		else
			lMove2 = lBS2[2];
		if(lMove1) {
			if(lMove2) {        // All cooperate: reward R
				outScoreInd1 += 3;
				outScoreInd2 += 3;
			} else {              // 1: cooperate, 2: defect: sucker S, temptation T
				outScoreInd2 += 5;
			}
		} else {
			if(lMove2) {        // 1: defect, 2: cooperate: temptation T, sucker S
				outScoreInd1 += 5;
			} else {              // All defect: punishment P
				outScoreInd1 += 1;
				outScoreInd2 += 1;
			}
		}
	}
}
