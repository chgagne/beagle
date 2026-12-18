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
 *  \file   Beagle/FltVec/CrossoverOnePointOp.hpp
 *  \brief  Definition of the class FltVec::CrossoverOnePointOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau *
 *  Declares Beagle::FltVec::CrossoverOnePointOp, the one-point crossover of float vectors.
 */

#ifndef Beagle_FltVec_CrossoverOnePointOp_hpp
#define Beagle_FltVec_CrossoverOnePointOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec/FloatVector.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class CrossoverOnePointOp Beagle/FltVec/CrossoverOnePointOp.hpp "Beagle/FltVec/CrossoverOnePointOp.hpp"
 *  \brief One-point crossover of float vectors: the two parents exchange the values before a cut point.
 *  \ingroup FltVecF
 *  \ingroup Op
 *
 *  This class is Beagle::EC::CrossoverOnePointOpT for Beagle::FltVec::FloatVector, with the
 *  FltVec keys and factory name. Pairing, the mating probability, fitness
 *  invalidation and History come from Beagle::EC::CrossoverOp; it works as a
 *  deme operator or as a breeder with two parents. The values are only moved
 *  between the parents, so they stay within the bounds and on the grid that
 *  they were on (see \ref FltVecF); nothing is checked.
 *
 *  \par Algorithm
 *  A cut point \e c is drawn uniformly in [1, \e n - 1], where \e n is the
 *  length of the shorter vector, and the values 0 to \e c - 1 are exchanged;
 *  with \e n < 2 the pair is left unchanged. Individuals with several vectors
 *  are cut in the concatenation of their vectors. Details and an example are in
 *  Beagle::EC::CrossoverOnePointOpT.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.cx1p.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor's first argument; the XML attribute `matingpb`
 *  replaces it.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-CrossoverOnePointOp/>
 *  <FltVec-CrossoverOnePointOp matingpb="my.cx.prob"/>
 *  \endcode
 *
 *  \sa Beagle::EC::CrossoverOnePointOpT, Beagle::FltVec::CrossoverBlendOp,
 *      Beagle::FltVec::CrossoverSBXOp
 */
class CrossoverOnePointOp : public EC::CrossoverOnePointOpT<FltVec::FloatVector>
{

public:

	//! FltVec::CrossoverOnePointOp allocator type.
	typedef AllocatorT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<FltVec::FloatVector>::Alloc>
		Alloc;
	//! FltVec::CrossoverOnePointOp handle type.
	typedef PointerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<FltVec::FloatVector>::Handle>
		Handle;
	//! FltVec::CrossoverOnePointOp bag type.
	typedef ContainerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<FltVec::FloatVector>::Bag>
		Bag;

	/*!
	 *  \brief Constructs a one-point crossover of float vectors.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inName Name of the operator, used as its XML tag and in the factory.
	 */
	explicit CrossoverOnePointOp(std::string inMatingPbName = "fltvec.cx1p.prob",
	                             std::string inName = "FltVec-CrossoverOnePointOp") :
		EC::CrossoverOnePointOpT<FltVec::FloatVector>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverOnePointOp()
	{ }
};

}
}

#endif // Beagle_FltVec_CrossoverOnePointOp_hpp
