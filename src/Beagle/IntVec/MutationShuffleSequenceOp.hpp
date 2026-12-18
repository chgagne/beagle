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
 *  \file   Beagle/IntVec/MutationShuffleSequenceOp.hpp
 *  \brief  Definition of the class IntVec::MutationShuffleSequenceOp.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::MutationShuffleSequenceOp, which shuffles a random
 *  section of an integer vector.
 */

#ifndef Beagle_IntVec_MutationShuffleSequenceOp_hpp
#define Beagle_IntVec_MutationShuffleSequenceOp_hpp

#include "Beagle/IntVec.hpp"
#include <string>


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class MutationShuffleSequenceOp Beagle/IntVec/MutationShuffleSequenceOp.hpp "Beagle/IntVec/MutationShuffleSequenceOp.hpp"
 *  \brief Shuffle sequence mutation: reorders the values of a random section at random.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  A mutation for permutations (sometimes called scramble mutation). Since it
 *  only exchanges values, a permutation stays a permutation. Choosing the
 *  individuals, fitness invalidation and History come from
 *  Beagle::EC::MutationOp; this class implements mutate().
 *
 *  \par Algorithm
 *  For each genotype of size \e n of the individual, which must be a
 *  Beagle::IntVec::IntegerVector:
 *  1. Draw two positions uniformly in [0, \e n - 1]; \e a is the smaller and
 *     \e b the larger. The section is [\e a, \e b].
 *  2. For each position \e j from \e a to \e b, draw \e k uniformly in
 *     [\e a, \e b] and swap the values at \e j and \e k.
 *
 *  \par
 *  The result is a random reordering of the section, but not a uniform one:
 *  this naive shuffle, unlike the Fisher-Yates shuffle, makes some orders more
 *  likely than others (for 3 elements, \f$3^3 = 27\f$ equally likely draw
 *  sequences are spread over 6 orders). mutate() returns true if, for at least
 *  one genotype, the section differs from what it was (since 4.0; the operator
 *  returned false before, so mutated individuals kept their old fitness).
 *
 *  An empty genotype is skipped, with no draw (since 4.0; the positions were
 *  drawn in [0, size - 1], an unsigned bound that wrapped around, and the
 *  genotype was accessed out of bounds).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.mutshf.indpb` | Double | 0.1 | Probability of mutating an individual (see Beagle::EC::MutationOp). |
 *  The key is the constructor argument.
 *
 *  \par XML
 *  As for Beagle::EC::MutationOp: the operator's name with an optional
 *  `mutationpb` attribute, the key of the individual mutation probability.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::MutationOp. The draws use the system's randomizer.
 *
 *  \sa Beagle::IntVec::MutationShuffleOp, Beagle::IntVec::MutationReverseSequenceOp,
 *      Beagle::IntVec::MutationMoveSequenceOp
 */
class MutationShuffleSequenceOp : public EC::MutationOp
{

public:

	//! IntVec::MutationShuffleSequenceOp allocator type.
	typedef AllocatorT<MutationShuffleSequenceOp, EC::MutationOp::Alloc> Alloc;
	//! IntVec::MutationShuffleSequenceOp handle type.
	typedef PointerT<MutationShuffleSequenceOp, EC::MutationOp::Handle> Handle;
	//! IntVec::MutationShuffleSequenceOp bag type.
	typedef ContainerT<MutationShuffleSequenceOp, EC::MutationOp::Bag> Bag;

	explicit MutationShuffleSequenceOp(std::string inMutationPbName = "intvec.mutshf.indpb",
	                                   std::string inName = "IntVec-MutationShuffleSequenceOp");
	//! Destructor.
	virtual ~MutationShuffleSequenceOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif // Beagle_IntVec_MutationShuffleSequenceOp_hpp
