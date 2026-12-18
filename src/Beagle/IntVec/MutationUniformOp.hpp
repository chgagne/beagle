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
 *  \file   Beagle/IntVec/MutationUniformOp.hpp
 *  \brief  Definition of the class IntVec::MutationUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::MutationUniformOp, which redraws values of integer
 *  vectors uniformly in per-position ranges.
 */

#ifndef Beagle_IntVec_MutationUniformOp_hpp
#define Beagle_IntVec_MutationUniformOp_hpp

#include "Beagle/IntVec.hpp"


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class MutationUniformOp Beagle/IntVec/MutationUniformOp.hpp "Beagle/IntVec/MutationUniformOp.hpp"
 *  \brief Uniform mutation of integer vectors: each value is redrawn in its range with some probability.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  The default `MutationOp` of the IntVec package, for integer values (on
 *  permutations of indices it does not keep the permutation). Choosing the
 *  individuals, fitness invalidation and History come from
 *  Beagle::EC::MutationOp; this class implements mutate().
 *
 *  \par Algorithm
 *  For each integer vector of the individual and each position \e j, a number
 *  is drawn uniformly in [0, 1); if it is at most \e p (`intvec.mutunif.intpb`),
 *  the value is replaced by an integer drawn uniformly in
 *  \f$[\mathit{min}_j, \mathit{max}_j]\f$, bounds included, where
 *  \f$\mathit{min}_j\f$ is element \e j of `intvec.int.minvalue`, or its last
 *  element when the array is shorter (likewise for \f$\mathit{max}_j\f$ with
 *  `intvec.int.maxvalue`), as in Beagle::IntVec::InitializationOp. On average
 *  \f$p\,n\f$ values of a vector of size \e n are redrawn. The new value is
 *  independent of the old one and may equal it. The range and the drawn value
 *  are computed in 64 bits, so the default bounds draw from the whole `int`
 *  range. An empty bound array, or \f$\mathit{max}_j < \mathit{min}_j\f$ for a
 *  redrawn value, throws a Beagle::ValidationException (since 4.0 in every
 *  build; asserted in Debug builds only before). mutate() returns true if at
 *  least one value was redrawn.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.mutunif.indpb` | Double | 0.1 | Probability of mutating an individual (see Beagle::EC::MutationOp). |
 *  | `intvec.mutunif.intpb` | Double | 0.1 | Probability \e p of redrawing each value of a mutated individual; must not be negative (checked in mutate()). |
 *  | `intvec.int.minvalue` | IntArray | `INT_MIN` | Lower bound of each position, inclusive. |
 *  | `intvec.int.maxvalue` | IntArray | `INT_MAX` | Upper bound of each position, inclusive. |
 *  The two probability keys are constructor arguments; the individual
 *  probability is registered before Beagle::EC::MutationOp registers it. The
 *  bounds are separate from the initialization bounds (`intvec.init.minvalue`
 *  and `intvec.init.maxvalue`); give both when the values must stay in a range.
 *
 *  \par XML
 *  The operator's name with two optional attributes: `mutationpb`, the key of
 *  the individual mutation probability, and `mutintpb`, the key of the
 *  probability per value (defaults: the constructor arguments).
 *  \code{.xml}
 *  <IntVec-MutationUniformOp mutationpb="intvec.mutunif.indpb" mutintpb="intvec.mutunif.intpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once, when the evolver is initialized; the
 *  probabilities and bounds are read from the register at each mutation. The
 *  draws use the system's randomizer; under OpenMP each thread draws from its
 *  own (see Beagle::EC::MutationOp).
 *
 *  \sa Beagle::IntVec::MutationUniformQROp, Beagle::IntVec::InitializationOp
 */
class MutationUniformOp : public EC::MutationOp
{

public:

	//! IntVec::MutationUniformOp allocator type.
	typedef AllocatorT<MutationUniformOp, EC::MutationOp::Alloc> Alloc;
	//! IntVec::MutationUniformOp handle type.
	typedef PointerT<MutationUniformOp, EC::MutationOp::Handle> Handle;
	//! IntVec::MutationUniformOp bag type.
	typedef ContainerT<MutationUniformOp, EC::MutationOp::Bag> Bag;

	explicit MutationUniformOp(std::string inMutationPbName = "intvec.mutunif.indpb",
	                           std::string inIntMutatePbName = "intvec.mutunif.intpb",
	                           std::string inName = "IntVec-MutationUniformOp");
	//! Destructor.
	virtual ~MutationUniformOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	IntArray::Handle mMaxValue;         //!< Upper bounds per position, `intvec.int.maxvalue`.
	IntArray::Handle mMinValue;         //!< Lower bounds per position, `intvec.int.minvalue`.
	Double::Handle   mIntMutateProba;   //!< Probability of redrawing each value.
	std::string      mIntMutatePbName;  //!< Register key of the probability per value.
};

}
}

#endif // Beagle_IntVec_MutationUniformOp_hpp
