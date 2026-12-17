/*
 *  Function maximization with real-valued GA (MaxFctFloat):
 *  A simple real-valued GA example with Open BEAGLE
 *
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle-Examples/maxfctfloat/MaxFctFloatEvalOp.hpp
 *  \brief  Definition of the class MaxFctFloatEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares MaxFctFloatEvalOp, the fitness function of the maxfctfloat example,
 *  and holds the description of the example (group MaxFctFloat).
 */

/*!
 *  \defgroup MaxFctFloat Function maximization with real-valued vectors (maxfctfloat)
 *  \brief Maximizes a 5-variable function with a real-valued GA, a (1+1)-ES or
 *    CMA-ES, chosen by the configuration file.
 *
 *  The example shows how one program, with one evaluation operator, runs
 *  several evolutionary algorithms on vectors of real numbers: the program
 *  installs the packages that provide the representation and the operators, and
 *  the configuration file given with `-OBconf` picks the algorithm.
 *
 *  \par Objective
 *  Find the maximum of the function of \f$N = 5\f$ variables
 *  \f[ f(x) = \frac{161.8}{u_N^2 + \sum_{k=0}^{N-1}(x_k^2 + u_k^2)},
 *      \qquad u_0 = 10, \quad u_{k+1} = u_k + x_k, \f]
 *  with \f$x = (x_0, x_1, \ldots, x_{N-1})\f$ and each \f$x_k\f$ in
 *  \f$[-200,200]\f$. The \f$u_k\f$ are the partial sums of the \f$x_k\f$
 *  started at 10, so the denominator is a sum of squares that is small when
 *  the variables bring \f$u\f$ back towards 0 gradually. The minimum of the
 *  denominator is \f$100\,P_0 \approx 161.798\f$, where \f$P_N = 1\f$ and
 *  \f$P_k = 1 + P_{k+1}/(1 + P_{k+1})\f$ (a discrete Riccati recursion whose limit
 *  is the golden ratio). The maximum of \f$f\f$ is therefore about 1.0000139, at
 *  \f$x \approx (-6.180, -2.360, -0.899, -0.337, -0.112)\f$. A fitness of 1, the
 *  value of `ec.term.maxfitness` in every configuration file, is thus reached
 *  only within about 0.0014 % of the optimum.
 *
 *  \par Representation
 *  An individual holds one Beagle::FltVec::FloatVector of five values, the
 *  \f$x_k\f$ in order. Its size comes from the package constructor
 *  (`fltvec.init.vectorsize`, 5). The search bounds are not part of the
 *  representation: the GA and CMA-ES configuration files bound the values with
 *  `fltvec.float.minvalue` and `fltvec.float.maxvalue` (-200 and 200), and
 *  MaxFctFloatEvalOp clamps each value to \f$[-200,200]\f$ when it computes
 *  \f$f\f$, without changing the individual, so that the (1+1)-ES files, which
 *  set no bounds (only `beagle.conf` does, when it is read), evaluate the same
 *  function.
 *
 *  \par Fitness
 *  \f$f(x_0, \ldots, x_4)\f$ in a Beagle::EC::FitnessSimple (maximized).
 *
 *  \par How the program is built
 *  MaxFctFloatMain.cpp creates a Beagle::System and adds, in this order:
 *  - Beagle::FltVec::Package(5): the float vector genotype, its initialization,
 *    crossover and mutation operators, and the default vector size;
 *  - Beagle::ES::Package: the 1/5th success rule operator
 *    (`ES-AdaptOneFifthRuleOp`) used by the (1+1)-ES files;
 *  - Beagle::CMA::PackageCMAES(5): the CMA-ES operators. Added last, it sets the
 *    factory concepts `Algorithm` (CMA-ES), `InitializationOp`, `MutationOp`
 *    and `TerminationOp`, and the default population (`ec.pop.size` 4,
 *    \f$\mu = \lceil(\lambda - 1)/2\rceil\f$ with
 *    \f$\lambda = 4 + \lfloor 3 \ln 5 \rfloor = 8\f$).
 *
 *  Then Beagle::System::setEvaluationOp() registers MaxFctFloatEvalOp under the
 *  name `MaxFctFloatEvalOp`, the element name the configuration files use, and
 *  Beagle::Evolver::initialize() configures the run. Without any configuration
 *  file the run is CMA-ES. The `beagle.conf` of the example directory, read
 *  automatically when the program starts from that directory, replaces the
 *  operator sets with a GA.
 *
 *  \par Configuration files
 *  | File | Algorithm |
 *  |---|---|
 *  | `beagle.conf` | GA without breeder tree: tournament selection, blend crossover, Gaussian mutation, 100 individuals. |
 *  | `maxfctfloat-generational.conf` | Generational GA with a breeder tree (blend crossover, Gaussian mutation, reproduction). |
 *  | `maxfctfloat-steadystate.conf` | The same breeder tree under `SteadyStateOp`. |
 *  | `maxfctfloat-sbx.conf` | As `beagle.conf`, with SBX crossover. |
 *  | `maxfctfloat-qr.conf` | As `beagle.conf`, with quasi-random initialization and mutation. |
 *  | `maxfctfloat-1+1-es.conf` | (1+1)-ES: `MuPlusLambdaOp` of one parent and one child, Gaussian mutation adapted by the 1/5th rule (`es.adapt.period` 5), 2000 generations. |
 *  | `maxfctfloat-1+1-es-qr.conf` | The same with quasi-random initialization and mutation. |
 *  | `maxfctfloat-cmaes.conf` | CMA-ES, \f$(\mu_W, \lambda)\f$ with 10 parents and `cma.mulambdaratio` 2. |
 *  | `maxfctfloat-cmaes-qr.conf` | The same with a quasi-random CMA mutation. |
 *  | `maxfctfloat-cmaes-non-breeder.conf` | CMA-ES with the evaluation outside the breeder tree. |
 *  Every file stops at a fitness of 1 (`TermMaxFitnessOp`) or at its maximum
 *  number of generations; the CMA-ES files also stop on the criteria of
 *  `CMA-TermCMAOp`. Register entries of `beagle.conf` stay in force under the
 *  other files when it is read: the generational, steady-state, SBX and
 *  quasi-random files set no `ec.pop.size`, so they run 100 individuals from
 *  the example directory and the CMA-ES default (4) elsewhere.
 */

#ifndef MaxFctFloatEvalOp_hpp
#define MaxFctFloatEvalOp_hpp

#include "Beagle/EC.hpp"
#include <vector>


/*!
 *  \class MaxFctFloatEvalOp MaxFctFloatEvalOp.hpp "MaxFctFloatEvalOp.hpp"
 *  \brief Evaluation operator of the maxfctfloat example: computes \f$f(x)\f$ for a
 *    vector of five reals.
 *  \ingroup MaxFctFloat
 *
 *  The minimal evaluation operator: it derives from Beagle::EvaluationOp and
 *  implements only evaluate(), which reads the individual's genotype and returns
 *  a new fitness object. Choosing which individuals to evaluate, counting the
 *  evaluations and updating the halls-of-fame are done by the base class. The
 *  operator works with every algorithm of the example: as a standard operator
 *  in the main-loop set, or as a breeder that evaluates each new individual
 *  (see Beagle::EvaluationOp).
 *
 *  \par Algorithm
 *  For the vector \f$(x_0, \ldots, x_4)\f$, each \f$x_k\f$ is clamped to
 *  \f$[-200,200]\f$, then the loop accumulates \f$x_k^2 + u_k^2\f$ and advances
 *  \f$u_{k+1} = u_k + x_k\f$ from \f$u_0 = 10\f$; the fitness is 161.8 divided by
 *  the sum plus \f$u_5^2\f$ (formula in the group description, MaxFctFloat).
 *
 *  \par Threading and life cycle
 *  The operator has no state of its own, so evaluate() may run in several
 *  OpenMP threads at once.
 */
class MaxFctFloatEvalOp : public Beagle::EvaluationOp
{

public:

	//! MaxFctFloatEvalOp allocator type.
	typedef Beagle::AllocatorT<MaxFctFloatEvalOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! MaxFctFloatEvalOp handle type.
	typedef Beagle::PointerT<MaxFctFloatEvalOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! MaxFctFloatEvalOp bag type.
	typedef Beagle::ContainerT<MaxFctFloatEvalOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit MaxFctFloatEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	                                         Beagle::Context&    ioContext);
};

#endif // MaxFctFloatEvalOp_hpp
