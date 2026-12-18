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
 *  \file   Beagle/IntVec/CrossoverPMXOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverPMXOp.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::CrossoverPMXOp, the partially matched crossover
 *  (PMX) of permutations.
 */

#ifndef Beagle_IntVec_CrossoverPMXOp_hpp
#define Beagle_IntVec_CrossoverPMXOp_hpp

#include <string>

#include <Beagle/Core.hpp>
#include <Beagle/EC.hpp>


namespace Beagle
{

namespace IntVec
{

/*!
 *  \class CrossoverPMXOp Beagle/IntVec/CrossoverPMXOp.hpp "Beagle/IntVec/CrossoverPMXOp.hpp"
 *  \brief Partially matched crossover (PMX) of permutations.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  Each offspring takes a section of the other parent at the same positions and
 *  keeps its own parent's values elsewhere, repairing the duplicates through the
 *  mapping that the two sections define. Pairing, fitness invalidation and
 *  History come from Beagle::EC::CrossoverOp; this class implements mate().
 *
 *  \par Algorithm
 *  For each genotype present in both individuals, with parents \f$P_1\f$ and
 *  \f$P_2\f$ and \e n the smaller of their sizes (a pair with \e n = 0 is
 *  skipped):
 *  1. Draw two positions uniformly in [0, \e n - 1]; \e a is the smaller and
 *     \e b the larger (they may be equal). The section is [\e a, \e b].
 *  2. Offspring 1 takes \f$P_2\f$'s section at [\e a, \e b].
 *  3. At each position \e k outside the section, offspring 1 takes
 *     \f$v = P_1[k]\f$, unless \e v is already in the copied section: then,
 *     with \e j the position where \f$P_2[j] = v\f$, \e v is replaced by
 *     \f$P_1[j]\f$, and so on until the value is not in \f$P_2\f$'s section.
 *     The chain is followed for at most \e b - \e a + 1 steps.
 *  4. Offspring 2: the same with the parents' roles exchanged.
 *
 *  \par
 *  Example with \e a = 2 and \e b = 4: the sections map 1 to 2, 5 to 3 and 0
 *  to 4. In offspring 1, \f$P_1[0] = 0\f$ is in the section and becomes 4;
 *  \f$P_1[1] = 1\f$ becomes 2; \f$P_1[5] = 5\f$ becomes 3:
 *  \verbatim
    P1   0 1 [2 3 4] 5 6      O1   4 2 [1 5 0] 3 6
    P2   3 6 [1 5 0] 4 2      O2   5 6 [2 3 4] 0 1
    \endverbatim
 *  On permutations of the same values, both offspring are permutations. The
 *  operator compares values and does not use them as indices, so any distinct
 *  integers work; on vectors that are not permutations of the same values the
 *  offspring may hold duplicates. This is the PMX of Goldberg and Lingle (1985),
 *  "Alleles, loci, and the traveling salesman problem" (since 4.0: the former
 *  operator swapped values with the parents' copies and often left the section
 *  unchanged). Positions past \e n are left unchanged.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.cxpm.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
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
 *  \sa Beagle::IntVec::CrossoverUPMXOp, Beagle::IntVec::CrossoverOrderedOp,
 *      Beagle::IntVec::CrossoverCycleOp
 */
class CrossoverPMXOp : public EC::CrossoverOp
{

public:

	//! IntVec::CrossoverPMXOp allocator type.
	typedef AllocatorT<CrossoverPMXOp, EC::CrossoverOp::Alloc> Alloc;
	//! IntVec::CrossoverPMXOp handle type.
	typedef PointerT<CrossoverPMXOp, EC::CrossoverOp::Handle> Handle;
	//! IntVec::CrossoverPMXOp bag type.
	typedef ContainerT<CrossoverPMXOp, EC::CrossoverOp::Bag> Bag;

	explicit CrossoverPMXOp(std::string inMatingPbName = "intvec.cxpm.prob",
	                        std::string inName = "IntVec-CrossoverPMXOp");
	//! Destructor.
	virtual ~CrossoverPMXOp()
	{ }

	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif //Beagle_IntVec_CrossoverPMXOp_hpp
