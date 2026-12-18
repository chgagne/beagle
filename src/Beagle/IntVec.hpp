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
 *  \file   Beagle/IntVec.hpp
 *  \brief  Umbrella header of the IntVec library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes the Core and EC headers and every header of the IntVec library (link
 *  with `Beagle::IntVec`). It also defines the namespace Beagle::IntVec and the
 *  documentation group of the library.
 */

/*!
 *  \namespace Beagle::IntVec
 *  \brief     Integer vector representation: the genotype, its initialization,
 *    crossover and mutation operators, and the package that sets them up.
 *  \ingroup IntVecF
 */

/*!
 *  \defgroup IntVecF Integer Vector Representation Framework
 *  \brief Genetic algorithms on vectors of integers, the `Beagle::IntVec` library.
 *
 *  The genotype is Beagle::IntVec::IntegerVector, a `std::vector<int>`. The
 *  library uses it in two ways, and each operator is meant for one of them:
 *  - **Integer values.** Each position holds an integer in a range given per
 *    position by the register (`intvec.init.minvalue` and `intvec.init.maxvalue`
 *    at initialization, `intvec.int.minvalue` and `intvec.int.maxvalue` for
 *    mutation). Beagle::IntVec::InitializationOp and
 *    Beagle::IntVec::MutationUniformOp draw uniformly in these ranges, their
 *    `QR` variants from a quasi-random (scrambled Halton) sequence. The
 *    crossovers are the generic one-point, two-point and uniform crossovers of
 *    the EC library (Beagle::IntVec::CrossoverOnePointOp,
 *    Beagle::IntVec::CrossoverTwoPointsOp, Beagle::IntVec::CrossoverUniformOp).
 *  - **Permutations of indices.** A vector of size \e n holds each of the
 *    integers 0 to \e n - 1 exactly once, for ordering problems such as the
 *    travelling salesman problem (the `tsp` example). Beagle::IntVec::InitIndicesOp
 *    draws random permutations. The permutation crossovers (cycle, indices,
 *    non-wrapping order, non-Abel, order, PMX, UPMX) and the mutations that move
 *    values around (shuffle, move, reverse and shuffle a sequence) produce
 *    permutations again when they are given permutations. The indices,
 *    non-wrapping order, non-Abel, order and UPMX crossovers also rely on it:
 *    they use the values as indices into arrays of size \e n, so a vector that
 *    is not a permutation of 0 to \e n - 1 gives wrong results or reads out of
 *    bounds (each class states its precondition). The cycle crossover and PMX
 *    accept any distinct integers, and the mutations only exchange values.
 *
 *  A program adds a Beagle::IntVec::Package to its Beagle::System, with the
 *  size of the vectors. The package registers every class of the library in the
 *  factory under its `IntVec-` name, makes `IntVec-IntegerVector`,
 *  `IntVec-InitializationOp`, `IntVec-CrossoverUniformOp` and
 *  `IntVec-MutationUniformOp` the defaults of their concepts, and gives the
 *  vector size as the default of `intvec.init.vectorsize`. A permutation
 *  problem changes the concepts or names its operators in the configuration
 *  file:
 *  \code{.xml}
 *  <MainLoopSet>
 *    <SelectTournamentOp/>
 *    <IntVec-CrossoverIndicesOp/>
 *    <IntVec-MutationShuffleOp/>
 *    <TSPEvalOp/>
 *    ...
 *  </MainLoopSet>
 *  \endcode
 *  Before 4.0 these classes were in the GA library, with names such as
 *  `GA-IntegerVector` and keys such as `ga.init.vectorsize`; the package keeps
 *  those names and keys as legacy aliases.
 */

#ifndef Beagle_IntVec_hpp
#define Beagle_IntVec_hpp

// Beagle generic components

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// IntVec framework

#include "Beagle/IntVec/IntegerVector.hpp"
#include "Beagle/IntVec/CrossoverCycleOp.hpp"
#include "Beagle/IntVec/CrossoverIndicesOp.hpp"
#include "Beagle/IntVec/CrossoverNWOXOp.hpp"
#include "Beagle/IntVec/CrossoverNonAbelOp.hpp"
#include "Beagle/IntVec/CrossoverOnePointOp.hpp"
#include "Beagle/IntVec/CrossoverOrderedOp.hpp"
#include "Beagle/IntVec/CrossoverPMXOp.hpp"
#include "Beagle/IntVec/CrossoverTwoPointsOp.hpp"
#include "Beagle/IntVec/CrossoverUPMXOp.hpp"
#include "Beagle/IntVec/CrossoverUniformOp.hpp"
#include "Beagle/IntVec/InitIndicesOp.hpp"
#include "Beagle/IntVec/InitializationOp.hpp"
#include "Beagle/IntVec/InitializationQROp.hpp"
#include "Beagle/IntVec/MutationMoveSequenceOp.hpp"
#include "Beagle/IntVec/MutationReverseSequenceOp.hpp"
#include "Beagle/IntVec/MutationShuffleOp.hpp"
#include "Beagle/IntVec/MutationShuffleSequenceOp.hpp"
#include "Beagle/IntVec/MutationUniformOp.hpp"
#include "Beagle/IntVec/MutationUniformQROp.hpp"
#include "Beagle/IntVec/Package.hpp"

#endif // Beagle_IntVec_hpp
