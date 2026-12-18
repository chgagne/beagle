/*
 *  Multiobjective 0/1 Knapsack (knapsack):
 *  Copyright (C) 2003-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   knapsack/KnapsackEvalOp.hpp
 *  \brief  Definition of the class KnapsackEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares KnapsackEvalOp, the evaluation operator of the multiobjective
 *  knapsack example, and defines the Knapsack group that documents the example
 *  as a whole.
 */

/*!
 *  \defgroup Knapsack Multiobjective 0/1 Knapsack Example
 *  \brief Multiobjective 0/1 knapsack (knapsack): a multiobjective GA on bit strings.
 *
 *  Each of 24 objects has a value and a weight; a solution is a subset of the
 *  objects. The two objectives conflict: a large total value and a small total
 *  weight. There is no capacity constraint, so no single best subset exists:
 *  the run looks for the Pareto front, the subsets that no other subset beats
 *  on both objectives at once. The example shows how a GA program becomes
 *  multiobjective: add Beagle::EMO::PackageMultiObj, return a
 *  Beagle::EMO::FitnessMultiObj from the evaluation operator, and use a
 *  multiobjective replacement strategy (NSGA-II or NPGA2) in the configuration.
 *
 *  \par Representation
 *  One Beagle::BitStr::BitString per individual, one bit per object: bit \e i
 *  set means that object \e i is in the knapsack.
 *
 *  \par Objects
 *  The values and weights are the register entries `ks.object.values` and
 *  `ks.object.weights` (Beagle::Vector, written as numbers separated by `;`).
 *  If both are empty, KnapsackEvalOp::init() draws 24 values and 24 weights
 *  uniformly between 1 and 10 from the System's randomizer, so they depend on
 *  `ec.rand.seed`, and stores them in those entries: they are then written in
 *  milestones, and a restart reuses them. The program logs both vectors and
 *  their sums at startup.
 *
 *  \par Fitness
 *  A Beagle::EMO::FitnessMultiObj with two objectives, both maximized:
 *  \f[ f_0 = \sum_{i : b_i = 1} v_i, \qquad
 *      f_1 = \sum_{i} w_i - \sum_{i : b_i = 1} w_i \f]
 *  that is, the total value of the objects taken, and the total weight of the
 *  objects left out (maximizing it minimizes the weight carried).
 *
 *  \par How the program is built
 *  The main routine (KnapsackMain.cpp) adds Beagle::BitStr::Package (strings
 *  of 24 bits) and Beagle::EMO::PackageMultiObj, which sets the multiobjective
 *  concepts: the fitness type, a Pareto front hall-of-fame, the multiobjective
 *  statistics and the default algorithm (`AlgoNSGA2`). It registers
 *  KnapsackEvalOp as the evaluation operator and runs a Beagle::Evolver.
 *
 *  \par Configuration
 *  | File | Main loop |
 *  |---|---|
 *  | `beagle.conf`, `knapsack-nsga2.conf` | Beagle::EMO::NSGA2Op with a breeder tree: one-point crossover (`bitstr.cx1p.prob` 0.6) or bit-flip mutation (`bitstr.mutflip.indpb` 0.4, `bitstr.mutflip.bitpb` 0.025) of parents drawn by Beagle::EC::SelectRandomOp, each offspring evaluated as it is bred. |
 *  | `knapsack-nsga2-non-breeder.conf` | The same in three steps: Beagle::EC::OversizeOp doubles the deme (`ec.oversize.ratio` 2) with the same variations, KnapsackEvalOp evaluates the new individuals, and an empty NSGA2Op cuts the deme back to `ec.pop.size`. |
 *  | `knapsack-npga2.conf` | Beagle::EMO::NPGA2Op as the selection step (`ec.npga2.tournsize` 4, `ec.npga2.nicheradius` 5), followed by crossover, mutation and evaluation as standard operators. |
 *  The NSGA-II parents are drawn uniformly at random, not by the binary
 *  tournament on rank and crowding distance of Deb et al. (2002): the selection
 *  pressure comes only from the elitist replacement of NSGA2Op. NPGA2Op tests
 *  domination only among the members of each tournament. Every file runs
 *  `ec.term.maxgen` generations (50 by default) and sets `ec.hof.vivasize` to
 *  1 and `ec.hof.demesize` to 0. NSGA2Op and NPGA2Op log a warning, at
 *  initialization, for each nonzero hall-of-fame size, so every file logs it
 *  once for `ec.hof.vivasize`: a hall-of-fame is not meaningful in a
 *  multiobjective run.
 */

#ifndef KnapsackEvalOp_hpp
#define KnapsackEvalOp_hpp

#include "Beagle/EC.hpp"

#include <vector>


/*!
 *  \class KnapsackEvalOp KnapsackEvalOp.hpp "KnapsackEvalOp.hpp"
 *  \brief Evaluation operator of the knapsack example: total value taken and weight left out.
 *  \ingroup Knapsack
 *
 *  Derives from Beagle::EvaluationOp and, unlike the simplest evaluation
 *  operators, has parameters and an initialization step: the problem instance
 *  (object values and weights) lives in the register, so that it can be given
 *  in a configuration file or on the command line, or drawn at random and then
 *  kept in milestones. See the Knapsack group for the objectives.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ks.object.values` | Vector | empty | Value of each object; drawn by init() if both vectors are empty. |
 *  | `ks.object.weights` | Vector | empty | Weight of each object; must have as many entries as the values. |
 *  The operator also takes `bitstr.init.numberbits` (UInt), registered here or
 *  by the bit string initialization operator, whichever comes first; its
 *  default is the string length given to Beagle::BitStr::Package (24 in this
 *  program), or 0 without that package. init() sets it to the number of
 *  objects, overriding any value from a configuration file or the command
 *  line, so that the initialization builds strings of the right length. The parameters of
 *  Beagle::EvaluationOp (halls-of-fame sizes) are also registered.
 *
 *  \par Threading and life cycle
 *  registerParams() runs when the evolver is initialized, then the
 *  configuration file and the command line set the register, then init()
 *  completes the instance. After init() the operator only reads its members, so
 *  evaluations can run in parallel.
 */
class KnapsackEvalOp : public Beagle::EvaluationOp
{

public:

	//! KnapsackEvalOp allocator type.
	typedef Beagle::AllocatorT<KnapsackEvalOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! KnapsackEvalOp handle type.
	typedef Beagle::PointerT<KnapsackEvalOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! KnapsackEvalOp bag type.
	typedef Beagle::ContainerT<KnapsackEvalOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit KnapsackEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	                                         Beagle::Context&    ioContext);
	virtual void                    registerParams(Beagle::System& ioSystem);
	virtual void                    init(Beagle::System& ioSystem);

protected:
	Beagle::Vector::Handle mObjectValues;    //!< Object values, the register entry `ks.object.values`.
	Beagle::Vector::Handle mObjectWeights;   //!< Object weights, the register entry `ks.object.weights`.
	Beagle::UInt::Handle   mIntVectorSize;   //!< Length of the initialized bit strings, the register entry `bitstr.init.numberbits`.
	float                  mSumWeight;       //!< Total weight of all the objects, computed by init().
};

#endif // KnapsackEvalOp_hpp
