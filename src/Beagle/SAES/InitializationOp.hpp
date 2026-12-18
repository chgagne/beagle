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
 *  \file   Beagle/SAES/InitializationOp.hpp
 *  \brief  Definition of the class SAES::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::SAES::InitializationOp, the random initialization of SA-ES
 *  individuals.
 */

#ifndef Beagle_SAES_InitializationOp_hpp
#define Beagle_SAES_InitializationOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \class InitializationOp Beagle/SAES/InitializationOp.hpp "Beagle/SAES/InitializationOp.hpp"
 *  \brief Initializes each SA-ES individual with one Beagle::SAES::PairVector of
 *    Gaussian values and fixed initial strategies.
 *  \ingroup SAESF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  InitializationOp implements initIndividual(); filling the deme to
 *  `ec.pop.size`, seeding from a file and the use as a breeder come from
 *  Beagle::EC::InitializationOp. It is the `InitializationOp` concept of the
 *  SA-ES package.
 *
 *  \par Algorithm
 *  Each individual gets a single genotype, made by the factory's `Genotype`
 *  concept (which must be a Beagle::SAES::PairVector), of `saes.init.vectorsize`
 *  pairs. For pair \e i, with \f$\mu_i\f$ the \e i-th element of
 *  `saes.init.mean` and \f$s_i\f$ the \e i-th element of `saes.init.strategy`:
 *  \f[ x_i \sim N(\mu_i, s_i^2), \quad
 *      x_i \leftarrow \min(\max(x_i, \mathrm{min}_i), \mathrm{max}_i), \quad
 *      \sigma_i = s_i, \f]
 *  where \f$\mathrm{min}_i\f$ and \f$\mathrm{max}_i\f$ come from
 *  `saes.value.min` and `saes.value.max`: the initial step size is also the
 *  spread of the initial values around the mean. Each of the four array
 *  parameters can hold one value per dimension or fewer; a dimension beyond the
 *  end of an array uses its last element, so a single value applies to every
 *  dimension. The draws use the system's randomizer, one per pair.
 *
 *  \par
 *  A vector size of 0, or an empty bound, mean or strategy array, throws a
 *  Beagle::ValidationException (since 4.0 in every build; before, only Debug
 *  builds reported a size of 0, and other builds made individuals with an
 *  empty genotype).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `saes.init.vectorsize` | UInt | 0, see below | Number of pairs of each new genotype. |
 *  | `saes.init.mean` | DoubleArray | 0.0 | Mean \f$\mu_i\f$ of the initial values. |
 *  | `saes.init.strategy` | DoubleArray | 1.0 | Initial strategy \f$s_i\f$, also the standard deviation of the initial values. |
 *  | `saes.value.max` | DoubleArray | DBL_MAX | Upper bound of the values. |
 *  | `saes.value.min` | DoubleArray | -DBL_MAX | Lower bound of the values. |
 *  The default of `saes.init.vectorsize` is the size given to the constructor,
 *  unless Beagle::SAES::Package set another default (the size given to its own
 *  constructor), which takes precedence. `saes.value.max` and `saes.value.min`
 *  are shared with Beagle::SAES::MutationOp. The operator also uses
 *  `ec.repro.prob`, `ec.pop.size` and `ec.init.seedsfile`, see
 *  Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  The element has an optional attribute `repropb`, the register key of the
 *  reproduction probability (default `ec.repro.prob`), read by
 *  Beagle::EC::InitializationOp:
 *  \code{.xml}
 *  <SAES-InitializationOp/>
 *  \endcode
 *
 *  \sa Beagle::SAES::InitializationQROp, Beagle::SAES::PairVector,
 *      Beagle::EC::InitializationOp
 */
class InitializationOp : public EC::InitializationOp
{

public:

	//! SAES::InitializationOp allocator type.
	typedef AllocatorT<InitializationOp, EC::InitializationOp::Alloc>
		Alloc;
	//! SAES::InitializationOp handle type.
	typedef PointerT<InitializationOp, EC::InitializationOp::Handle>
		Handle;
	//! SAES::InitializationOp bag type.
	typedef ContainerT<InitializationOp, EC::InitializationOp::Bag>
		Bag;

	explicit InitializationOp(unsigned int inVectorSize = 0,
	                          std::string  inReproProbaName = "ec.repro.prob",
	                          std::string  inName = "SAES-InitializationOp");
	//! Destructor.
	virtual ~InitializationOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void initIndividual(Individual& outIndividual, Context& ioContext);

	/*!
	 *  \brief Returns the number of pairs of new genotypes.
	 *  \return The value of `saes.init.vectorsize` once registerParams() has
	 *    run, the constructor's size before.
	 */
	unsigned int getVectorSize() const
	{
		Beagle_StackTraceBeginM();
		return mVectorSize->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the number of pairs of new genotypes.
	 *  \param inVectorSize New number of pairs.
	 *
	 *  After registerParams(), this changes the register entry
	 *  `saes.init.vectorsize`, shared by every operator that reads it.
	 */
	void setVectorSize(unsigned int inVectorSize)
	{
		Beagle_StackTraceBeginM();
		mVectorSize->getWrappedValue() = inVectorSize;
		Beagle_StackTraceEndM();
	}

protected:

	DoubleArray::Handle mMaxValue;           //!< Upper bounds of the values (`saes.value.max`).
	DoubleArray::Handle mMinValue;           //!< Lower bounds of the values (`saes.value.min`).
	DoubleArray::Handle mMeanInitValue;      //!< Means of the initial values (`saes.init.mean`).
	DoubleArray::Handle mInitStrategyValue;  //!< Initial strategies (`saes.init.strategy`).
	UInt::Handle        mVectorSize;         //!< Number of pairs (`saes.init.vectorsize` after registerParams()).
};

}
}

#endif // Beagle_SAES_InitializationOp_hpp
