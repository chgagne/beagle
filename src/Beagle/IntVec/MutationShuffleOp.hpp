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
 *  \file   Beagle/IntVec/MutationShuffleOp.hpp
 *  \brief  Definition of the class IntVec::MutationShuffleOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::MutationShuffleOp, which swaps randomly chosen
 *  positions of integer vectors.
 */

#ifndef Beagle_IntVec_MutationShuffleOp_hpp
#define Beagle_IntVec_MutationShuffleOp_hpp

#include "Beagle/IntVec.hpp"


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class MutationShuffleOp Beagle/IntVec/MutationShuffleOp.hpp "Beagle/IntVec/MutationShuffleOp.hpp"
 *  \brief Shuffle mutation: each position is swapped with another random position with some probability.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  The mutation of the `tsp` example. Since it only exchanges values, a
 *  permutation stays a permutation, and in general the multiset of values of any
 *  vector is kept. Choosing the individuals, fitness invalidation and History
 *  come from Beagle::EC::MutationOp; this class implements mutate().
 *
 *  \par Algorithm
 *  For each integer vector of size \e n of the individual (vectors of size 0 or
 *  1 are skipped), and each position \e j from 0 to \e n - 1 in turn, a number
 *  is drawn uniformly in [0, 1); if it is at most \e p (`intvec.mutshuf.intpb`),
 *  another position \e k is drawn uniformly among the \e n - 1 positions other
 *  than \e j, and the values at \e j and \e k are swapped. On average
 *  \f$p\,n\f$ swaps are made in a vector. mutate() returns true if at least
 *  one swap was made. Vectors of size 2 are mutated since 4.0 (they were
 *  skipped).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.mutshuf.indpb` | Double | 0.1 | Probability of mutating an individual (see Beagle::EC::MutationOp). |
 *  | `intvec.mutshuf.intpb` | Double | 0.1 | Probability \e p of swapping each position of a mutated individual; must not be negative (checked in mutate()). |
 *  Both keys are constructor arguments; the individual probability is
 *  registered before Beagle::EC::MutationOp registers it.
 *
 *  \par XML
 *  The operator's name with two optional attributes: `mutationpb`, the key of
 *  the individual mutation probability, and `mutintpb`, the key of the
 *  probability per position (defaults: the constructor arguments).
 *  \code{.xml}
 *  <IntVec-MutationShuffleOp mutationpb="intvec.mutshuf.indpb" mutintpb="intvec.mutshuf.intpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once, when the evolver is initialized; the
 *  probabilities are read from the register at each mutation. The draws use the
 *  system's randomizer; under OpenMP each thread draws from its own (see
 *  Beagle::EC::MutationOp).
 *
 *  \sa Beagle::IntVec::MutationShuffleSequenceOp, Beagle::IntVec::InitIndicesOp
 */
class MutationShuffleOp : public EC::MutationOp
{

public:

	//! IntVec::MutationShuffleOp allocator type.
	typedef AllocatorT<MutationShuffleOp, EC::MutationOp::Alloc>
		Alloc;
	//! IntVec::MutationShuffleOp handle type.
	typedef PointerT<MutationShuffleOp, EC::MutationOp::Handle>
		Handle;
	//! IntVec::MutationShuffleOp bag type.
	typedef ContainerT<MutationShuffleOp, EC::MutationOp::Bag>
		Bag;

	explicit MutationShuffleOp(std::string inMutationPbName = "intvec.mutshuf.indpb",
	                           std::string inIntMutatePbName = "intvec.mutshuf.intpb",
	                           std::string inName = "IntVec-MutationShuffleOp");
	//! Destructor.
	virtual ~MutationShuffleOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Double::Handle mIntMutateProba;   //!< Probability of swapping each position.
	std::string    mIntMutatePbName;  //!< Register key of the probability per position.
};

}
}

#endif // Beagle_IntVec_MutationShuffleOp_hpp
