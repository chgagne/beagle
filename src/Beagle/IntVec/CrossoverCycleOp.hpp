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
 *  \file   Beagle/IntVec/CrossoverCycleOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverCycleOp.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::CrossoverCycleOp, the cycle crossover (CX) of
 *  permutations.
 */

#ifndef Beagle_IntVec_CrossoverCycleOp_hpp
#define Beagle_IntVec_CrossoverCycleOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace IntVec
{

/*!
 *  \class CrossoverCycleOp Beagle/IntVec/CrossoverCycleOp.hpp "Beagle/IntVec/CrossoverCycleOp.hpp"
 *  \brief Cycle crossover (CX) of permutations: each value keeps the position it has in one parent.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  A crossover for permutations that preserves absolute positions: in each
 *  offspring, every value sits at the position it has in one of the parents.
 *  Pairing, fitness invalidation and History come from Beagle::EC::CrossoverOp;
 *  this class implements mate().
 *
 *  \par Algorithm
 *  For each genotype present in both individuals, with parents \f$P_1\f$ and
 *  \f$P_2\f$:
 *  1. Find the cycle that starts at position 0: from a position \e i, take the
 *     value \f$P_2[i]\f$, find the position \e k where \f$P_1[k] = P_2[i]\f$,
 *     and continue from \e k, until the value found is already in the cycle.
 *     On the positions of the cycle, the two parents hold the same set of values.
 *  2. Offspring 1 takes \f$P_1\f$'s values on the cycle and \f$P_2\f$'s
 *     values elsewhere; offspring 2 takes the opposite.
 *
 *  \par
 *  Example: from position 0, \f$P_2[0] = 2\f$ is at position 2 in \f$P_1\f$, and
 *  \f$P_2[2] = 0 = P_1[0]\f$ closes the cycle {0, 2}:
 *  \verbatim
    position  0 1 2 3 4 5
    P1        0 1 2 3 4 5        O1   0 3 2 1 5 4
    P2        2 3 0 1 5 4        O2   2 1 0 3 4 5
    cycle     *   *
    \endverbatim
 *  The operator draws no random number: the offspring depend only on the
 *  parents. When the cycle covers every position, the offspring are copies of
 *  their parents. This is the cycle crossover of Oliver, Smith and Holland
 *  (1987), which keeps the first cycle from one parent and fills the rest from
 *  the other.
 *
 *  \pre The two genotypes hold the same distinct values (any integers, not only
 *    0 to \e n - 1) on their first \e n positions, \e n being the smaller size.
 *    Positions past \e n are left unchanged, and a pair with \e n = 0 is
 *    skipped. If the cycle reaches a value of \f$P_2\f$ missing from
 *    \f$P_1\f$, mate() throws a Beagle::RunTimeException (since 4.0; the search
 *    read past the end of a map).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.cxc.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor argument; it is registered before
 *  Beagle::EC::CrossoverOp registers it, so the default 0.3 prevails.
 *
 *  \par XML
 *  As for Beagle::EC::CrossoverOp: the operator's name with an optional
 *  `matingpb` attribute, and two child breeders in a breeder tree.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::CrossoverOp.
 *
 *  \sa Beagle::IntVec::CrossoverPMXOp, Beagle::IntVec::CrossoverOrderedOp
 */
class CrossoverCycleOp : public EC::CrossoverOp
{

public:
	//! IntVec::CrossoverCycleOp allocator type.
	typedef AllocatorT<CrossoverCycleOp, EC::CrossoverOp::Alloc> Alloc;
	//! IntVec::CrossoverCycleOp handle type.
	typedef PointerT<CrossoverCycleOp, EC::CrossoverOp::Handle> Handle;
	//! IntVec::CrossoverCycleOp bag type.
	typedef ContainerT<CrossoverCycleOp, EC::CrossoverOp::Bag> Bag;

	explicit CrossoverCycleOp(std::string inMatingPbName = "intvec.cxc.prob",
	                          std::string inName = "IntVec-CrossoverCycleOp");
	//! Destructor.
	virtual ~CrossoverCycleOp()
	{ }

	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif //Beagle_IntVec_CrossoverCycleOp_hpp
