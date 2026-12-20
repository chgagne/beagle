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
 *  \file   coev_symbreg/CoSymEvalOp.hpp
 *  \brief  Definition of the class CoSymEvalOp.
 *  \author Jiachuan Wang
 *  \author Christian Gagne
 *
 *  Declares CoSymEvalOp, the evaluation code shared by the two populations of
 *  the co-evolutionary symbolic regression example, and defines the CoSym
 *  group that documents the example as a whole.
 */

/*!
 *  \defgroup CoSym Co-evolutionary Symbolic Regression Example
 *  \brief Co-evolutionary symbolic regression (coev_symbreg): GP expressions against evolving training sets.
 *
 *  Two populations evolve at the same time and are evaluated against each
 *  other (competitive co-evolution, after Panait and Luke, 2003). The first
 *  population holds GP expressions of one variable \e X; the second holds
 *  training sets, each a vector of 20 points \f$x_i \in [-1, 1]\f$ where the
 *  target \f$y = x^4 + x^3 + x^2 + x\f$ is sampled. An expression is good if it
 *  fits the hardest training set found so far; a training set is good if the
 *  best expression fits it badly. The aim is an expression that fits the
 *  target over the whole interval rather than on a fixed sample. The example
 *  shows how to write a co-evolution with the Coev library: one Beagle::System
 *  and one std::thread per population, a shared Beagle::Coev::Exchange, and
 *  evaluation operators that hand their individuals to the exchange in
 *  evaluation sets instead of evaluating them one by one.
 *
 *  \par The two populations
 *  | | Expressions (`symgp-thread.conf`) | Training sets (`trainset-thread.conf`) |
 *  |---|---|---|
 *  | Packages | Beagle::GP::PackageBase, Beagle::Coev::Package | Beagle::FltVec::Package (20 values), Beagle::Coev::Package |
 *  | Genotype | GP tree over `+`, `-`, `*`, protected `/`, \e X and ephemeral constants (Beagle::GP::EphemeralDouble) | Beagle::FltVec::FloatVector of 20 values in [-1, 1] |
 *  | Evaluation operator | SymGPEvalOp | TrainSetEvalOp |
 *  | Fitness | RMS error on the best training set of the previous generation, Beagle::EC::FitnessSimpleMin (minimized) | RMS error of the best expression of the previous generation, Beagle::EC::FitnessSimple (maximized) |
 *  | Size, seed | 500 individuals, `ec.rand.seed` 1 | 128 individuals, `ec.rand.seed` 2 |
 *  | Variation | GP crossover, standard, shrink, swap and subtree swap mutations | uniform crossover, Gaussian mutation |
 *  Both use tournament selection, run Coev-TermBroadcastOp after their
 *  termination check, and write their own milestones and log
 *  (`symgp-thread`, `trainset-thread`).
 *
 *  \par Fitness
 *  For an expression \e g and a training set \f$(x_1, \ldots, x_{20})\f$, each
 *  \f$x_i\f$ clamped to [-1, 1]:
 *  \f[ \mathrm{RMS} = \sqrt{\frac{1}{20} \sum_{i=1}^{20}
 *       \bigl(y(x_i) - g(x_i)\bigr)^2}, \qquad y(x) = x^4 + x^3 + x^2 + x \f]
 *
 *  \par Evaluation protocol
 *  At each generation, each population evaluates its whole deme (not only
 *  the new individuals) in two evaluation sets given to the shared
 *  Beagle::Coev::Exchange, whose trigger is 4:
 *  | ID | Set | Added by | Blocking |
 *  |---|---|---|---|
 *  | 0 | the expressions of the deme | SymGPEvalOp | no |
 *  | 1 | the best expression of the previous generation | SymGPEvalOp | yes |
 *  | 2 | the training sets of the deme | TrainSetEvalOp | yes |
 *  | 3 | the best training set of the previous generation | TrainSetEvalOp | no |
 *  The population that adds the fourth set runs CoSymEvalOp::evaluateSets(),
 *  in its own thread, with the four sets sorted by ID: set 0 against set 3,
 *  set 2 against set 1. The other population waits in its blocking addSet()
 *  meanwhile, so neither touches its deme during the evaluation. Each
 *  population then copies the best individual of its newly evaluated deme for
 *  the next generation. At generation 0 there is no previous best yet: each
 *  population offers a copy of a random individual of its deme.
 *
 *  \par How the program is built
 *  The main routine (CoevSymbregMain.cpp) creates one Coev::Exchange, then
 *  starts one thread per population. Each thread builds its System, adds the
 *  exchange to it as a component, gives `-OBconf=<its file>` followed by the
 *  command-line arguments to its Beagle::Evolver, and evolves its own
 *  Beagle::Vivarium. Coev-TermBroadcastOp makes the populations stop at the
 *  same generation. The command line and the restart options are described in
 *  the main routine and the ReadMe.
 *
 *  \par Reference
 *  Liviu Panait and Sean Luke, "Methods for Evolving Robust Programs",
 *  Proceedings of the Genetic and Evolutionary Computation Conference
 *  (GECCO-2003), LNCS 2724, pages 1740-1751, Springer, 2003.
 */

#ifndef CoSymEvalOp_hpp
#define CoSymEvalOp_hpp

#include "Beagle/Coev.hpp"
#include "Beagle/FltVec.hpp"
#include <vector>

/*!
 *  \class CoSymEvalOp CoSymEvalOp.hpp "CoSymEvalOp.hpp"
 *  \brief Base of the two evaluation operators of coev_symbreg: evaluates the four sets of a round.
 *  \ingroup CoSym
 *
 *  A co-evolutionary evaluation operator splits the work in two methods of
 *  Beagle::Coev::EvaluationOp: makeSets(), which each population calls on its
 *  own deme to hand evaluation sets to the exchange, and evaluateSets(), which
 *  the exchange calls once it holds the sets of every population. CoSymEvalOp
 *  implements evaluateSets() once for both populations (the population that
 *  completes the round may be either one); SymGPEvalOp and TrainSetEvalOp
 *  implement makeSets(). It derives from Beagle::Coev::GPEvaluationOp, which
 *  adds setValue() to set the GP variable \e X. The sets and their IDs are
 *  described in the CoSym group.
 *
 *  \par Threading and life cycle
 *  init() (inherited) takes the System's Coev::Exchange and checks that the
 *  population has one deme. evaluateSets() runs in the thread of the
 *  population that added the last set, with the exchange locked; it uses the
 *  context of each set, so an expression is always run with the GP
 *  population's context and System, whichever thread runs it. Under OpenMP it
 *  evaluates each set in parallel with evaluateSetParallel(), on copies of
 *  that context, one per thread, while the other population waits.
 */
class CoSymEvalOp : public Beagle::Coev::GPEvaluationOp
{

public:

	//! CoSymEvalOp allocator type.
	typedef Beagle::AbstractAllocT<CoSymEvalOp, Beagle::Coev::GPEvaluationOp::Alloc>
		Alloc;
	//! CoSymEvalOp handle type.
	typedef Beagle::PointerT<CoSymEvalOp, Beagle::Coev::GPEvaluationOp::Handle>
		Handle;
	//! CoSymEvalOp bag type.
	typedef Beagle::ContainerT<CoSymEvalOp, Beagle::Coev::GPEvaluationOp::Bag>
		Bag;

	explicit CoSymEvalOp(std::string inName = "CoSymEvalOp");

	virtual void evaluateSets(Beagle::Coev::GPEvaluationOp::EvalSetVector& ioSets);
	/*!
	 *  \brief Hands the population's individuals to the exchange; implemented by SymGPEvalOp and TrainSetEvalOp.
	 *  \param ioIndivBag Individuals to evaluate.
	 *  \param ioContext Context of the population.
	 */
	virtual void makeSets(Beagle::Individual::Bag& ioIndivBag, Beagle::Context::Handle ioContext) = 0;

protected:

	double evaluateRMS(Beagle::FltVec::FloatVector& inTrainSet,
	                   Beagle::GP::Individual&      inExpression,
	                   Beagle::GP::Context&         ioContext) const;
};

#endif // CoSymEvalOp_hpp
