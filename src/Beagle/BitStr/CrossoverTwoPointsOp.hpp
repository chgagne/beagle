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
 *  \file   Beagle/BitStr/CrossoverTwoPointsOp.hpp
 *  \brief  Definition of the class BitStr::CrossoverTwoPointsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BitStr::CrossoverTwoPointsOp, the two-point crossover of bit strings.
 */


#ifndef Beagle_BitStr_CrossoverTwoPointsOp_hpp
#define Beagle_BitStr_CrossoverTwoPointsOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr/BitString.hpp"


namespace Beagle
{
namespace BitStr
{

/*!
 *  \class CrossoverTwoPointsOp Beagle/BitStr/CrossoverTwoPointsOp.hpp "Beagle/BitStr/CrossoverTwoPointsOp.hpp"
 *  \brief Two-point crossover of bit strings: the two parents exchange the bits between two cut points.
 *  \ingroup BitStrF
 *  \ingroup Op
 *
 *  This class is Beagle::EC::CrossoverTwoPointsOpT for Beagle::BitStr::BitString, with the
 *  BitStr key and factory name. Pairing, the mating probability, fitness
 *  invalidation and History come from Beagle::EC::CrossoverOp; it works as a
 *  deme operator or as a breeder with two parents.
 *
 *  \par Algorithm
 *  Two distinct cut points are drawn in [1, \e n], where \e n is the length of
 *  the shorter string, and the bits between them are exchanged; with \e n < 2
 *  the pair is left unchanged. Details, including individuals with several bit
 *  strings, are in Beagle::EC::CrossoverTwoPointsOpT.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `bitstr.cx2p.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor's first argument; the XML attribute `matingpb`
 *  replaces it.
 *
 *  \par XML
 *  \code{.xml}
 *  <BitStr-CrossoverTwoPointsOp/>
 *  <BitStr-CrossoverTwoPointsOp matingpb="my.cx.prob"/>
 *  \endcode
 *
 *  \sa Beagle::EC::CrossoverTwoPointsOpT, Beagle::BitStr::CrossoverUniformOp
 */
class CrossoverTwoPointsOp : public EC::CrossoverTwoPointsOpT<BitStr::BitString>
{

public:

	//! BitStr::CrossoverTwoPointsOp allocator type.
	typedef AllocatorT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<BitStr::BitString>::Alloc>
		Alloc;
	//! BitStr::CrossoverTwoPointsOp handle type.
	typedef PointerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<BitStr::BitString>::Handle>
		Handle;
	//! BitStr::CrossoverTwoPointsOp bag type.
	typedef ContainerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<BitStr::BitString>::Bag>
		Bag;

	/*!
	 *  \brief Constructs a two-point crossover of bit strings.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inName Name of the operator, used as its XML tag and in the factory.
	 */
	explicit CrossoverTwoPointsOp(std::string inMatingPbName = "bitstr.cx2p.prob",
	                              std::string inName = "BitStr-CrossoverTwoPointsOp") :
		EC::CrossoverTwoPointsOpT<BitStr::BitString>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverTwoPointsOp()
	{ }
};

}
}

#endif // Beagle_BitStr_CrossoverTwoPointsOp_hpp
