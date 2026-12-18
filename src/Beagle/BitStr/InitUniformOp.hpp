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
 *  \file   Beagle/BitStr/InitUniformOp.hpp
 *  \brief  Definition of the class BitStr::InitUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BitStr::InitUniformOp, the default initialization of bit strings.
 */


#ifndef Beagle_BitStr_InitUniformOp_hpp
#define Beagle_BitStr_InitUniformOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{
namespace BitStr
{


/*!
 *  \class InitUniformOp Beagle/BitStr/InitUniformOp.hpp "Beagle/BitStr/InitUniformOp.hpp"
 *  \brief Initializes each individual with one bit string of independent random bits.
 *  \ingroup BitStrF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  The default `InitializationOp` concept of Beagle::BitStr::Package, used in
 *  the bootstrap set. Beagle::EC::InitializationOp::operate() resizes each deme
 *  to its `ec.pop.size`, reads the seeds file if one is given, and calls
 *  initIndividual() for every other individual; this class implements
 *  initIndividual().
 *
 *  \par Algorithm
 *  The individual's genotypes are replaced by one bit string, allocated through
 *  the factory's `Genotype` concept, of `bitstr.init.numberbits` bits. Each bit
 *  is set to 1 if a uniform draw in [0, 1) is smaller than `bitstr.init.bitpb`,
 *  to 0 otherwise. With the default 0.5 every string is equally likely; the
 *  number of ones then follows a binomial distribution centred on half the
 *  length (compare Beagle::BitStr::InitRampedOp).
 *
 *  \par
 *  The string length is `bitstr.init.numberbits`. Its default is the
 *  constructor argument, unless Beagle::BitStr::Package set another one
 *  (`new BitStr::Package(100)`), which wins because the package runs before the
 *  operators register their parameters. All the bit string initialization
 *  operators of a System share this key.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `bitstr.init.numberbits` | UInt | constructor argument (0) | Length of the strings; must not be 0 (checked in Debug builds only; Release builds create empty strings). |
 *  | `bitstr.init.bitpb` | Float | 0.5 | Probability that each bit is 1; 0 gives all zeros, 1 all ones. |
 *  Also uses `ec.repro.prob` (or the key given to the constructor), `ec.pop.size`
 *  and `ec.init.seedsfile`, see Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  \code{.xml}
 *  <BitStr-InitUniformOp/>
 *  \endcode
 *  The optional attribute `repropb` gives the key of the reproduction
 *  probability (see Beagle::EC::InitializationOp).
 *
 *  \par Threading and life cycle
 *  registerParams() runs in Beagle::Evolver::initialize(), after the packages are
 *  configured. Initialization runs on one thread, deme after deme, and draws
 *  from the system's randomizer.
 *
 *  \sa Beagle::BitStr::InitRampedOp, Beagle::BitStr::BitString
 */
class InitUniformOp : public EC::InitializationOp
{

public:

	//! BitStr::InitUniformOp allocator type.
	typedef AllocatorT<InitUniformOp, EC::InitializationOp::Alloc>
		Alloc;
	//! BitStr::InitUniformOp handle type.
	typedef PointerT<InitUniformOp, EC::InitializationOp::Handle>
		Handle;
	//! BitStr::InitUniformOp bag type.
	typedef ContainerT<InitUniformOp, EC::InitializationOp::Bag>
		Bag;

	explicit InitUniformOp(unsigned int inNumberBits = 0,
	                       std::string  inReproProbaName = "ec.repro.prob",
	                       std::string  inName = "BitStr-InitUniformOp");
	//! Destructor.
	virtual ~InitUniformOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void initIndividual(Individual& outIndividual, Context& ioContext);

	/*!
	 *  \brief Returns the length of the strings this operator creates.
	 *  \return The value of `bitstr.init.numberbits` once registerParams() has run,
	 *    the constructor argument before.
	 */
	unsigned int getNumberBits() const
	{
		Beagle_StackTraceBeginM();
		return mNumberBits->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the length of the strings this operator creates.
	 *  \param inNumberBits Number of bits.
	 *
	 *  After registerParams(), this changes the register entry
	 *  `bitstr.init.numberbits`, shared with the other operators that read it.
	 *  Before, it changes the value the operator will register as the key's
	 *  default (unless the key is already registered or the package set its
	 *  default).
	 */
	void setNumberBits(unsigned int inNumberBits)
	{
		Beagle_StackTraceBeginM();
		mNumberBits->getWrappedValue() = inNumberBits;
		Beagle_StackTraceEndM();
	}

protected:

	UInt::Handle  mNumberBits;   //!< Length of the strings (`bitstr.init.numberbits` after registerParams()).
	Float::Handle mBitOneProba;  //!< Probability that a bit is 1 (`bitstr.init.bitpb`); NULL before registerParams().
};

}
}

#endif // Beagle_BitStr_InitUniformOp_hpp
