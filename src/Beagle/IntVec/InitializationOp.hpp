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
 *  \file   Beagle/IntVec/InitializationOp.hpp
 *  \brief  Definition of the class IntVec::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::InitializationOp, which initializes integer vectors
 *  with values drawn uniformly in per-position ranges.
 */

#ifndef Beagle_IntVec_InitializationOp_hpp
#define Beagle_IntVec_InitializationOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class InitializationOp Beagle/IntVec/InitializationOp.hpp "Beagle/IntVec/InitializationOp.hpp"
 *  \brief Initializes each individual with one integer vector of values drawn uniformly in per-position ranges.
 *  \ingroup IntVecF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  The default `InitializationOp` of the IntVec package. Filling the deme,
 *  seeding from a file, fitness invalidation and History come from
 *  Beagle::EC::InitializationOp; this class implements initIndividual().
 *
 *  \par Algorithm
 *  initIndividual() empties the individual and gives it one genotype, allocated
 *  through the factory's `Genotype` concept (which must be
 *  Beagle::IntVec::IntegerVector or a subclass), of size \e n =
 *  `intvec.init.vectorsize`. Each value \f$x_j\f$ is drawn uniformly among the
 *  integers of \f$[\mathit{min}_j, \mathit{max}_j]\f$, bounds included, where
 *  \f$\mathit{min}_j\f$ is element \e j of `intvec.init.minvalue`, or its last
 *  element when the array is shorter than \e j + 1; likewise for
 *  \f$\mathit{max}_j\f$. A single value thus bounds every position, and an
 *  array of \e n values bounds each position separately:
 *  \verbatim
    intvec.init.minvalue = 0          intvec.init.maxvalue = 9,9,1
    position   0      1      2      3      4
    range      [0,9]  [0,9]  [0,1]  [0,1]  [0,1]
    \endverbatim
 *  The range and the drawn value are computed in 64 bits, so the default bounds
 *  (`INT_MIN`, `INT_MAX`) draw from the whole `int` range. A vector size of 0,
 *  an empty bound array, or \f$\mathit{max}_j < \mathit{min}_j\f$ throws a
 *  Beagle::ValidationException (since 4.0 in every build; these were checked in
 *  Debug builds only, and a Release build created empty vectors or drew values
 *  outside the bounds).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.init.vectorsize` | UInt | constructor argument (0); the size given to Beagle::IntVec::Package when the package is used | Size of the vectors created. |
 *  | `intvec.init.minvalue` | IntArray | `INT_MIN` | Lower bound of each position, inclusive (see above). |
 *  | `intvec.init.maxvalue` | IntArray | `INT_MAX` | Upper bound of each position, inclusive. |
 *  Also uses `ec.repro.prob` (the key is the constructor argument), `ec.pop.size`
 *  and `ec.init.seedsfile`, see Beagle::EC::InitializationOp. Before 4.0 the keys
 *  were `ga.init.vectorsize`, `ga.init.minvalue` and `ga.init.maxvalue`; the
 *  package keeps them as legacy aliases.
 *
 *  \par XML
 *  As for Beagle::EC::InitializationOp: the operator's name with an optional
 *  `repropb` attribute.
 *  \code{.xml}
 *  <IntVec-InitializationOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once, when the evolver is initialized; the bounds and
 *  the size are read from the register at each initialization. The draws use
 *  the system's randomizer. The vector size given to the constructor or to
 *  setIntVectorSize() before registerParams() is the default of
 *  `intvec.init.vectorsize` only if nothing else set it first: a default set by
 *  the package, or an entry registered by another operator, replaces it. After
 *  registerParams(), setIntVectorSize() changes the register entry, shared with
 *  every operator that uses the key.
 *
 *  \sa Beagle::IntVec::InitializationQROp, Beagle::IntVec::InitIndicesOp,
 *      Beagle::IntVec::MutationUniformOp
 */
class InitializationOp : public EC::InitializationOp
{

public:

	//! IntVec::InitializationOp allocator type.
	typedef AllocatorT<InitializationOp, EC::InitializationOp::Alloc>
		Alloc;
	//! IntVec::InitializationOp handle type.
	typedef PointerT<InitializationOp, EC::InitializationOp::Handle>
		Handle;
	//! IntVec::InitializationOp bag type.
	typedef ContainerT<InitializationOp, EC::InitializationOp::Bag>
		Bag;

	explicit InitializationOp(unsigned int inIntVectorSize = 0,
	                          std::string  inReproProbaName = "ec.repro.prob",
	                          std::string  inName = "IntVec-InitializationOp");
	//! Destructor.
	virtual ~InitializationOp()
	{ }

	virtual void initIndividual(Individual& outIndividual, Context& ioContext);

	/*!
	 *  \brief Returns the size of the vectors created, the value of `intvec.init.vectorsize`.
	 *  \return Size of the vectors; before registerParams(), the constructor's value.
	 */
	unsigned int getIntVectorSize() const
	{
		Beagle_StackTraceBeginM();
		return mIntVectorSize->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the size of the vectors created.
	 *  \param inIntVectorSize New size.
	 *
	 *  After registerParams(), changes the register entry `intvec.init.vectorsize`;
	 *  before, changes the value the operator will register as default (see the
	 *  class description).
	 */
	void setIntVectorSize(unsigned int inIntVectorSize)
	{
		Beagle_StackTraceBeginM();
		mIntVectorSize->getWrappedValue() = inIntVectorSize;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the size of the vectors created; same as setIntVectorSize().
	 *  \param inIntVectorSize New size.
	 *  \deprecated Misnamed setter, kept for source compatibility with Open BEAGLE 3;
	 *    use setIntVectorSize() instead.
	 */
	void getIntVectorSize(unsigned int inIntVectorSize)
	{
		Beagle_StackTraceBeginM();
		setIntVectorSize(inIntVectorSize);
		Beagle_StackTraceEndM();
	}

	virtual void registerParams(System& ioSystem);

protected:

	IntArray::Handle mMaxInitValue;   //!< Upper bounds per position, `intvec.init.maxvalue`.
	IntArray::Handle mMinInitValue;   //!< Lower bounds per position, `intvec.init.minvalue`.
	UInt::Handle     mIntVectorSize;  //!< Vector size, `intvec.init.vectorsize` once registered.
};

}
}

#endif // Beagle_IntVec_InitializationOp_hpp
