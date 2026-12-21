/*
 *  Symbolic regression (symbreg):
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
 *  \file   Beagle-Examples/symbreg/SymbRegEvalOp.hpp
 *  \brief  Definition of the class SymbRegEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares SymbRegEvalOp, the fitness function of the symbreg example, and holds
 *  the description of the example (group SymbReg).
 */

/*!
 *  \defgroup SymbReg Symbolic regression (symbreg)
 *  \brief Tree-based GP on real numbers: find an expression that fits 20 samples
 *    of a quartic polynomial.
 *
 *  The classic first GP problem. Besides the primitive set and the evaluation
 *  operator, the example shows how to keep the problem's data in a system
 *  component (Beagle::DataSetRegression), so that the data are written into each
 *  milestone and a restarted run evaluates the same samples. Its configuration
 *  files cover most of the GP features of the library: generational,
 *  steady-state and hill-climbing algorithms, ADFs, module acquisition and
 *  hierarchical fair competition.
 *
 *  \par Objective
 *  Find an expression of one variable \f$x\f$ that fits 20 samples
 *  \f$(x_i, y_i)\f$ of the quartic polynomial \f$y = x^4 + x^3 + x^2 + x\f$,
 *  with the \f$x_i\f$ drawn uniformly in \f$[-1,1)\f$.
 *
 *  \par Terminal set
 *  - X, the independent variable (Double token).
 *  - Ephemeral constants drawn uniformly in \f$[-1,1)\f$ (Beagle::GP::EphemeralDouble,
 *    named `E`).
 *
 *  \par Function set
 *  - ADD, SUB, MUL (Beagle::GP::Add, Beagle::GP::Subtract, Beagle::GP::Multiply);
 *  - DIV, the protected division (Beagle::GP::Divide);
 *  - SIN, COS, EXP (Beagle::GP::Sin, Beagle::GP::Cos, Beagle::GP::Exp);
 *  - LOG, the protected logarithm (Beagle::GP::Log).
 *
 *  \par Fitness cases
 *  The 20 samples, drawn once per run (see SymbRegEvalOp::init()).
 *
 *  \par Fitness
 *  \f$1 / (1 + \mathrm{RMSE})\f$, where RMSE is the root mean square error on the
 *  samples, in a Beagle::EC::FitnessSimple (maximized; 1 only for an exact fit).
 *
 *  \par Stopping criteria
 *  When the evolution reaches the maximum number of generations, or when an
 *  individual fits the samples exactly (`TermMaxFitnessOp` with a fitness of 1);
 *  the hill-climbing configuration stops after 25000 evaluations instead.
 *
 *  \par How the program is built
 *  SymbRegMain.cpp builds a Beagle::GP::PrimitiveSet of the primitives above,
 *  adds Beagle::GP::PackageBase with it and Beagle::STGP::PackageConstrained, adds
 *  an empty Beagle::DataSetRegression component (named `DataSetRegression`) and
 *  registers SymbRegEvalOp under the name `SymbRegEvalOp`. The example directory
 *  has no `beagle.conf`: without `-OBconf`, the run uses the default algorithm,
 *  Beagle::EC::AlgoSequential, with the constrained GP operators (the concepts set
 *  by the STGP package, added last).
 *
 *  \par Batch evaluation: symbreg-batch
 *  The program symbreg-batch (\ref SymbRegBatch) is the same example on
 *  Beagle::GP::BatchDouble values: each tree runs once per chunk of 32 samples
 *  instead of once per sample. It takes every configuration file below.
 *
 *  \par Configuration files
 *  | File | Algorithm |
 *  |---|---|
 *  | `symbreg-generational.conf` | Generational GP (`GenerationalOp`): crossover, standard, shrink or swap mutation, or reproduction. |
 *  | `symbreg-steadystate.conf` | The same breeder tree under `SteadyStateOp`. |
 *  | `symbreg-hillclimbing.conf` | Hill climbing: one individual, the best of a random population enlarged by `OversizeOp` (`ec.oversize.ratio` 100) and cut back by `DecimateOp`; each generation, 10 mutants of it (insert, swap or shrink mutation), the best of which replaces it (`MuCommaLambdaOp`); 25000 evaluations. |
 *  | `symbreg-hfc.conf` | Five demes of 100 under hierarchical fair competition (`HierarchicalFairCompetitionOp`): good individuals move up to the next deme, and demes left short are refilled with new random individuals. |
 *  | `symbreg-adfs.conf` | 1 to 4 trees per individual with ADFs (`ADF`, `ARG`), constrained operators. Its own primitive set has ADD, SUB, MUL, DIV and X, without SIN, COS, EXP, LOG or ephemeral constants. |
 *  | `symbreg-ema.conf` | One tree with module acquisition (`GP-ModuleExpandOp`, `GP-ModuleCompressOp`, the `MODULE` primitive), constrained operators, and the reduced primitive set of `symbreg-adfs.conf`. |
 *
 *  \par Reference
 *  John R. Koza, "Genetic Programming: On the Programming of Computers by Means
 *  of Natural Selection", MIT Press, 1992, pages 162-169.
 */

#ifndef SymbRegEvalOp_hpp
#define SymbRegEvalOp_hpp

#include "Beagle/GP.hpp"
#include <string>
#include <vector>


/*!
 *  \class SymbRegEvalOp SymbRegEvalOp.hpp "SymbRegEvalOp.hpp"
 *  \brief Evaluation operator of the symbolic regression: root mean square error of
 *    the expression on the samples, as \f$1/(1+\mathrm{RMSE})\f$.
 *  \ingroup SymbReg
 *
 *  The samples live in the system's Beagle::DataSetRegression component, not in
 *  the operator: init() finds the component, and fills it only if it is empty.
 *  This way the samples are part of the System, written into each milestone, and
 *  a run restarted from a milestone (or given a data set in a configuration file)
 *  keeps the samples it had.
 *
 *  \par Algorithm
 *  For each sample \f$(x_i, y_i)\f$, \f$i = 1, \ldots, n\f$: set the token X to
 *  \f$x_i\f$, run the individual (Beagle::GP::Individual::run()), and accumulate
 *  the squared error \f$(y_i - \hat y_i)^2\f$. The fitness is
 *  \f[ \frac{1}{1 + \sqrt{\frac{1}{n}\sum_{i=1}^{n} (y_i - \hat y_i)^2}}, \f]
 *  between 0 and 1. An infinite result (an EXP overflow, for example) makes the
 *  RMSE infinite and the fitness 0; a NaN result makes the fitness NaN, which
 *  Beagle::EC::FitnessSimple replaces by \c -DBL_MAX, the worst value.
 *
 *  \par Threading and life cycle
 *  init() runs once, when the evolver initializes its operators, after the system
 *  components (and so after the randomizer is seeded from `ec.rand.seed`, which
 *  makes the samples depend on the seed). On a restart, the milestone's
 *  `<System>`, with its data set, is read before init(), which then finds the
 *  component full and keeps it. The samples are only read during evolution, and
 *  the value of X is kept per thread (Beagle::GP::TokenT), so evaluate() may run
 *  in several OpenMP threads at once.
 */
class SymbRegEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! SymbRegEvalOp allocator type.
	typedef Beagle::AllocatorT<SymbRegEvalOp, Beagle::GP::EvaluationOp::Alloc> Alloc;
	//! SymbRegEvalOp handle type.
	typedef Beagle::PointerT<SymbRegEvalOp, Beagle::GP::EvaluationOp::Handle> Handle;
	//! SymbRegEvalOp bag type.
	typedef Beagle::ContainerT<SymbRegEvalOp, Beagle::GP::EvaluationOp::Bag> Bag;

	SymbRegEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);
	virtual void                    init(Beagle::System& ioSystem);

protected:

	Beagle::DataSetRegression::Handle mDataSet;  //!< The system's data set component, found by init().
};

#endif // SymbRegEvalOp_hpp
