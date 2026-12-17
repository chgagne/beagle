/*
 *  Traveling Salesman Problem (tsp):
 *  Indices integer vector GA example
 *
 *  Copyright (C) 2005-2026 by Christian Gagne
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
 *  \file   Beagle-Examples/tsp/TSPEvalOp.hpp
 *  \brief  Definition of the class TSPEvalOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares TSPEvalOp, the fitness function of the tsp example, and holds the
 *  description of the example (group TSP).
 */

/*!
 *  \defgroup TSP Traveling salesman problem (tsp)
 *  \brief A GA on permutations: integer vectors of town indices, with operators
 *    that keep them permutations.
 *
 *  The example shows a permutation representation and a problem-specific system
 *  component. A tour is a Beagle::IntVec::IntegerVector holding each town index
 *  once; the IntVec library provides an initialization, a crossover and a
 *  mutation that keep that property (`IntVec-InitIndicesOp`,
 *  `IntVec-CrossoverIndicesOp`, `IntVec-MutationShuffleOp`). The distances
 *  between towns are held by TSPDistanceMap, a Beagle::Component that draws a
 *  random map at initialization and is written into each milestone, so that a
 *  restarted run solves the same instance.
 *
 *  \par Objective
 *  Find the shortest closed tour through the 25 towns of a randomly generated
 *  map (`tsp.map.size`).
 *
 *  \par Representation
 *  The last town (index 24) is the fixed start and end of the tour. An
 *  individual holds one integer vector of the 24 other indices, 0 to 23, in the
 *  order they are visited: the vector (3, 0, 2, ...) is the tour
 *  24, 3, 0, 2, ..., 24.
 *
 *  \par Fitness
 *  The length of the tour, in a Beagle::EC::FitnessSimpleMin (minimized).
 *
 *  \par How the program is built
 *  TSPMain.cpp adds to a Beagle::System:
 *  - Beagle::IntVec::Package(24), for vectors of 24 integers
 *    (`intvec.init.vectorsize`);
 *  - a TSPDistanceMap component for 25 towns;
 *  - TSPEvalOp, registered under the name `TSPEvalOp`.
 *
 *  It then sets the factory concepts `InitializationOp`, `CrossoverOp` and
 *  `MutationOp` to the permutation operators, which the default algorithm
 *  (Beagle::EC::AlgoSequential) uses when no configuration file names the
 *  operators, and `Fitness` to `FitnessSimpleMin`, the type of a fitness read
 *  without a type attribute.
 *
 *  \par Configuration files
 *  The directory has one file, `beagle.conf`, read automatically when the
 *  program starts from that directory: tournament selection (size 5), index
 *  crossover (`intvec.cxind.prob` 0.5) and shuffle mutation
 *  (`intvec.mutshuf.indpb` 0.3), applied in turn to the whole deme, until
 *  `ec.term.maxgen` generations.
 */

#ifndef TSPEvalOp_hpp
#define TSPEvalOp_hpp

#include "Beagle/EC.hpp"
#include "TSPDistanceMap.hpp"


/*!
 *  \class TSPEvalOp TSPEvalOp.hpp "TSPEvalOp.hpp"
 *  \brief Evaluation operator of the TSP: length of the closed tour encoded by an
 *    integer vector.
 *  \ingroup TSP
 *
 *  The operator reads the distances from the system's TSPDistanceMap, found in
 *  init(). It also ties the size of the individuals to the map: init() sets
 *  `intvec.init.vectorsize` to the number of towns minus one, so that changing
 *  `tsp.map.size` is enough to change the problem size.
 *
 *  \par Algorithm
 *  With \e n towns, the last one, \f$n - 1\f$, is the fixed start and end, and the
 *  vector \f$(p_0, \ldots, p_{n-2})\f$ is the visiting order of the others. The
 *  tour length is
 *  \f[ d(n-1, p_0) + \sum_{i=1}^{n-2} d(p_{i-1}, p_i) + d(p_{n-2}, n-1), \f]
 *  with \e d the distances of the map. The vector is not checked to be a
 *  permutation: the operators of the example keep it one.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.init.vectorsize` | UInt | 24 (set by Beagle::IntVec::Package; 0 if no package sets it) | Size of the integer vectors created by the initialization; overwritten by init() with the number of towns minus one, so a value given in a file or on the command line has no effect. |
 *  The key is shared with the IntVec initialization operators, which register it
 *  too: whichever registers it first creates the entry, and all use the same value.
 *
 *  \par Threading and life cycle
 *  registerParams(), then init(), run once when the evolver is initialized, after
 *  the system components (TSPDistanceMap::init() has drawn or read the map). The
 *  map is only read afterwards, so evaluate() may run in several OpenMP threads at
 *  once.
 */
class TSPEvalOp : public Beagle::EvaluationOp
{

public:

	//! TSPEvalOp allocator type.
	typedef Beagle::AllocatorT<TSPEvalOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! TSPEvalOp handle type.
	typedef Beagle::PointerT<TSPEvalOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! TSPEvalOp bag type.
	typedef Beagle::ContainerT<TSPEvalOp, Beagle::EvaluationOp::Bag>
		Bag;

	TSPEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	                                         Beagle::Context&    ioContext);
	virtual void                    registerParams(Beagle::System& ioSystem);
	virtual void                    init(Beagle::System& ioSystem);

protected:

	TSPDistanceMap::Handle mDistanceMap;    //!< The system's distance map component, found by init().
	Beagle::UInt::Handle   mIntVectorSize;  //!< Register value `intvec.init.vectorsize`.
};

#endif // TSPEvalOp_hpp
