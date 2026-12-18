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
 *  \file   Beagle/FltVec/InitUniformOp.hpp
 *  \brief  Definition of the class FltVec::InitUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::FltVec::InitUniformOp, the uniform initialization of float vectors.
 */

#ifndef Beagle_FltVec_InitUniformOp_hpp
#define Beagle_FltVec_InitUniformOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class InitUniformOp Beagle/FltVec/InitUniformOp.hpp "Beagle/FltVec/InitUniformOp.hpp"
 *  \brief Initializes each individual with one float vector of uniform random values.
 *  \ingroup FltVecF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  The default `InitializationOp` concept of Beagle::FltVec::Package, used in
 *  the bootstrap set. Beagle::EC::InitializationOp::operate() resizes each deme
 *  to its `ec.pop.size`, reads the seeds file if one is given, and calls
 *  initIndividual() for every other individual; this class implements
 *  initIndividual().
 *
 *  \par Algorithm
 *  The individual's genotypes are replaced by one float vector, allocated
 *  through the factory's `Genotype` concept, of `fltvec.init.vectorsize`
 *  values. Value \e j is drawn uniformly in \f$[a_j, b_j)\f$, the bounds
 *  `fltvec.initunif.minvalue` and `fltvec.initunif.maxvalue` for that position,
 *  then rounded to the `fltvec.float.inc` grid and stepped back inside the
 *  bounds if the rounding left them (see \ref FltVecF; there is no clamping
 *  step, since the draw is already inside). The initialization bounds are
 *  separate from the bounds the variation operators keep
 *  (`fltvec.float.minvalue` and `fltvec.float.maxvalue`): the initial population
 *  can be confined to a part of the search space.
 *
 *  \par
 *  The vector size is `fltvec.init.vectorsize`. Its default is the
 *  constructor argument, unless Beagle::FltVec::Package set another one
 *  (`new FltVec::Package(5)`), which wins because the package runs before the
 *  operators register their parameters. All the float vector initialization
 *  operators of a System share this key.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.init.vectorsize` | UInt | constructor argument (0) | Size of the vectors; must not be 0 (Beagle::ValidationException; since 4.0 in every build, Release builds created empty vectors before). |
 *  | `fltvec.initunif.maxvalue` | DoubleArray | 1.0 | Upper bound of the draw, per position (see \ref FltVecF). |
 *  | `fltvec.initunif.minvalue` | DoubleArray | -1.0 | Lower bound of the draw, per position. |
 *  | `fltvec.float.inc` | DoubleArray | 0.0 | Grid step, per position; 0 for none. |
 *  Also uses `ec.repro.prob` (or the key given to the constructor), `ec.pop.size`
 *  and `ec.init.seedsfile`, see Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-InitUniformOp/>
 *  \endcode
 *  The optional attribute `repropb` gives the key of the reproduction
 *  probability (see Beagle::EC::InitializationOp).
 *
 *  \par Threading and life cycle
 *  registerParams() runs in Beagle::Evolver::initialize(), after the packages are
 *  configured. Initialization runs on one thread, deme after deme, and draws
 *  from the system's randomizer.
 *
 *  \sa Beagle::FltVec::InitUniformQROp, Beagle::FltVec::InitGaussianOp,
 *      Beagle::FltVec::FloatVector
 */
class InitUniformOp : public EC::InitializationOp
{

public:

	//! FltVec::InitUniformOp allocator type.
	typedef AllocatorT<InitUniformOp, EC::InitializationOp::Alloc>
		Alloc;
	//! FltVec::InitUniformOp handle type.
	typedef PointerT<InitUniformOp, EC::InitializationOp::Handle>
		Handle;
	//! FltVec::InitUniformOp bag type.
	typedef ContainerT<InitUniformOp, EC::InitializationOp::Bag>
		Bag;

	explicit InitUniformOp(unsigned int inFloatVectorSize = 0,
	                       std::string  inReproProbaName = "ec.repro.prob",
	                       std::string  inName = "FltVec-InitUniformOp");
	//! Destructor.
	virtual ~InitUniformOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void initIndividual(Individual& outIndividual, Context& ioContext);

	/*!
	 *  \brief Returns the size of the vectors this operator creates.
	 *  \return The value of `fltvec.init.vectorsize` once registerParams() has run,
	 *    the constructor argument before.
	 */
	unsigned int getFloatVectorSize() const
	{
		Beagle_StackTraceBeginM();
		return mFloatVectorSize->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the size of the vectors this operator creates.
	 *  \param inFloatVectorSize Number of values.
	 *
	 *  After registerParams(), this changes the register entry
	 *  `fltvec.init.vectorsize`, shared with the other operators that read it.
	 *  Before, it changes the value the operator will register as the key's
	 *  default (unless the key is already registered or the package set its
	 *  default).
	 */
	void setFloatVectorSize(unsigned int inFloatVectorSize)
	{
		Beagle_StackTraceBeginM();
		mFloatVectorSize->getWrappedValue() = inFloatVectorSize;
		Beagle_StackTraceEndM();
	}

protected:

	DoubleArray::Handle mMaxInitValue;      //!< Upper bounds of the draw, `fltvec.initunif.maxvalue`.
	DoubleArray::Handle mMinInitValue;      //!< Lower bounds of the draw, `fltvec.initunif.minvalue`.
	DoubleArray::Handle mIncValue;          //!< Grid steps, `fltvec.float.inc`.
	UInt::Handle        mFloatVectorSize;   //!< Vector size (`fltvec.init.vectorsize` after registerParams()).
};

}
}

#endif // Beagle_FltVec_InitUniformOp_hpp
