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
 *  \file   Beagle/IntVec/CrossoverUniformOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverUniformOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::CrossoverUniformOp, the uniform crossover of
 *  integer vectors.
 */

#ifndef Beagle_IntVec_CrossoverUniformOp_hpp
#define Beagle_IntVec_CrossoverUniformOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class CrossoverUniformOp Beagle/IntVec/CrossoverUniformOp.hpp "Beagle/IntVec/CrossoverUniformOp.hpp"
 *  \brief Uniform crossover of integer vectors, the default `CrossoverOp` of the IntVec package.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  Beagle::EC::CrossoverUniformOpT applied to Beagle::IntVec::IntegerVector; the
 *  algorithm, XML and threading are described there. It is meant for integer
 *  values: on permutations of indices the offspring are in general not
 *  permutations (use Beagle::IntVec::CrossoverUPMXOp, its counterpart for
 *  permutations).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.cxunif.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  | `intvec.cxunif.distribprob` | Double | 0.5 | Probability of exchanging each position. |
 *  Both keys are constructor arguments.
 *
 *  \sa Beagle::IntVec::CrossoverOnePointOp, Beagle::IntVec::CrossoverTwoPointsOp
 */
class CrossoverUniformOp : public EC::CrossoverUniformOpT<IntegerVector>
{

public:

	//! IntVec::CrossoverUniformOp allocator type.
	typedef AllocatorT<CrossoverUniformOp, EC::CrossoverUniformOpT<IntegerVector>::Alloc>
		Alloc;
	//! IntVec::CrossoverUniformOp handle type.
	typedef PointerT<CrossoverUniformOp, EC::CrossoverUniformOpT<IntegerVector>::Handle>
		Handle;
	//! IntVec::CrossoverUniformOp bag type.
	typedef ContainerT<CrossoverUniformOp, EC::CrossoverUniformOpT<IntegerVector>::Bag>
		Bag;

	/*!
	 *  \brief Constructs an integer vector uniform crossover operator.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inDistribPbName Register key of the distribution probability.
	 *  \param inName Name of the operator, used as its XML tag.
	 */
	explicit CrossoverUniformOp(std::string inMatingPbName = "intvec.cxunif.prob",
	                            std::string inDistribPbName = "intvec.cxunif.distribprob",
	                            std::string inName = "IntVec-CrossoverUniformOp") :
		EC::CrossoverUniformOpT<IntegerVector>(inMatingPbName, inDistribPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverUniformOp()
	{ }
};

}
}

#endif // Beagle_IntVec_CrossoverUniformOp_hpp
