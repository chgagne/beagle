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
 *  \file   Beagle/FltVec/CrossoverUniformOp.hpp
 *  \brief  Definition of the class FltVec::CrossoverUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau *
 *  Declares Beagle::FltVec::CrossoverUniformOp, the uniform crossover of float vectors.
 */

#ifndef Beagle_FltVec_CrossoverUniformOp_hpp
#define Beagle_FltVec_CrossoverUniformOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec/FloatVector.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class CrossoverUniformOp Beagle/FltVec/CrossoverUniformOp.hpp "Beagle/FltVec/CrossoverUniformOp.hpp"
 *  \brief Uniform crossover of float vectors: the parents exchange each value independently.
 *  \ingroup FltVecF
 *  \ingroup Op
 *
 *  This class is Beagle::EC::CrossoverUniformOpT for Beagle::FltVec::FloatVector, with the
 *  FltVec keys and factory name. Pairing, the mating probability, fitness
 *  invalidation and History come from Beagle::EC::CrossoverOp; it works as a
 *  deme operator or as a breeder with two parents. The values are only moved
 *  between the parents, so they stay within the bounds and on the grid that
 *  they were on (see \ref FltVecF); nothing is checked.
 *
 *  \par Algorithm
 *  For each position of the shorter of the two vectors, a uniform draw decides
 *  whether the two values are exchanged, with probability
 *  `fltvec.cxunif.distribprob`; values past the shorter length stay in place.
 *  Each pair of vectors of two individuals with several vectors is crossed the
 *  same way. See Beagle::EC::CrossoverUniformOpT.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.cxunif.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  | `fltvec.cxunif.distribprob` | Double | 0.5 | Probability of exchanging each value. |
 *  Both keys are constructor arguments; the XML attributes `matingpb` and
 *  `distrpb` replace them.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-CrossoverUniformOp/>
 *  <FltVec-CrossoverUniformOp matingpb="my.cx.prob" distrpb="my.cx.distrib"/>
 *  \endcode
 *
 *  \sa Beagle::EC::CrossoverUniformOpT, Beagle::FltVec::CrossoverBlendOp,
 *      Beagle::FltVec::CrossoverSBXOp
 */
class CrossoverUniformOp : public EC::CrossoverUniformOpT<FltVec::FloatVector>
{

public:

	//! FltVec::CrossoverUniformOp allocator type.
	typedef AllocatorT<CrossoverUniformOp, EC::CrossoverUniformOpT<FltVec::FloatVector>::Alloc>
		Alloc;
	//! FltVec::CrossoverUniformOp handle type.
	typedef PointerT<CrossoverUniformOp, EC::CrossoverUniformOpT<FltVec::FloatVector>::Handle>
		Handle;
	//! FltVec::CrossoverUniformOp bag type.
	typedef ContainerT<CrossoverUniformOp, EC::CrossoverUniformOpT<FltVec::FloatVector>::Bag>
		Bag;

	/*!
	 *  \brief Constructs a uniform crossover of float vectors.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inDistribPbName Register key of the probability of exchanging each value.
	 *  \param inName Name of the operator, used as its XML tag and in the factory.
	 */
	explicit CrossoverUniformOp(std::string inMatingPbName = "fltvec.cxunif.prob",
	                            std::string inDistribPbName = "fltvec.cxunif.distribprob",
	                            std::string inName = "FltVec-CrossoverUniformOp") :
		EC::CrossoverUniformOpT<FltVec::FloatVector>(inMatingPbName, inDistribPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverUniformOp()
	{ }
};

}
}

#endif // Beagle_FltVec_CrossoverUniformOp_hpp
