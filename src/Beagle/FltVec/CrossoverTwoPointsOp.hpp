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
 *  \file   Beagle/FltVec/CrossoverTwoPointsOp.hpp
 *  \brief  Definition of the class FltVec::CrossoverTwoPointsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau *
 *  Declares Beagle::FltVec::CrossoverTwoPointsOp, the two-point crossover of float vectors.
 */

#ifndef Beagle_FltVec_CrossoverTwoPointsOp_hpp
#define Beagle_FltVec_CrossoverTwoPointsOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec/FloatVector.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class CrossoverTwoPointsOp Beagle/FltVec/CrossoverTwoPointsOp.hpp "Beagle/FltVec/CrossoverTwoPointsOp.hpp"
 *  \brief Two-point crossover of float vectors: the two parents exchange the values between two cut points.
 *  \ingroup FltVecF
 *  \ingroup Op
 *
 *  This class is Beagle::EC::CrossoverTwoPointsOpT for Beagle::FltVec::FloatVector,
 *  with the FltVec keys and factory name. Pairing, the mating probability, fitness
 *  invalidation and History come from Beagle::EC::CrossoverOp; it works as a deme
 *  operator or as a breeder with two parents. The values are only moved between the
 *  parents, so they stay within the bounds and on the grid that they were on (see
 *  \ref FltVecF); nothing is checked.
 *
 *  \par Algorithm
 *  Two distinct cut points are drawn in [1, \e n], where \e n is the length of
 *  the shorter vector, and the values between them are exchanged; with
 *  \e n < 2 the pair is left unchanged. Details, including individuals with
 *  several vectors, are in Beagle::EC::CrossoverTwoPointsOpT.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.cx2p.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor's first argument; the XML attribute `matingpb`
 *  replaces it.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-CrossoverTwoPointsOp/>
 *  <FltVec-CrossoverTwoPointsOp matingpb="my.cx.prob"/>
 *  \endcode
 *
 *  \sa Beagle::EC::CrossoverTwoPointsOpT, Beagle::FltVec::CrossoverBlendOp,
 *      Beagle::FltVec::CrossoverSBXOp
 */
class CrossoverTwoPointsOp : public EC::CrossoverTwoPointsOpT<FltVec::FloatVector>
{

public:

	//! FltVec::CrossoverTwoPointsOp allocator type.
	typedef AllocatorT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<FltVec::FloatVector>::Alloc>
		Alloc;
	//! GA::CrossoverTwoPointsOp handle type.
	typedef PointerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<FltVec::FloatVector>::Handle>
		Handle;
	//! GA::CrossoverTwoPointsOp bag type.
	typedef ContainerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<FltVec::FloatVector>::Bag>
		Bag;

	/*!
	 *  \brief Constructs a two-point crossover of float vectors.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inName Name of the operator, used as its XML tag and in the factory.
	 */
	explicit CrossoverTwoPointsOp(std::string inMatingPbName = "fltvec.cx2p.prob",
	                              std::string inName = "FltVec-CrossoverTwoPointsOp") :
		EC::CrossoverTwoPointsOpT<FltVec::FloatVector>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverTwoPointsOp()
	{ }
};

}
}

#endif // Beagle_FltVec_CrossoverTwoPointsOp_hpp
