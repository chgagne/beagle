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
 *  \file   Beagle/IntVec/CrossoverOrderedOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverOrderedOp.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::CrossoverOrderedOp, the order crossover (OX) of
 *  permutations of indices.
 */

#ifndef Beagle_IntVec_CrossoverOrderedOp_hpp
#define Beagle_IntVec_CrossoverOrderedOp_hpp

#include <string>

#include <Beagle/Core.hpp>
#include <Beagle/EC.hpp>


namespace Beagle
{

namespace IntVec
{


/*!
 *  \class CrossoverOrderedOp Beagle/IntVec/CrossoverOrderedOp.hpp "Beagle/IntVec/CrossoverOrderedOp.hpp"
 *  \brief Order crossover (OX) of permutations of indices.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  Each offspring takes a section of the other parent at the same positions and
 *  fills the other positions with the remaining values in the relative order of
 *  its own parent, starting after the section and wrapping around the end of
 *  the vector. It preserves relative order, and treats the vector as a cycle,
 *  which suits tours. Pairing, fitness invalidation and History come from
 *  Beagle::EC::CrossoverOp; this class implements mate().
 *
 *  \par Algorithm
 *  For each genotype present in both individuals, with parents \f$P_1\f$ and
 *  \f$P_2\f$ and \e n the smaller of their sizes:
 *  1. Draw two positions uniformly in [0, \e n - 1]; \e a is the smaller and
 *     \e b the larger (they may be equal). The section is [\e a, \e b].
 *  2. Offspring 1 takes \f$P_2\f$'s section at [\e a, \e b]. Reading
 *     \f$P_1\f$ from position \e b + 1 to the end, then from 0 to \e b, it
 *     writes each value that is not in \f$P_2\f$'s section at the next free
 *     position, starting at \e b + 1 and wrapping around to 0.
 *  3. Offspring 2: the same with the parents' roles exchanged.
 *
 *  \par
 *  Example with \e a = 2 and \e b = 4 (\f$P_1\f$ read from position 5:
 *  5 6 0 1 2 3 4, without {1, 5, 0}: 6 2 3 4, written at positions 5, 6, 0, 1):
 *  \verbatim
    P1   0 1 [2 3 4] 5 6      O1   3 4 [1 5 0] 6 2
    P2   3 6 [1 5 0] 4 2      O2   5 0 [2 3 4] 6 1
    \endverbatim
 *  This is the order crossover (OX) as described by Goldberg (1989), "Genetic
 *  algorithms in search, optimization and machine learning".
 *
 *  The first \e n positions of each genotype must hold a permutation of 0 to
 *  \e n - 1, since the values index arrays of size \e n: mate() checks it and
 *  throws a Beagle::RunTimeException otherwise (since 4.0; other vectors gave
 *  wrong results or out-of-bounds accesses). Positions past \e n are left
 *  unchanged, and a pair with \e n = 0 is skipped.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.cxo.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor argument; it is registered before
 *  Beagle::EC::CrossoverOp registers it, so the default 0.3 prevails.
 *
 *  \par XML
 *  As for Beagle::EC::CrossoverOp: the operator's name with an optional
 *  `matingpb` attribute, and two child breeders in a breeder tree.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::CrossoverOp. mate() draws from the first context's
 *  randomizer only.
 *
 *  \sa Beagle::IntVec::CrossoverNWOXOp, Beagle::IntVec::CrossoverPMXOp
 */
class CrossoverOrderedOp : public EC::CrossoverOp
{

public:
	//! IntVec::CrossoverOrderedOp allocator type.
	typedef AllocatorT<CrossoverOrderedOp, EC::CrossoverOp::Alloc> Alloc;
	//! IntVec::CrossoverOrderedOp handle type.
	typedef PointerT<CrossoverOrderedOp, EC::CrossoverOp::Handle> Handle;
	//! IntVec::CrossoverOrderedOp bag type.
	typedef ContainerT<CrossoverOrderedOp, EC::CrossoverOp::Bag> Bag;

	explicit CrossoverOrderedOp(std::string inMatingPbName = "intvec.cxo.prob",
	                            std::string inName = "IntVec-CrossoverOrderedOp");
	//! Destructor.
	virtual ~CrossoverOrderedOp()
	{ }

	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif //Beagle_IntVec_CrossoverOrderedOp_hpp
