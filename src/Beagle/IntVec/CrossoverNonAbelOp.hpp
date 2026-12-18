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
 *  \file   Beagle/IntVec/CrossoverNonAbelOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverNonAbel.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::CrossoverNonAbelOp, the non-Abelian crossover of
 *  permutations of indices.
 */

#ifndef Beagle_IntVec_CrossoverNonAbelOp_hpp
#define Beagle_IntVec_CrossoverNonAbelOp_hpp

#include <string>

#include <Beagle/Core.hpp>
#include <Beagle/EC.hpp>

namespace Beagle
{

namespace IntVec
{

/*!
 *  \class CrossoverNonAbelOp Beagle/IntVec/CrossoverNonAbelOp.hpp "Beagle/IntVec/CrossoverNonAbelOp.hpp"
 *  \brief Non-Abelian crossover of permutations of indices: the offspring are the two compositions of the parents.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  A permutation of 0 to \e n - 1 is a function from a position to a value.
 *  The permutations form a non-Abelian group under composition: the two products
 *  of two permutations are permutations and, in general, differ from each other.
 *  This crossover replaces the parents by these two products. Pairing, fitness
 *  invalidation and History come from Beagle::EC::CrossoverOp; this class
 *  implements mate().
 *
 *  \par Algorithm
 *  For each genotype present in both individuals, with parents \f$P_1\f$ and
 *  \f$P_2\f$ and \e n the smaller of their sizes, for each position
 *  \f$j < n\f$:
 *  \f[ C_1[j] = P_2\bigl[P_1[j]\bigr], \qquad C_2[j] = P_1\bigl[P_2[j]\bigr], \f]
 *  that is \f$C_1 = P_2 \circ P_1\f$ and \f$C_2 = P_1 \circ P_2\f$. For example:
 *  \verbatim
    P1   1 2 0 3      C1 = P2[P1[j]]   2 1 0 3
    P2   0 2 1 3      C2 = P1[P2[j]]   1 0 2 3
    \endverbatim
 *  The operator draws no random number: the offspring depend only on the
 *  parents, and are equal when the two parents commute (for example when one is
 *  the identity: both offspring are then copies of the other parent). It follows
 *  Bac and Perov (1993), "New evolutionary genetic algorithms for NP-complete
 *  combinatorial optimization problems".
 *
 *  \pre The values of each genotype are valid positions in the other one (for
 *    permutations of 0 to \e n - 1 of the same size, always true). Otherwise
 *    mate() throws a Beagle::RunTimeException before changing the pair (since
 *    4.0; the operator read out of bounds). Positions past \e n are left
 *    unchanged.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.cxna.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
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
 *  \sa Beagle::IntVec::CrossoverCycleOp
 */
class CrossoverNonAbelOp : public EC::CrossoverOp
{
public:
	//! IntVec::CrossoverNonAbel allocator type.
	typedef AllocatorT<CrossoverNonAbelOp, EC::CrossoverOp::Alloc> Alloc;
	//! IntVec::CrossoverNonAbel handle type.
	typedef PointerT<CrossoverNonAbelOp, EC::CrossoverOp::Handle> Handle;
	//! IntVec::CrossoverNonAbel bag type.
	typedef ContainerT<CrossoverNonAbelOp, EC::CrossoverOp::Bag> Bag;

	explicit CrossoverNonAbelOp(std::string inMatingPbName = "intvec.cxna.prob",
	                            std::string inName = "IntVec-CrossoverNonAbelOp");
	//! Destructor.
	virtual ~CrossoverNonAbelOp()
	{ }

	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif // Beagle_IntVec_CrossoverNonAbelOp_hpp
