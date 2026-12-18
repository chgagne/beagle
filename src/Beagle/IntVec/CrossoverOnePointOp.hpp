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
 *  \file   Beagle/IntVec/CrossoverOnePointOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverOnePointOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::CrossoverOnePointOp, the one-point crossover of
 *  integer vectors.
 */

#ifndef Beagle_IntVec_CrossoverOnePointOp_hpp
#define Beagle_IntVec_CrossoverOnePointOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace IntVec
{

/*!
 *  \class CrossoverOnePointOp Beagle/IntVec/CrossoverOnePointOp.hpp "Beagle/IntVec/CrossoverOnePointOp.hpp"
 *  \brief One-point crossover of integer vectors.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  Beagle::EC::CrossoverOnePointOpT applied to Beagle::IntVec::IntegerVector,
 *  with the key `intvec.cx1p.prob` (Double, default 0.3) for the mating
 *  probability; the algorithm, XML and threading are described there. It is
 *  meant for integer values: on permutations of indices the offspring are in
 *  general not permutations.
 *
 *  \sa Beagle::IntVec::CrossoverTwoPointsOp, Beagle::IntVec::CrossoverUniformOp
 */
class CrossoverOnePointOp : public EC::CrossoverOnePointOpT<IntegerVector>
{

public:

	//! IntVec::CrossoverOnePointOp allocator type.
	typedef AllocatorT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<IntegerVector>::Alloc>
		Alloc;
	//! IntVec::CrossoverOnePointOp handle type.
	typedef PointerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<IntegerVector>::Handle>
		Handle;
	//! IntVec::CrossoverOnePointOp bag type.
	typedef ContainerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<IntegerVector>::Bag>
		Bag;

	/*!
	 *  \brief Constructs an integer vector one-point crossover operator.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inName Name of the operator, used as its XML tag.
	 */
	explicit CrossoverOnePointOp(std::string inMatingPbName = "intvec.cx1p.prob",
	                             std::string inName = "IntVec-CrossoverOnePointOp") :
		EC::CrossoverOnePointOpT<IntVec::IntegerVector>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverOnePointOp()
	{ }
};

}
}

#endif // Beagle_IntVec_CrossoverOnePointOp_hpp
