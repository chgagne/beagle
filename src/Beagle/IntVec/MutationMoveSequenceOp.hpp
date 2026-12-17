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
 *  \file   Beagle/IntVec/MutationMoveSequenceOp.hpp
 *  \brief  Definition of the class IntVec::MutationMoveSequenceOp.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::MutationMoveSequenceOp, which moves a random
 *  section of a genotype to another place.
 */

#ifndef Beagle_IntVec_MutationMoveSequenceOp_hpp
#define Beagle_IntVec_MutationMoveSequenceOp_hpp

#include <string>

#include "Beagle/IntVec.hpp"


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class MutationMoveSequenceOp Beagle/IntVec/MutationMoveSequenceOp.hpp "Beagle/IntVec/MutationMoveSequenceOp.hpp"
 *  \brief Move mutation: cuts a random section of the genotype and reinserts it at a random place.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  A mutation for permutations (sometimes called displacement or insertion
 *  mutation) that keeps the order inside the section and the order of the other
 *  values. Since it only exchanges values, a permutation stays a permutation. It
 *  works on any genotype that implements Beagle::Genotype::getSize() and
 *  Beagle::Genotype::swap(), not only integer vectors. Choosing the individuals,
 *  fitness invalidation and History come from Beagle::EC::MutationOp; this class
 *  implements mutate().
 *
 *  \par Algorithm
 *  For each genotype of size \e n of the individual:
 *  1. Draw two positions uniformly in [0, \e n - 1]; \e a is the smaller and
 *     \e b the larger. The section [\e a, \e b] has \e L = \e b - \e a + 1
 *     elements.
 *  2. Draw the new start \e c of the section uniformly in [0, \e n - \e L].
 *  3. Move the section so that it starts at \e c, shifting the elements between
 *     the old and the new place by \e L positions the other way. The move is
 *     a rotation of the range [\e a, \e c + \e L) when \e c > \e a, or of
 *     [\e c, \e b + 1) when \e c < \e a, done in place with swap() (the
 *     algorithm of `std::rotate`). When \e c = \e a nothing changes.
 *
 *  \par
 *  Example with \e a = 1, \e b = 2 (section "1 2") and \e c = 3:
 *  \verbatim
    before   0 [1 2] 3 4 5
    after    0 3 4 [1 2] 5
    \endverbatim
 *  mutate() returns true when the section moved (\e c differs from \e a) for at
 *  least one genotype.
 *
 *  \pre Every genotype has at least one element. The positions are drawn in
 *    [0, size - 1], an unsigned bound that wraps around for an empty genotype,
 *    and the operator then accesses the genotype out of bounds.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.mutmov.indpb` | Double | 0.1 | Probability of mutating an individual (see Beagle::EC::MutationOp). |
 *  The key is the constructor argument. The register's description of the key
 *  speaks of a reverse sequence mutation, a leftover from the class it was
 *  copied from; the operator moves the section.
 *
 *  \par XML
 *  As for Beagle::EC::MutationOp: the operator's name with an optional
 *  `mutationpb` attribute, the key of the individual mutation probability.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::MutationOp. The draws use the system's randomizer.
 *
 *  \sa Beagle::IntVec::MutationReverseSequenceOp,
 *      Beagle::IntVec::MutationShuffleSequenceOp
 */
class MutationMoveSequenceOp : public EC::MutationOp
{

public:

	//! IntVec::MutationMoveSequenceOp allocator type.
	typedef AllocatorT<MutationMoveSequenceOp, EC::MutationOp::Alloc>
		Alloc;
	//! IntVec::MutationMoveSequenceOp handle type.
	typedef PointerT<MutationMoveSequenceOp, EC::MutationOp::Handle>
		Handle;
	//! IntVec::MutationMoveSequenceOp bag type.
	typedef ContainerT<MutationMoveSequenceOp, EC::MutationOp::Bag>
		Bag;

	explicit MutationMoveSequenceOp(std::string inMutationPbName = "intvec.mutmov.indpb",
	                                std::string inName = "IntVec-MutationMoveSequenceOp");
	//! Destructor.
	virtual ~MutationMoveSequenceOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif // Beagle_IntVec_MutationMoveSequenceOp_hpp
