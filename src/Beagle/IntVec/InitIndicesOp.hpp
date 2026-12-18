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
 *  \file   Beagle/IntVec/InitIndicesOp.hpp
 *  \brief  Definition of the class IntVec::InitIndicesOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::InitIndicesOp, which initializes each individual
 *  with a random permutation of indices.
 */

#ifndef Beagle_IntVec_InitIndicesOp_hpp
#define Beagle_IntVec_InitIndicesOp_hpp

#include "Beagle/IntVec.hpp"


namespace Beagle
{
namespace IntVec
{


/*!
 *  \class InitIndicesOp Beagle/IntVec/InitIndicesOp.hpp "Beagle/IntVec/InitIndicesOp.hpp"
 *  \brief Initializes each individual with one random permutation of 0 to \e n - 1.
 *  \ingroup IntVecF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  The initialization of the permutation problems (the `tsp` example). Filling
 *  the deme, seeding from a file, fitness invalidation and History come from
 *  Beagle::EC::InitializationOp; this class implements initIndividual().
 *
 *  \par Algorithm
 *  initIndividual() empties the individual and gives it one genotype, allocated
 *  through the factory's `Genotype` concept (which must be
 *  Beagle::IntVec::IntegerVector or a subclass), of size \e n =
 *  `intvec.init.vectorsize`. The vector is filled with 0, 1, ..., \e n - 1 and
 *  shuffled with Beagle::randomShuffle(), which draws a uniform random
 *  permutation (in the libstdc++ draw order, the same on every platform). A
 *  vector size of 0 throws a Beagle::ValidationException (since 4.0 in every
 *  build; a Release build created empty vectors).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.init.vectorsize` | UInt | constructor argument (0); the size given to Beagle::IntVec::Package when the package is used | Size \e n of the permutations. |
 *  Also uses `ec.repro.prob` (the key is the constructor argument), `ec.pop.size`
 *  and `ec.init.seedsfile`, see Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  As for Beagle::EC::InitializationOp: the operator's name with an optional
 *  `repropb` attribute.
 *  \code{.xml}
 *  <IntVec-InitIndicesOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As for Beagle::IntVec::InitializationOp: the size is read from the register
 *  at each initialization, the shuffle uses the system's randomizer, and a size
 *  given to the constructor or to setIntVectorSize() before registerParams() is
 *  only a default, replaced by the package's.
 *
 *  \sa Beagle::IntVec::CrossoverIndicesOp, Beagle::IntVec::MutationShuffleOp
 */
class InitIndicesOp : public EC::InitializationOp
{

public:

	//! IntVec::InitIndicesOp allocator type.
	typedef AllocatorT<InitIndicesOp, EC::InitializationOp::Alloc>
		Alloc;
	//! IntVec::InitIndicesOp handle type.
	typedef PointerT<InitIndicesOp, EC::InitializationOp::Handle>
		Handle;
	//! IntVec::InitIndicesOp bag type.
	typedef ContainerT<InitIndicesOp, EC::InitializationOp::Bag>
		Bag;

	explicit InitIndicesOp(unsigned int inIntVectorSize = 0,
	                       std::string  inReproProbaName = "ec.repro.prob",
	                       std::string  inName = "IntVec-InitIndicesOp");
	//! Destructor.
	virtual ~InitIndicesOp()
	{ }

	virtual void initIndividual(Individual& outIndividual, Context& ioContext);

	/*!
	 *  \brief Returns the size of the permutations created, the value of `intvec.init.vectorsize`.
	 *  \return Size of the permutations; before registerParams(), the constructor's value.
	 */
	unsigned int getIntVectorSize() const
	{
		Beagle_StackTraceBeginM();
		return mIntVectorSize->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the size of the permutations created.
	 *  \param inIntVectorSize New size.
	 *
	 *  After registerParams(), changes the register entry `intvec.init.vectorsize`;
	 *  before, changes the value the operator will register as default.
	 */
	void setIntVectorSize(unsigned int inIntVectorSize)
	{
		Beagle_StackTraceBeginM();
		mIntVectorSize->getWrappedValue() = inIntVectorSize;
		Beagle_StackTraceEndM();
	}

	virtual void registerParams(System& ioSystem);

protected:

	UInt::Handle mIntVectorSize;  //!< Permutation size, `intvec.init.vectorsize` once registered.
};

}
}

#endif // Beagle_IntVec_InitIndicesOp_hpp
