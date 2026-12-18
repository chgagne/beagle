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
 *  \file   Beagle/BitStr/CrossoverOnePointOp.hpp
 *  \brief  Definition of the class BitStr::CrossoverOnePointOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BitStr::CrossoverOnePointOp, the one-point crossover of bit strings.
 */


#ifndef Beagle_BitStr_CrossoverOnePointOp_hpp
#define Beagle_BitStr_CrossoverOnePointOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr/BitString.hpp"


namespace Beagle
{
namespace BitStr
{

/*!
 *  \class CrossoverOnePointOp Beagle/BitStr/CrossoverOnePointOp.hpp "Beagle/BitStr/CrossoverOnePointOp.hpp"
 *  \brief One-point crossover of bit strings: the two parents exchange the bits before a cut point.
 *  \ingroup BitStrF
 *  \ingroup Op
 *
 *  This class is Beagle::EC::CrossoverOnePointOpT for Beagle::BitStr::BitString, with the
 *  BitStr key and factory name. Pairing, the mating probability, fitness
 *  invalidation and History come from Beagle::EC::CrossoverOp; it works as a
 *  deme operator or as a breeder with two parents.
 *
 *  \par Algorithm
 *  A cut point \e c is drawn uniformly in [1, \e n - 1], where \e n is the
 *  length of the shorter string, and the bits 0 to \e c - 1 are exchanged; with
 *  \e n < 2 the pair is left unchanged. Individuals with several bit strings are
 *  cut in the concatenation of their strings. Details and an example are in
 *  Beagle::EC::CrossoverOnePointOpT.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `bitstr.cx1p.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor's first argument; the XML attribute `matingpb`
 *  replaces it.
 *
 *  \par XML
 *  \code{.xml}
 *  <BitStr-CrossoverOnePointOp/>
 *  <BitStr-CrossoverOnePointOp matingpb="my.cx.prob"/>
 *  \endcode
 *
 *  \sa Beagle::EC::CrossoverOnePointOpT, Beagle::BitStr::CrossoverUniformOp
 */
class CrossoverOnePointOp : public EC::CrossoverOnePointOpT<BitStr::BitString>
{

public:

	//! BitStr::CrossoverOnePointOp allocator type.
	typedef AllocatorT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<BitStr::BitString>::Alloc>
		Alloc;
	//! BitStr::CrossoverOnePointOp handle type.
	typedef PointerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<BitStr::BitString>::Handle>
		Handle;
	//! BitStr::CrossoverOnePointOp bag type.
	typedef ContainerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<BitStr::BitString>::Bag>
		Bag;

	/*!
	 *  \brief Constructs a one-point crossover of bit strings.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inName Name of the operator, used as its XML tag and in the factory.
	 */
	explicit CrossoverOnePointOp(std::string inMatingPbName = "bitstr.cx1p.prob",
	                             std::string inName = "BitStr-CrossoverOnePointOp") :
		EC::CrossoverOnePointOpT<BitStr::BitString>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverOnePointOp()
	{ }
};

}
}

#endif // Beagle_BitStr_CrossoverOnePointOp_hpp
