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
 *  \file   Beagle/IntVec/CrossoverIndicesOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverIndicesOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::CrossoverIndicesOp, a crossover of permutations of
 *  indices that merges the orders of the two parents.
 */

#ifndef Beagle_IntVec_CrossoverIndicesOp_hpp
#define Beagle_IntVec_CrossoverIndicesOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace IntVec
{

/*!
 *  \class CrossoverIndicesOp Beagle/IntVec/CrossoverIndicesOp.hpp "Beagle/IntVec/CrossoverIndicesOp.hpp"
 *  \brief Crossover of permutations of indices that deals the values of a random merge of both parents.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  The crossover of the `tsp` example. Each offspring is a permutation whose
 *  order of values is taken from both parents: the two parents are merged into
 *  one random sequence, which keeps the order of each parent, and the values of
 *  that sequence are dealt to the two offspring. Pairing, fitness invalidation
 *  and History come from Beagle::EC::CrossoverOp; this class implements mate().
 *
 *  \par Algorithm
 *  For each genotype present in both individuals, with parents \f$P_1\f$ and
 *  \f$P_2\f$ of sizes \f$n_1\f$ and \f$n_2\f$, the parents are read from their
 *  first position as two queues, and the offspring are written from their first
 *  position:
 *  1. While a queue is not empty, take the value at the front of one queue:
 *     when both are non-empty, \f$P_1\f$'s with probability
 *     \f$n_1 / (n_1 + n_2)\f$ (one half for equal sizes), otherwise
 *     \f$P_2\f$'s; when one is empty, the other's.
 *  2. Give the value \e v to an offspring: to offspring 2 if offspring 1 already
 *     holds \e v or \f$v \ge n_1\f$; else to offspring 1 if offspring 2 already
 *     holds \e v or \f$v \ge n_2\f$; else to either one with probability one
 *     half. The offspring that receives it appends it after its last value.
 *
 *  \par
 *  Every value appears once in each parent, so its second occurrence goes to the
 *  offspring that did not take the first, and each offspring ends up a
 *  permutation of the size of its parent. The two parents may have different
 *  sizes. Example, with the queues drawn alternately, P1 first:
 *  \verbatim
    P1 = 0 1 2 3        taken    goes to   because
    P2 = 3 2 1 0        P1: 0    O1        coin flip
                        P2: 3    O2        coin flip
                        P1: 1    O2        coin flip
                        P2: 2    O1        coin flip
                        P1: 2    O2        O1 holds 2
                        P2: 1    O1        O2 holds 1
                        P1: 3    O1        O2 holds 3
                        P2: 0    O2        O1 holds 0
    O1 = 0 2 1 3        O2 = 3 1 2 0
    \endverbatim
 *  No published reference is given in the code.
 *
 *  \pre Each genotype is a permutation of 0 to its size - 1. An index that fits
 *    in neither offspring, or is already placed in both, throws a
 *    Beagle::RunTimeException in every build (since 4.0; Release builds wrote
 *    out of the offspring's bounds); the pair may then be partly changed.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.cxind.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor argument; it is registered before
 *  Beagle::EC::CrossoverOp registers it, so the default 0.3 prevails.
 *
 *  \par XML
 *  As for Beagle::EC::CrossoverOp: the operator's name with an optional
 *  `matingpb` attribute, and two child breeders in a breeder tree.
 *  \code{.xml}
 *  <IntVec-CrossoverIndicesOp matingpb="intvec.cxind.prob"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::CrossoverOp. mate() draws from the first context's
 *  randomizer only.
 *
 *  \sa Beagle::IntVec::InitIndicesOp, Beagle::IntVec::MutationShuffleOp
 */
class CrossoverIndicesOp : public EC::CrossoverOp
{

public:

	//! IntVec::CrossoverIndicesOp allocator type.
	typedef AllocatorT<CrossoverIndicesOp, EC::CrossoverOp::Alloc>
		Alloc;
	//! IntVec::CrossoverIndicesOp handle type.
	typedef PointerT<CrossoverIndicesOp, EC::CrossoverOp::Handle>
		Handle;
	//! IntVec::CrossoverIndicesOp bag type.
	typedef ContainerT<CrossoverIndicesOp, EC::CrossoverOp::Bag>
		Bag;

	explicit CrossoverIndicesOp(std::string inMatingPbName = "intvec.cxind.prob",
	                            std::string inName = "IntVec-CrossoverIndicesOp");
	//! Destructor.
	virtual ~CrossoverIndicesOp()
	{ }

	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif // Beagle_IntVec_CrossoverIndicesOp_hpp
