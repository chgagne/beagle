/*
 *  ZeroMin (zeromin):
 *  Minimization GA example with Open BEAGLE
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
 *  \file   Beagle-Examples/zeromin/ZeroMinEvalOp.hpp
 *  \brief  Definition of the class ZeroMinEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares ZeroMinEvalOp, the fitness function of the zeromin example, and
 *  holds the description of the example (group ZeroMin).
 */

/*!
 *  \defgroup ZeroMin ZeroMin (zeromin)
 *  \brief A bit-string GA that minimizes its fitness: OneMax turned around.
 *
 *  ZeroMin is the OneMax example (group OneMax) with the fitness minimized
 *  instead of maximized. It shows the two things a minimization problem
 *  changes: the evaluation operator returns a Beagle::EC::FitnessSimpleMin,
 *  whose comparison is reversed so that selection, elitism and the
 *  halls-of-fame keep the smallest values, and the configuration files stop on
 *  a minimum fitness (`TermMinFitnessOp`) rather than a maximum.
 *
 *  \par Objective
 *  Find a bit string filled with zeros.
 *
 *  \par Representation
 *  An individual holds one Beagle::BitStr::BitString of \e N = 50 bits, the
 *  size given to the package in ZeroMinMain.cpp.
 *
 *  \par Fitness
 *  The number of ones, in a Beagle::EC::FitnessSimpleMin (minimized). The optimum
 *  is 0.
 *
 *  \par How the program is built
 *  As for OneMax: ZeroMinMain.cpp adds Beagle::BitStr::Package(50) and registers
 *  ZeroMinEvalOp under the name `ZeroMinEvalOp`. It also sets the factory
 *  concept `Fitness` to `FitnessSimpleMin`; that concept is the type allocated
 *  when an individual is read from XML (a milestone, for a restart) with a
 *  `<Fitness>` element that has no `type` attribute. Without a configuration
 *  file the run uses Beagle::EC::AlgoSequential and stops after
 *  `ec.term.maxgen` generations.
 *
 *  \par Configuration files
 *  | File | Algorithm |
 *  |---|---|
 *  | `zeromin-generational.conf` | Generational GA (`GenerationalOp`): one-point crossover, bit-flip mutation or reproduction of tournament-selected parents. |
 *  | `zeromin-steadystate.conf` | The same breeder tree under `SteadyStateOp`. |
 *  Both use the parameters of the OneMax files and stop at a fitness of 0
 *  (`TermMinFitnessOp`) or after `ec.term.maxgen` generations.
 */

#ifndef ZeroMinEvalOp_hpp
#define ZeroMinEvalOp_hpp

#include "Beagle/EC.hpp"
#include <vector>


/*!
 *  \class ZeroMinEvalOp ZeroMinEvalOp.hpp "ZeroMinEvalOp.hpp"
 *  \brief Evaluation operator of the ZeroMin problem: counts the ones of a bit
 *    string, as a fitness to minimize.
 *  \ingroup ZeroMin
 *
 *  Same computation as OneMaxEvalOp; the difference is the fitness class,
 *  Beagle::EC::FitnessSimpleMin, which makes every operator that ranks
 *  individuals prefer the smaller counts. The rest of the evaluation protocol
 *  comes from Beagle::EvaluationOp.
 *
 *  \par Threading and life cycle
 *  The operator has no state of its own, so evaluate() may run in several
 *  OpenMP threads at once.
 */
class ZeroMinEvalOp : public Beagle::EvaluationOp
{

public:

	//! ZeroMinEvalOp allocator type.
	typedef Beagle::AllocatorT<ZeroMinEvalOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! ZeroMinEvalOp handle type.
	typedef Beagle::PointerT<ZeroMinEvalOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! ZeroMinEvalOp bag type.
	typedef Beagle::ContainerT<ZeroMinEvalOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit ZeroMinEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	                                         Beagle::Context&    ioContext);
};

#endif // ZeroMinEvalOp_hpp
