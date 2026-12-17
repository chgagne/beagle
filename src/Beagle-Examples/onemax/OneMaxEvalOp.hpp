/*
 *  OneMax (onemax):
 *  Simple GA example with Open BEAGLE
 *
 *  Copyright (C) 2003-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle-Examples/onemax/OneMaxEvalOp.hpp
 *  \brief  Definition of the class OneMaxEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares OneMaxEvalOp, the fitness function of the onemax example (also used
 *  by onemax_api), and holds the description of the example (group OneMax).
 */

/*!
 *  \defgroup OneMax OneMax (onemax)
 *  \brief A minimal Open BEAGLE program: a bit-string GA that maximizes the
 *    number of ones.
 *
 *  OneMax is the usual first example: the problem is trivial, so the example
 *  shows only what every program needs, an evaluation operator and a main
 *  routine that installs a package. The algorithm comes from a configuration
 *  file. The onemax_api example (group OneMaxApi) builds the same run in code.
 *
 *  \par Objective
 *  Find a bit string filled with ones.
 *
 *  \par Representation
 *  An individual holds one Beagle::BitStr::BitString of \e N = 50 bits, the
 *  size given to the package in OneMaxMain.cpp (`bitstr.init.numberbits`).
 *
 *  \par Fitness
 *  The number of ones, in a Beagle::EC::FitnessSimple (maximized). The optimum
 *  is \e N = 50.
 *
 *  \par How the program is built
 *  OneMaxMain.cpp adds Beagle::BitStr::Package(50) to a Beagle::System, which
 *  brings the bit string genotype, its operators (`BitStr-InitUniformOp`,
 *  `BitStr-CrossoverOnePointOp`, `BitStr-MutationFlipBitOp`, ...) and the EC
 *  package it depends on, then registers OneMaxEvalOp under the name
 *  `OneMaxEvalOp` with Beagle::System::setEvaluationOp(). Without a configuration
 *  file, the run uses the default algorithm of the EC package,
 *  Beagle::EC::AlgoSequential, with the package's default operators (uniform
 *  crossover, bit-flip mutation, tournament selection) and stops after
 *  `ec.term.maxgen` generations.
 *
 *  \par Configuration files
 *  | File | Algorithm |
 *  |---|---|
 *  | `onemax-generational.conf` | Generational GA (`GenerationalOp`): each new individual comes from one-point crossover, bit-flip mutation or reproduction of tournament-selected parents. |
 *  | `onemax-steadystate.conf` | The same breeder tree under `SteadyStateOp`. |
 *  Both set `ec.repro.prob` 0.6, `bitstr.cx1p.prob` 0.3,
 *  `bitstr.mutflip.indpb` 0.1 and `bitstr.mutflip.bitpb` 0.1, and stop at a
 *  fitness of 50 (`TermMaxFitnessOp`) or after `ec.term.maxgen` generations.
 */

#ifndef OneMaxEvalOp_hpp
#define OneMaxEvalOp_hpp

#include "Beagle/EC.hpp"
#include <vector>


/*!
 *  \class OneMaxEvalOp OneMaxEvalOp.hpp "OneMaxEvalOp.hpp"
 *  \brief Evaluation operator of the OneMax problem: counts the ones of a bit
 *    string.
 *  \ingroup OneMax
 *
 *  A problem-specific operator only implements evaluate(): it reads the
 *  individual's genotype and returns a new fitness object. The base class,
 *  Beagle::EvaluationOp, decides which individuals need an evaluation, counts
 *  the evaluations and updates the halls-of-fame, and lets the operator act
 *  either on the whole deme or as a breeder (as in the `GenerationalOp` breeder
 *  trees of the configuration files).
 *
 *  \par Threading and life cycle
 *  The operator has no state of its own, so evaluate() may run in several
 *  OpenMP threads at once.
 */
class OneMaxEvalOp : public Beagle::EvaluationOp
{

public:

	//! OneMaxEvalOp allocator type.
	typedef Beagle::AllocatorT<OneMaxEvalOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! OneMaxEvalOp handle type.
	typedef Beagle::PointerT<OneMaxEvalOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! OneMaxEvalOp bag type.
	typedef Beagle::ContainerT<OneMaxEvalOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit OneMaxEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	                                         Beagle::Context&    ioContext);
};

#endif // OneMaxEvalOp_hpp
