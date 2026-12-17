/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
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
 *  \file   Beagle/IntVec/MutationReverseSequenceOp.hpp
 *  \brief  Definition of the class IntVec::MutationReverseSequenceOp.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::MutationReverseSequenceOp, which reverses a random
 *  section of a genotype.
 */

#ifndef Beagle_IntVec_MutationReverseSequenceOp_hpp
#define Beagle_IntVec_MutationReverseSequenceOp_hpp

#include "Beagle/IntVec.hpp"


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class MutationReverseSequenceOp Beagle/IntVec/MutationReverseSequenceOp.hpp "Beagle/IntVec/MutationReverseSequenceOp.hpp"
 *  \brief Reverse mutation: reverses the order of a random section of the genotype.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  A mutation for permutations (sometimes called inversion mutation; on a tour
 *  it is the 2-opt move). Since it only exchanges values, a permutation stays a
 *  permutation. It works on any genotype that implements
 *  Beagle::Genotype::getSize() and Beagle::Genotype::swap(), not only integer
 *  vectors. Choosing the individuals, fitness invalidation and History come from
 *  Beagle::EC::MutationOp; this class implements mutate().
 *
 *  \par Algorithm
 *  For each genotype of size \e n of the individual, two positions are drawn
 *  uniformly in [0, \e n - 1]; with \e a the smaller and \e b the larger, the
 *  elements of [\e a, \e b] are put in reverse order by swapping them from both
 *  ends:
 *  \verbatim
    before   0 [1 2 3 4] 5        (a = 1, b = 4)
    after    0 [4 3 2 1] 5
    \endverbatim
 *  When \e a = \e b (probability 1 / \e n) nothing changes. mutate() returns
 *  true when \e a differs from \e b for at least one genotype.
 *
 *  \pre Every genotype has at least one element. The positions are drawn in
 *    [0, size - 1], an unsigned bound that wraps around for an empty genotype,
 *    and the operator then accesses the genotype out of bounds.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.mutrev.indpb` | Double | 0.1 | Probability of mutating an individual (see Beagle::EC::MutationOp). |
 *  The key is the constructor argument.
 *
 *  \par XML
 *  As for Beagle::EC::MutationOp: the operator's name with an optional
 *  `mutationpb` attribute, the key of the individual mutation probability.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::MutationOp. The draws use the system's randomizer.
 *
 *  \sa Beagle::IntVec::MutationMoveSequenceOp,
 *      Beagle::IntVec::MutationShuffleSequenceOp
 */
class MutationReverseSequenceOp : public EC::MutationOp
{

public:

	//! IntVec::MutationReverseSequenceOp allocator type.
	typedef AllocatorT<MutationReverseSequenceOp, EC::MutationOp::Alloc> Alloc;
	//! IntVec::MutationReverseSequenceOp handle type.
	typedef PointerT<MutationReverseSequenceOp, EC::MutationOp::Handle> Handle;
	//! IntVec::MutationReverseSequenceOp bag type.
	typedef ContainerT<MutationReverseSequenceOp, EC::MutationOp::Bag> Bag;

	explicit MutationReverseSequenceOp(std::string inMutationPbName = "intvec.mutrev.indpb",
	                                   std::string inName = "IntVec-MutationReverseSequenceOp");
	//! Destructor.
	virtual ~MutationReverseSequenceOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif // Beagle_IntVec_MutationReverseSequenceOp_hpp
