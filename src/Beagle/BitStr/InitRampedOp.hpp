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
 *  \file   Beagle/BitStr/InitRampedOp.hpp
 *  \brief  Definition of the class BitStr::InitRampedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BitStr::InitRampedOp, the ramped initialization of bit strings.
 */


#ifndef Beagle_BitStr_InitRampedOp_hpp
#define Beagle_BitStr_InitRampedOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr/BitString.hpp"


namespace Beagle
{
namespace BitStr
{

/*!
 *  \class InitRampedOp Beagle/BitStr/InitRampedOp.hpp "Beagle/BitStr/InitRampedOp.hpp"
 *  \brief Initializes each individual with one bit string whose number of ones is uniformly distributed.
 *  \ingroup BitStrF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  An alternative to Beagle::BitStr::InitUniformOp, used in the bootstrap set in
 *  its place. With independent bits, the number of ones of an \e n-bit string
 *  follows a binomial distribution: almost every string has about \e n/2 ones,
 *  and strings with very few or very many ones practically never appear. This
 *  operator spreads the initial population over all the counts instead, which
 *  helps on problems whose optimum has an unbalanced number of ones.
 *  Beagle::EC::InitializationOp::operate() calls initIndividual() for each
 *  individual that is not read from a seeds file.
 *
 *  \par Algorithm
 *  The individual's genotypes are replaced by one bit string, allocated through
 *  the factory's `Genotype` concept, of \e n = `bitstr.init.numberbits` bits.
 *  -# The number of ones \e k is drawn uniformly in [0, \e n] (\e n + 1 values,
 *     all equally likely).
 *  -# The positions 0 to \e n - 1 are shuffled (Beagle::randomShuffle()) and the
 *     first \e k positions of the shuffled order are set to 1, the others to 0.
 *
 *  \par
 *  Every string with \e k ones is then equally likely, with probability
 *  \f$1 / ((n + 1) \binom{n}{k})\f$. The shuffle consumes random numbers even
 *  when \e k is 0 or \e n.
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
 *  Also uses `ec.repro.prob` (or the key given to the constructor), `ec.pop.size`
 *  and `ec.init.seedsfile`, see Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  \code{.xml}
 *  <BitStr-InitRampedOp/>
 *  \endcode
 *  The optional attribute `repropb` gives the key of the reproduction
 *  probability (see Beagle::EC::InitializationOp).
 *
 *  \par Threading and life cycle
 *  Initialization runs on one thread, deme after deme, and draws from the
 *  system's randomizer.
 *
 *  \sa Beagle::BitStr::InitUniformOp, Beagle::BitStr::BitString
 */
class InitRampedOp : public EC::InitializationOp
{

public:

	//! BitStr::InitRampedOp allocator type.
	typedef AllocatorT<InitRampedOp, EC::InitializationOp::Alloc>
		Alloc;
	//! BitStr::InitRampedOp handle type.
	typedef PointerT<InitRampedOp, EC::InitializationOp::Handle>
		Handle;
	//! BitStr::InitRampedOp bag type.
	typedef ContainerT<InitRampedOp, EC::InitializationOp::Bag>
		Bag;

	explicit InitRampedOp(unsigned int inNumberBits = 0,
	                      std::string  inReproProbaName = "ec.repro.prob",
	                      std::string  inName = "BitStr-InitRampedOp");
	//! Destructor.
	virtual ~InitRampedOp()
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

	UInt::Handle mNumberBits;   //!< Length of the strings (`bitstr.init.numberbits` after registerParams()).
};

}
}

#endif // Beagle_BitStr_InitRampedOp_hpp
