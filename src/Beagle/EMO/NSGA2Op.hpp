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
 *  \file   Beagle/EMO/NSGA2Op.hpp
 *  \brief  Definition of the class NSGA2Op.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EMO::NSGA2Op, the NSGA-II replacement strategy.
 */


#ifndef Beagle_EMO_NSGA2Op_hpp
#define Beagle_EMO_NSGA2Op_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/ReplacementStrategyOp.hpp"
#include "Beagle/Core/Fitness.hpp"


namespace Beagle
{
namespace EMO
{

/*!
 *  \class NSGA2Op Beagle/EMO/NSGA2Op.hpp "Beagle/EMO/NSGA2Op.hpp"
 *  \brief NSGA-II elitist replacement: non-dominated sorting of parents and
 *    offspring, crowding distance on the last front.
 *  \ingroup MultiObj
 *  \ingroup Op
 *
 *  NSGA2Op implements the survivor selection of NSGA-II (Deb, Pratap, Agarwal and
 *  Meyarivan, 2002). It keeps the individuals of the best Pareto fronts and, among
 *  the individuals of the last front that fits only in part, those in the least
 *  crowded regions of objective space. It needs a fitness that implements
 *  Beagle::Fitness::isDominated(), Beagle::Fitness::getNumberOfObjectives() and
 *  Beagle::Fitness::getObjective(), such as Beagle::EMO::FitnessMultiObj.
 *
 *  The operator works in one of two modes, chosen at each call of operate():
 *  - **Replacement strategy** (it has a breeder tree, as in
 *    Beagle::EMO::AlgoNSGA2 or `knapsack-nsga2.conf`): it breeds the offspring
 *    itself and keeps as many individuals as the deme had.
 *  - **Standard operator** (no breeder tree, as in
 *    `knapsack-nsga2-non-breeder.conf`, where a Beagle::EC::OversizeOp before it
 *    adds the offspring to the deme): it cuts the deme down to the size given by
 *    `ec.pop.size`.
 *
 *  \par Algorithm (replacement strategy)
 *  For a deme of \f$\mu\f$ individuals and the ratio \f$r\f$ (`ec.mulambda.ratio`):
 *  -# Breed \f$\lambda = \lceil r \mu \rceil\f$ offspring. For each one, a branch
 *     of the breeder tree is drawn with probability proportional to its breeding
 *     probability, and its breed() is called on the current deme, which is the
 *     pool its selection operators draw the parents from.
 *  -# Form the pool \f$R\f$ of the \f$\mu\f$ parents (the deme's individuals
 *     themselves, not copies) followed by the \f$\lambda\f$ offspring.
 *  -# Sort \f$R\f$ into Pareto fronts \f$F_1, F_2, \ldots, F_k\f$ by fast
 *     non-dominated sorting (see below), stopping as soon as the fronts found
 *     hold at least \f$\mu\f$ individuals.
 *  -# Put the individuals of \f$F_1, \ldots, F_{k-1}\f$ in the deme, front by
 *     front, in their order in the front.
 *  -# Fill the remaining \f$\mu - \sum_{i<k} |F_i|\f$ places with the individuals
 *     of \f$F_k\f$ of largest crowding distance (see below).
 *
 *  The deme keeps its size \f$\mu\f$. The standard-operator mode skips steps 1
 *  and 2: \f$R\f$ is the deme as it is, and \f$\mu\f$ is the entry of
 *  `ec.pop.size` for the deme; the deme is then resized to \f$\mu\f$.
 *
 *  \par Fast non-dominated sorting
 *  Each pair of individuals of \f$R\f$ is compared once. For each individual
 *  \f$p\f$ the sort records \f$S_p\f$, the individuals \f$p\f$ dominates, and
 *  \f$n_p\f$, the number of individuals that dominate \f$p\f$. The first front is
 *  the individuals with \f$n_p = 0\f$. Each next front is built from the previous
 *  one: for each \f$p\f$ of the previous front and each \f$q \in S_p\f$,
 *  \f$n_q\f$ is decremented, and \f$q\f$ joins the new front when it reaches 0.
 *  The cost is \f$O(m N^2)\f$ for \f$N = |R|\f$ individuals and \f$m\f$ objectives.
 *  A front lists its individuals in increasing order of their index in \f$R\f$
 *  for the first front, and in order of discovery for the others.
 *
 *  Since 4.1.0, when \f$m = 2\f$ and every fitness of \f$R\f$ is exactly a
 *  Beagle::EMO::FitnessMultiObj, or every one exactly a
 *  Beagle::EMO::FitnessMultiObjMin, all valid and without NaN, the fronts are
 *  found in \f$O(N \log N)\f$ instead (ENS-BS, Zhang, Tian, Cheng and Jin,
 *  2015): the individuals are visited in decreasing lexicographic order of
 *  their objectives (for maximization; FitnessMultiObjMin objectives are
 *  negated), and each one joins, by binary search, the first front whose last
 *  member visited does not dominate it. The fronts are the same as above, and
 *  the sort stops at the same front; **every front lists its individuals in
 *  increasing index**, so for the fronts after the first, the order differs
 *  from that of 4.0.0, which changes the positions of the survivors in the
 *  deme and the crowding tie-break between equal distances (a seeded run gives
 *  other results than with 4.0.0). Any other pool (more objectives, a
 *  subclass, an invalid fitness, a NaN objective, fitnesses of different
 *  types or sizes) is sorted as above, in the order of 4.0.0.
 *
 *  \par Crowding distance
 *  The crowding distance of an individual of the last front \f$F_k\f$ estimates
 *  the size of the empty region around it. For each objective \f$j\f$ the front
 *  is sorted by increasing value \f$f_j\f$; the first and last individuals get an
 *  infinite distance (`DBL_MAX`), and each other individual \f$i\f$, between its
 *  neighbours \f$i-1\f$ and \f$i+1\f$ in that order, gains
 *  \f[ \frac{f_j(i+1) - f_j(i-1)}{f_j^{\max} - f_j^{\min}}, \f]
 *  where \f$f_j^{\max}\f$ and \f$f_j^{\min}\f$ are the extreme values of the front
 *  (since 4.0; earlier versions did not divide). An objective with a zero range
 *  adds nothing, but its two end individuals still get an infinite distance. An
 *  individual whose distance is already infinite stays so. The front is then
 *  ordered by decreasing distance; equal distances are ordered by decreasing
 *  index in the front. The sort by objective is `std::sort`, which is not
 *  stable: when several individuals share the extreme value of an objective,
 *  which of them gets the infinite distance depends on the standard library, so
 *  a seeded run can differ between libstdc++ and libc++. Since 4.1.0, an
 *  individual with a NaN objective is left out of the crowding computation and
 *  placed after the other individuals of the front (it was undefined behaviour
 *  of `std::sort` before).
 *
 *  \par Departures from NSGA-II
 *  - Deb et al. choose the parents by binary tournament on (front rank, crowding
 *    distance). NSGA2Op leaves parent selection to the selection operators of its
 *    breeder tree, which have no access to rank or crowding distance;
 *    Beagle::EMO::AlgoNSGA2 and the knapsack configurations use
 *    Beagle::EC::SelectRandomOp, so the parents are drawn uniformly. This was
 *    kept as is in 4.0.
 *  - The number of offspring is \f$\lceil r \mu \rceil\f$ rather than \f$\mu\f$;
 *    the default \f$r = 1\f$ gives the reference.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.mulambda.ratio` | Float | 1.0 | Ratio \f$r\f$ of offspring to parents; used as a replacement strategy only. The key is the constructor's argument or the XML attribute `ratio_name`, and is shared with the other operators that use it (Beagle::EC::MuCommaLambdaOp, Beagle::EC::MuPlusLambdaOp), which register it with a default of 7.0: the default of whichever operator registers the key first applies. |
 *  | `ec.pop.size` | UIntArray | 100 | Size of each deme; used as a standard operator only, as the number of individuals kept. |
 *  The operators of the breeder tree register their own parameters.
 *
 *  \par XML
 *  The element has the operator's name, an attribute `ratio_name` (optional on
 *  reading, always written; default `ec.mulambda.ratio`) and, for the
 *  replacement-strategy mode, the branches of its breeder tree as children. The
 *  first element below is a replacement strategy, the second a standard operator:
 *  \code{.xml}
 *  <NSGA2Op>
 *    <KnapsackEvalOp>
 *      <BitStr-CrossoverOnePointOp><SelectRandomOp/><SelectRandomOp/></BitStr-CrossoverOnePointOp>
 *    </KnapsackEvalOp>
 *    <KnapsackEvalOp>
 *      <BitStr-MutationFlipBitOp><SelectRandomOp/></BitStr-MutationFlipBitOp>
 *    </KnapsackEvalOp>
 *  </NSGA2Op>
 *  <NSGA2Op/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() and init() run once per System, before the evolution; init()
 *  logs a warning if `ec.hof.vivasize` or `ec.hof.demesize` is greater than 0,
 *  unless the `HallOfFame` concept is Beagle::EMO::ParetoFrontHOF (the EMO
 *  package's default), which holds the Pareto front (before 4.0.0 it warned
 *  then too). operate() runs once per deme and generation, on one thread; since
 *  4.1.0, in an OpenMP build, the offspring may be bred in parallel (Beagle::ReplacementStrategyOp::breedOffspring()).
 *  The crowding loops of this class have no OpenMP parallel region.
 *  Since 4.1.0, in an OpenMP build, the dominance tests of sortFastND() run in a
 *  parallel loop, with three threads or more, for pools of 512 individuals or
 *  more whose fitnesses are exactly Beagle::EMO::FitnessMultiObj or
 *  Beagle::EMO::FitnessMultiObjMin with one objective or three or more (two-objective
 *  pools take the serial \f$O(N \log N)\f$ sort); the fronts do not depend on
 *  the number of threads. The operator
 *  keeps no state between generations, so a restart from a milestone continues
 *  the run.
 *
 *  \sa Beagle::EMO::AlgoNSGA2, Beagle::EMO::NPGA2Op, Beagle::ReplacementStrategyOp,
 *      Beagle::EC::OversizeOp, Beagle::EMO::FitnessMultiObj
 */
class NSGA2Op : public ReplacementStrategyOp
{

public:

	//! NSGA2Op allocator type.
	typedef AllocatorT<NSGA2Op, ReplacementStrategyOp::Alloc>
		Alloc;
	//! NSGA2Op handle type.
	typedef PointerT<NSGA2Op, ReplacementStrategyOp::Handle>
		Handle;
	//! NSGA2Op bag type.
	typedef ContainerT<NSGA2Op, ReplacementStrategyOp::Bag>
		Bag;

	NSGA2Op(std::string inLMRatioName = "ec.mulambda.ratio",
	        std::string inName = "NSGA2Op");
	//! Destructor.
	virtual ~NSGA2Op()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void operate(Deme& ioDeme, Context& ioContext);
	virtual void init(System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	//! Pareto fronts: for each front, from the first, the indices of its individuals in the sorted pool.
	typedef std::vector<std::vector<unsigned int>>
		Fronts;
	//! Crowding distances: pairs (distance, index of the individual in the front).
	typedef std::vector<std::pair<double, unsigned int>>
		Distances;

	void applyAsReplacementStrategy(Deme& ioDeme, Context& ioContext);
	void applyAsStandardOperator(Deme& ioDeme, Context& ioContext);
	void evalCrowdingDistance(Distances& outDistances, const Individual::Bag& inIndividualPool) const;
	void sortFastND(Fronts& outParetoFronts, unsigned int inSortStop,
	                const Individual::Bag& inIndividualPool, Context& ioContext) const;

	UIntArray::Handle mPopSize;      //!< Deme sizes (`ec.pop.size`), used as a standard operator.
	Float::Handle     mLMRatio;      //!< Ratio of offspring to parents, used as a replacement strategy.
	std::string       mLMRatioName;  //!< Register key of the ratio (`ec.mulambda.ratio` by default).
};

}
}

#endif // Beagle_EMO_NSGA2Op_hpp
