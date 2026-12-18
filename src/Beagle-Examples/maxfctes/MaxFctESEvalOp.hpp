/*
 *  Function maximization with Evolution Strategy (maxfctes):
 *  An ES example with Open BEAGLE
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
 *  \file   maxfctes/MaxFctESEvalOp.hpp
 *  \brief  Definition of the class MaxFctESEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares MaxFctESEvalOp, the evaluation operator of the self-adaptive
 *  evolution strategy example, and defines the MaxFctES group that documents
 *  the example as a whole.
 */

/*!
 *  \defgroup MaxFctES Function Maximization with Evolution Strategy Example
 *  \brief Function maximization with a self-adaptive evolution strategy (maxfctes).
 *
 *  The function of the maxfct example, maximized this time by a
 *  self-adaptive evolution strategy (SAES) on real values. Comparing the two
 *  examples shows what changes with the representation: the package
 *  (Beagle::SAES::Package in place of Beagle::BitStr::Package), the genotype
 *  read by the evaluation operator, and the operators named in the
 *  configuration files. The program itself has the same four steps.
 *
 *  \par Objective
 *  Maximize
 *  \f[ f(x) = \frac{161.8}{u_N^2 + \sum_{k=0}^{N-1}(x_k^2 + u_k^2)} \f]
 *  with \f$x = (x_0, x_1, \ldots, x_{N-1})\f$, \f$u_0 = 10\f$,
 *  \f$u_{k+1} = u_k + x_k\f$, \f$x_k \in [-200, 200]\f$ and \f$N = 5\f$.
 *  The denominator is a convex quadratic whose minimum is \f$14400/89\f$, at
 *  \f$x \approx (-6.180, -2.360, -0.899, -0.337, -0.112)\f$, so the maximum of
 *  \f$f\f$ is \f$161.8 \cdot 89 / 14400 \approx 1.0000139\f$. The configurations
 *  stop the run as soon as a fitness of 1 is reached (`ec.term.maxfitness`).
 *
 *  \par Representation
 *  Each individual holds one Beagle::SAES::PairVector of five pairs: the value
 *  \f$x_k\f$ and its own mutation step size \f$\sigma_k\f$, which the SAES
 *  mutation adapts along with the value. The configurations bound the values
 *  to [-200, 200] at initialization and mutation (`saes.value.min`,
 *  `saes.value.max`); the evaluation also clamps each value to that interval
 *  before computing \f$f\f$ (without changing the genotype), which matters when
 *  no configuration file sets the bounds, as their defaults are unbounded.
 *
 *  \par Fitness
 *  \f$f(x_0, \ldots, x_4)\f$ on the clamped values, as a
 *  Beagle::EC::FitnessSimple, to maximize.
 *
 *  \par Configuration
 *  All files use 15 parents (`ec.pop.size`) and a ratio of 7: 105 offspring
 *  with `ec.mulambda.ratio`, and 90 with `ec.oversize.ratio` in
 *  `maxfctes-plus-non-breeder.conf`, since Beagle::EC::OversizeOp grows the
 *  deme to 7 times its size, parents included. They also use an initial step size of 1, a
 *  minimum step size of 0.01, and stop after 50 generations (100 for
 *  recombination) or at fitness 1. They differ by the replacement and
 *  variation:
 *  | File | Main loop |
 *  |---|---|
 *  | `beagle.conf`, `maxfctes-comma.conf` | (\f$\mu\f$,\f$\lambda\f$) with Beagle::EC::MuCommaLambdaOp: each offspring is a mutated copy of a parent drawn at random, evaluated as it is bred (MaxFctESEvalOp as a breeder). Beagle::SAES::Package sets the default of `ec.elite.keepsize` to 0, so no parent survives (a plain comma strategy; 1 before 4.0.0). |
 *  | `maxfctes-plus.conf` | The same with Beagle::EC::MuPlusLambdaOp, (\f$\mu\f$+\f$\lambda\f$). |
 *  | `maxfctes-comma-non-breeder.conf` | (\f$\mu\f$,\f$\lambda\f$) in three steps: a first MuCommaLambdaOp breeds the offspring without evaluating them, MaxFctESEvalOp evaluates them as a standard operator, and a second, empty MuCommaLambdaOp cuts the deme back to `ec.pop.size`. |
 *  | `maxfctes-plus-non-breeder.conf` | (\f$\mu\f$+\f$\lambda\f$) in three steps: Beagle::EC::OversizeOp enlarges the deme to `ec.oversize.ratio` times its size with mutated individuals, MaxFctESEvalOp evaluates them, and an empty MuPlusLambdaOp keeps the `ec.pop.size` best. |
 *  | `maxfctes-qr.conf` | (\f$\mu\f$,\f$\lambda\f$) with the quasi-random initialization and mutation (`SAES-InitializationQROp`, `SAES-MutationQROp`). |
 *  | `maxfctes-recombination.conf` | (\f$\mu\f$,\f$\lambda\f$) where each mutated individual is a recombination of 2 parents (`SAES-RecombinationOp`, `saes.recomb.nbind`). |
 *  `beagle.conf` is read from the working directory without any option. With
 *  no configuration file at all, Beagle::SAES::Package sets the default
 *  algorithm, Beagle::SAES::Algorithm, a (\f$\mu\f$,\f$\lambda\f$) strategy with
 *  the library's default parameters.
 */

#ifndef MaxFctESEvalOp_hpp
#define MaxFctESEvalOp_hpp

#include "Beagle/EC.hpp"
#include <vector>

/*!
 *  \class MaxFctESEvalOp MaxFctESEvalOp.hpp "MaxFctESEvalOp.hpp"
 *  \brief Evaluation operator of the SAES example: computes f on the five values of a pair vector.
 *  \ingroup MaxFctES
 *
 *  Derives directly from Beagle::EvaluationOp and overrides evaluate() only. It
 *  reads the values of the Beagle::SAES::PairVector and ignores the step sizes,
 *  which only the SAES operators use. The operator registers no parameter and
 *  keeps no state, so it can be used as a breeder (inside the
 *  MuCommaLambdaOp of `beagle.conf`) or as a standard operator (in the
 *  non-breeder configurations), and with several threads. The formula is in
 *  the MaxFctES group description.
 */
class MaxFctESEvalOp : public Beagle::EvaluationOp
{

public:

	//! MaxFctESEvalOp allocator type.
	typedef Beagle::AllocatorT<MaxFctESEvalOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! MaxFctESEvalOp handle type.
	typedef Beagle::PointerT<MaxFctESEvalOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! MaxFctESEvalOp bag type.
	typedef Beagle::ContainerT<MaxFctESEvalOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit MaxFctESEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	                                         Beagle::Context&    ioContext);
};

#endif // MaxFctESEvalOp_hpp
