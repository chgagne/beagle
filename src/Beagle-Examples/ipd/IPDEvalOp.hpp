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
 *  \file   ipd/IPDEvalOp.hpp
 *  \brief  Definition of the class IPDEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares IPDEvalOp, the co-evolutionary evaluation operator of the iterated
 *  prisoner's dilemma example, and defines the IPD group that documents the
 *  example as a whole.
 */

/*!
 *  \defgroup IPD Iterated Prisoner's Dilemma Co-evolution GA Example
 *  \brief Iterated prisoner's dilemma (ipd): two populations of strategies evolved against each other.
 *
 *  Two populations of prisoner's dilemma strategies evolve at the same time,
 *  each in its own thread, and every individual is scored by playing a game
 *  against an individual of the other population. It is the simplest
 *  co-evolution of the distribution: both populations have the same
 *  representation and the same evaluation operator, and each round of
 *  evaluation pairs one set from each population. Compare with the CoSym
 *  example, where the populations differ and each is evaluated against the
 *  best of the other.
 *
 *  \par Representation
 *  A Beagle::BitStr::BitString of 3 bits, each an action (1 cooperates, 0
 *  defects): bit 0 is the first move, bit 1 the move after the opponent
 *  cooperated, bit 2 the move after the opponent defected. For example:
 *  | Bits 0-1-2 | Strategy |
 *  |---|---|
 *  | 1-1-0 | tit for tat: cooperate first, then copy the opponent |
 *  | 0-1-0 | suspicious tit for tat: defect first, then copy the opponent |
 *  | 0-0-0 | always defect |
 *  | 1-1-1 | always cooperate |
 *
 *  \par Fitness
 *  A game has 8 turns; both players move at the same time, each from the
 *  opponent's previous move. The fitness, a Beagle::EC::FitnessSimple to
 *  maximize, is the sum of the player's payoffs over the 8 turns:
 *  | Player \ Opponent | cooperates | defects |
 *  |---|---|---|
 *  | cooperates | R = 3 | S = 0 |
 *  | defects | T = 5 | P = 1 |
 *  As \f$T > R > P > S\f$, defecting pays more in a single turn whatever the
 *  opponent does; as \f$2R > T + S\f$, mutual cooperation pays more than taking
 *  turns at exploiting each other. The score of a game is between 0 (always
 *  cooperate against always defect) and 40 (the reverse).
 *
 *  \par How the program is built
 *  The main routine (IPDMain.cpp) creates one Beagle::Coev::Exchange with a
 *  trigger of 2 and starts one std::thread per population. Each thread builds
 *  its own Beagle::System with Beagle::BitStr::Package (3 bits) and
 *  Beagle::Coev::Package, registers an IPDEvalOp allocator carrying the
 *  population's set ID (0 or 1), adds the exchange as a component, and runs a
 *  Beagle::Evolver with `-OBconf=ipd-thread1.conf` or `ipd-thread2.conf`
 *  followed by the command-line arguments.
 *
 *  \par Configuration
 *  The two files are the same algorithm: uniform initialization, then at each
 *  generation tournament selection, bit-flip mutation (no crossover),
 *  evaluation, statistics, `TermMaxGenOp` followed by Coev-TermBroadcastOp,
 *  which makes both populations stop at the same generation, and a milestone.
 *  They differ by the seed (`ec.rand.seed` 1 and 2), the console log level,
 *  the log file and the milestone prefix. The population size keeps its
 *  default (`ec.pop.size` 100).
 */

#ifndef IPDEvalOp_hpp
#define IPDEvalOp_hpp

#include "Beagle/Coev.hpp"
#include <vector>


/*!
 *  \class IPDEvalOp IPDEvalOp.hpp "IPDEvalOp.hpp"
 *  \brief Co-evolutionary evaluation operator of ipd: pairs the two populations and plays one game per pair.
 *  \ingroup IPD
 *
 *  Each population has its own IPDEvalOp, which differs only by its set ID: 0
 *  for the first population, 1 for the second. makeSets() hands the
 *  individuals of the deme to the shared Beagle::Coev::Exchange as one set
 *  with that ID, and waits. When both sets are in (trigger 2), the exchange
 *  sorts them by ID and calls evaluateSets() of the operator that added the
 *  second one, in its thread: whichever population that is, set 0 is the first
 *  population and set 1 the second.
 *
 *  \par Algorithm
 *  evaluateSets() shuffles the first set with the first population's
 *  randomizer (and the second set with the second population's, if it is the
 *  larger one), then pairs the individuals by position: for
 *  \f$i = 0, \ldots, \max(n_0, n_1) - 1\f$, individual \f$i \bmod n_0\f$ of
 *  set 0 plays individual \f$i \bmod n_1\f$ of set 1. Each individual gets the
 *  score of its first game; an individual of the smaller set may play again
 *  to give the other set's individuals an opponent, and those later scores are
 *  discarded. With the default equal sizes, each individual plays exactly one
 *  game per generation. The shuffle reorders the set, a copy of the handles,
 *  not the deme.
 *
 *  \par Allocator
 *  The constructor needs the set ID, so the default Beagle::AllocatorT, which
 *  calls a constructor without arguments, does not fit. IPDEvalOp::Alloc
 *  stores the ID and passes it to every operator it allocates. The program
 *  registers one such allocator per System (Beagle::System::setEvaluationOp()),
 *  so the `<IPDEvalOp/>` elements of each configuration file are created with
 *  their population's ID.
 *
 *  \par Threading and life cycle
 *  init() (inherited from Beagle::Coev::EvaluationOp) takes the System's
 *  exchange and checks that the population has one deme. The operator keeps no
 *  state between generations, so a restart from milestones continues as the
 *  uninterrupted run would.
 */
class IPDEvalOp : public Beagle::Coev::EvaluationOp
{

public:

	//! IPDEvalOp allocator type: allocates operators with the set ID given to its constructor (see the class description).
	class Alloc : public Beagle::Coev::EvaluationOp::Alloc
	{
	public:
		/*!
		 *  \brief Constructs an allocator of operators for one population.
		 *  \param inSetID Set ID given to the operators allocated (0 or 1).
		 */
		explicit Alloc(unsigned int inSetID) :
			mSetID(inSetID)
		{ }
		virtual Beagle::Object* allocate() const;
		virtual Beagle::Object* clone(const Beagle::Object& inOriginal) const;
		virtual void            copy(Beagle::Object& outCopy, const Beagle::Object& inOriginal) const;
	protected:
		unsigned int mSetID;   //!< ID of the evaluation sets of the population.
	};
	//! IPDEvalOp handle type.
	typedef Beagle::PointerT<IPDEvalOp, Beagle::Coev::EvaluationOp::Handle>
		Handle;
	//! IPDEvalOp bag type.
	typedef Beagle::ContainerT<IPDEvalOp, Beagle::Coev::EvaluationOp::Bag>
		Bag;

	explicit IPDEvalOp(unsigned int inSetID);

	virtual void evaluateSets(Beagle::Coev::EvaluationOp::EvalSetVector& ioSets);
	virtual void makeSets(Beagle::Individual::Bag& ioIndivBag,
	                      Beagle::Context::Handle  ioContext);

protected:

	unsigned int mSetID;   //!< ID of the evaluation sets of the population (0 or 1).

	void playIPD(const Beagle::Individual& inInd1, const Beagle::Individual& inInd2,
	             unsigned int& outScoreInd1, unsigned int& outScoreInd2) const;
};

#endif // IPDEvalOp_hpp
