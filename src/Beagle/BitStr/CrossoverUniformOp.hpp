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
 *  \file   Beagle/BitStr/CrossoverUniformOp.hpp
 *  \brief  Definition of the class BitStr::CrossoverUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BitStr::CrossoverUniformOp, the uniform crossover of bit strings.
 */


#ifndef Beagle_BitStr_CrossoverUniformOp_hpp
#define Beagle_BitStr_CrossoverUniformOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr/BitString.hpp"


namespace Beagle
{
namespace BitStr
{


/*!
 *  \class CrossoverUniformOp Beagle/BitStr/CrossoverUniformOp.hpp "Beagle/BitStr/CrossoverUniformOp.hpp"
 *  \brief Uniform crossover of bit strings: the parents exchange each bit independently.
 *  \ingroup BitStrF
 *  \ingroup Op
 *
 *  This class is Beagle::EC::CrossoverUniformOpT for Beagle::BitStr::BitString,
 *  with the BitStr keys and factory name. Pairing, the mating probability,
 *  fitness invalidation and History come from Beagle::EC::CrossoverOp; it works
 *  as a deme operator or as a breeder with two parents. Beagle::BitStr::Package
 *  makes it the default `CrossoverOp` concept.
 *
 *  \par Algorithm
 *  For each position of the shorter of the two strings, a uniform draw decides
 *  whether the two bits are exchanged, with probability
 *  `bitstr.cxunif.distribprob`; bits past the shorter length stay in place.
 *  Each pair of strings of two individuals with several strings is crossed the
 *  same way. See Beagle::EC::CrossoverUniformOpT.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `bitstr.cxunif.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  | `bitstr.cxunif.distribprob` | Double | 0.5 | Probability of exchanging each bit. |
 *  Both keys are constructor arguments; the XML attributes `matingpb` and
 *  `distrpb` replace them.
 *
 *  \par XML
 *  \code{.xml}
 *  <BitStr-CrossoverUniformOp/>
 *  <BitStr-CrossoverUniformOp matingpb="my.cx.prob" distrpb="my.cx.distrib"/>
 *  \endcode
 *
 *  \sa Beagle::EC::CrossoverUniformOpT, Beagle::BitStr::CrossoverOnePointOp,
 *      Beagle::BitStr::CrossoverTwoPointsOp
 */
class CrossoverUniformOp : public EC::CrossoverUniformOpT<BitStr::BitString>
{

public:

	//! BitStr::CrossoverUniformOp allocator type.
	typedef AllocatorT<CrossoverUniformOp, EC::CrossoverUniformOpT<BitStr::BitString>::Alloc>
		Alloc;
	//! BitStr::CrossoverUniformOp handle type.
	typedef PointerT<CrossoverUniformOp, EC::CrossoverUniformOpT<BitStr::BitString>::Handle>
		Handle;
	//! BitStr::CrossoverUniformOp bag type.
	typedef ContainerT<CrossoverUniformOp, EC::CrossoverUniformOpT<BitStr::BitString>::Bag>
		Bag;

	/*!
	 *  \brief Constructs a uniform crossover of bit strings.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inDistribPbName Register key of the probability of exchanging each bit.
	 *  \param inName Name of the operator, used as its XML tag and in the factory.
	 */
	explicit CrossoverUniformOp(std::string inMatingPbName = "bitstr.cxunif.prob",
	                            std::string inDistribPbName = "bitstr.cxunif.distribprob",
	                            std::string inName = "BitStr-CrossoverUniformOp") :
		EC::CrossoverUniformOpT<BitStr::BitString>(inMatingPbName, inDistribPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverUniformOp()
	{ }
};

}
}

#endif // Beagle_BitStr_CrossoverUniformOp_hpp
