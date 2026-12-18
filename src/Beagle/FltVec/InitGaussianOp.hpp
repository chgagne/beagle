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
 *  \file   Beagle/FltVec/InitGaussianOp.hpp
 *  \brief  Definition of the class FltVec::InitGaussianOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::FltVec::InitGaussianOp, the Gaussian initialization of float vectors.
 */

#ifndef Beagle_FltVec_InitGaussianOp_hpp
#define Beagle_FltVec_InitGaussianOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class InitGaussianOp Beagle/FltVec/InitGaussianOp.hpp "Beagle/FltVec/InitGaussianOp.hpp"
 *  \brief Initializes each individual with one float vector of Gaussian random values.
 *  \ingroup FltVecF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  An alternative to Beagle::FltVec::InitUniformOp, used in the bootstrap set in
 *  its place, when the initial population should be concentrated around a known
 *  point. Beagle::ES::Package makes it the default `InitializationOp` concept,
 *  and the CMA-ES initialization (Beagle::CMA::InitCMAFltVecOp) derives from it.
 *  Beagle::EC::InitializationOp::operate() calls initIndividual() for each
 *  individual that is not read from a seeds file.
 *
 *  \par Algorithm
 *  The individual's genotypes are replaced by one float vector, allocated
 *  through the factory's `Genotype` concept, of `fltvec.init.vectorsize`
 *  values. Value \e j is drawn from the normal distribution
 *  \f$\mathcal{N}(\mu_j, \sigma_j^2)\f$, with \f$\mu_j\f$ and \f$\sigma_j\f$
 *  the elements of `fltvec.initgauss.mean` and `fltvec.initgauss.stdev` for that
 *  position, then clamped to [`fltvec.initgauss.minvalue`,
 *  `fltvec.initgauss.maxvalue`] and rounded to the `fltvec.float.inc` grid (see
 *  \ref FltVecF). Clamping piles up the values that fall outside the bounds on
 *  the bounds themselves. The default bounds, \f$\pm\f$`DBL_MAX`, do not
 *  constrain the draw.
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
 *  | `fltvec.initgauss.mean` | DoubleArray | 0.0 | Mean \f$\mu\f$ of the draw, per position (see \ref FltVecF). |
 *  | `fltvec.initgauss.stdev` | DoubleArray | 1.0 | Standard deviation \f$\sigma\f$ of the draw, per position. |
 *  | `fltvec.initgauss.maxvalue` | DoubleArray | `DBL_MAX` | Upper bound of the initial values, per position. |
 *  | `fltvec.initgauss.minvalue` | DoubleArray | `-DBL_MAX` | Lower bound of the initial values, per position. |
 *  | `fltvec.float.inc` | DoubleArray | 0.0 | Grid step, per position; 0 for none. |
 *  Also uses `ec.repro.prob` (or the key given to the constructor), `ec.pop.size`
 *  and `ec.init.seedsfile`, see Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-InitGaussianOp/>
 *  \endcode
 *  The optional attribute `repropb` gives the key of the reproduction
 *  probability (see Beagle::EC::InitializationOp).
 *
 *  \par Threading and life cycle
 *  Initialization runs on one thread, deme after deme, and draws from the
 *  system's randomizer.
 *
 *  \sa Beagle::FltVec::InitGaussianQROp, Beagle::FltVec::InitUniformOp,
 *      Beagle::FltVec::FloatVector
 */
class InitGaussianOp : public EC::InitializationOp
{

public:

	//! FltVec::InitGaussianOp allocator type.
	typedef AllocatorT<InitGaussianOp, EC::InitializationOp::Alloc>
		Alloc;
	//! FltVec::InitGaussianOp handle type.
	typedef PointerT<InitGaussianOp, EC::InitializationOp::Handle>
		Handle;
	//! FltVec::InitGaussianOp bag type.
	typedef ContainerT<InitGaussianOp, EC::InitializationOp::Bag>
		Bag;

	explicit InitGaussianOp(unsigned int inFloatVectorSize = 0,
	                        std::string  inReproProbaName = "ec.repro.prob",
	                        std::string  inName = "FltVec-InitGaussianOp");
	//! Destructor.
	virtual ~InitGaussianOp()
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

	DoubleArray::Handle mMaxInitValue;     //!< Upper bounds of the initial values, `fltvec.initgauss.maxvalue`.
	DoubleArray::Handle mMinInitValue;     //!< Lower bounds of the initial values, `fltvec.initgauss.minvalue`.
	DoubleArray::Handle mIncValue;         //!< Grid steps, `fltvec.float.inc`.
	DoubleArray::Handle mMean;             //!< Means of the draw, `fltvec.initgauss.mean`.
	DoubleArray::Handle mStdev;            //!< Standard deviations of the draw, `fltvec.initgauss.stdev`.
	UInt::Handle        mFloatVectorSize;  //!< Vector size (`fltvec.init.vectorsize` after registerParams()).
};

}
}

#endif // Beagle_FltVec_InitGaussianOp_hpp
