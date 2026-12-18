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
 *  \file   Beagle/BitStr/MutationFlipBitOp.hpp
 *  \brief  Definition of the class BitStr::MutationFlipBitOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BitStr::MutationFlipBitOp, the bit flip mutation.
 */

#ifndef Beagle_BitStr_MutationFlipBitOp_hpp
#define Beagle_BitStr_MutationFlipBitOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{
namespace BitStr
{


/*!
 *  \class MutationFlipBitOp Beagle/BitStr/MutationFlipBitOp.hpp "Beagle/BitStr/MutationFlipBitOp.hpp"
 *  \brief Bit flip mutation: inverts each bit of a bit string with a small probability.
 *  \ingroup BitStrF
 *  \ingroup Op
 *
 *  The default `MutationOp` concept of Beagle::BitStr::Package. Like every
 *  Beagle::EC::MutationOp, it works as a deme operator (each individual of the
 *  deme is mutated with probability `bitstr.mutflip.indpb`) or as a breeder
 *  (the individual produced by its child is always mutated, and
 *  `bitstr.mutflip.indpb` is the weight of this branch of the breeder tree).
 *  The base class invalidates the fitness of a mutated individual and traces it
 *  in the History; this class implements mutate().
 *
 *  \par Algorithm
 *  For every bit string of the individual and every bit, a uniform draw \e u in
 *  [0, 1) is made, and the bit is inverted if \f$u \le p\f$, with \e p =
 *  `bitstr.mutflip.bitpb`. The number of flipped bits of an \e n-bit string is
 *  thus binomial with mean \e np; a common choice is \e p = 1/\e n. mutate()
 *  returns true if at least one bit was flipped. Every bit costs one random
 *  draw, whatever the outcome.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `bitstr.mutflip.indpb` | Double | 1.0 | Mutation probability: per individual as a deme operator, branch weight in a breeder tree. |
 *  | `bitstr.mutflip.bitpb` | Float | 0.01 | Probability of inverting each bit; must not be negative (checked at each call). |
 *  Both keys are constructor arguments; the XML attributes `mutationpb` and
 *  `mutbitpb` replace them. The default of 1.0 for the individual probability,
 *  registered before Beagle::EC::MutationOp registers its own default of 0.1,
 *  is the one that applies.
 *
 *  \par XML
 *  Both attributes are optional and are written back:
 *  \code{.xml}
 *  <BitStr-MutationFlipBitOp mutationpb="bitstr.mutflip.indpb" mutbitpb="bitstr.mutflip.bitpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As a deme operator, Beagle::EC::MutationOp::operate() mutates the individuals
 *  in parallel under OpenMP, each thread with its own context and randomizer;
 *  the result is reproducible with `BEAGLE_OMP_MODE=STATIC` for a given seed and
 *  thread count.
 *
 *  \sa Beagle::EC::MutationOp, Beagle::BitStr::BitString
 */
class MutationFlipBitOp : public EC::MutationOp
{

public:

	//! BitStr::MutationFlipBitOp allocator type.
	typedef AllocatorT<MutationFlipBitOp, EC::MutationOp::Alloc>
		Alloc;
	//! BitStr::MutationFlipBitOp handle type.
	typedef PointerT<MutationFlipBitOp, EC::MutationOp::Handle>
		Handle;
	//! BitStr::MutationFlipBitOp bag type.
	typedef ContainerT<MutationFlipBitOp, EC::MutationOp::Bag>
		Bag;

	explicit MutationFlipBitOp(std::string inMutationPbName = "bitstr.mutflip.indpb",
	                           std::string inBitMutatePbName = "bitstr.mutflip.bitpb",
	                           std::string inName = "BitStr-MutationFlipBitOp");
	//! Destructor.
	virtual ~MutationFlipBitOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Float::Handle mBitMutateProba;   //!< Probability of inverting each bit; NULL before registerParams().
	std::string   mBitMutatePbName;  //!< Register key of the bit probability (XML attribute `mutbitpb`).
};

}
}

#endif // Beagle_BitStr_MutationFlipBitOp_hpp
