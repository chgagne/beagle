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
 *  \file   Beagle/IntVec/CrossoverTwoPointsOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverTwoPointsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::CrossoverTwoPointsOp, the two-point crossover of
 *  integer vectors.
 */

#ifndef Beagle_IntVec_CrossoverTwoPointsOp_hpp
#define Beagle_IntVec_CrossoverTwoPointsOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace IntVec
{


/*!
 *  \class CrossoverTwoPointsOp Beagle/IntVec/CrossoverTwoPointsOp.hpp "Beagle/IntVec/CrossoverTwoPointsOp.hpp"
 *  \brief Two-point crossover of integer vectors.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  Beagle::EC::CrossoverTwoPointsOpT applied to Beagle::IntVec::IntegerVector,
 *  with the key `intvec.cx2p.prob` (Double, default 0.3) for the mating
 *  probability; the algorithm, XML and threading are described there. It is
 *  meant for integer values: on permutations of indices the offspring are in
 *  general not permutations.
 *
 *  \sa Beagle::IntVec::CrossoverOnePointOp, Beagle::IntVec::CrossoverUniformOp
 */
class CrossoverTwoPointsOp : public EC::CrossoverTwoPointsOpT<IntegerVector>
{

public:

	//! IntVec::CrossoverTwoPointsOp allocator type.
	typedef AllocatorT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<IntegerVector>::Alloc>
		Alloc;
	//! IntVec::CrossoverTwoPointsOp handle type.
	typedef PointerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<IntegerVector>::Handle>
		Handle;
	//! IntVec::CrossoverTwoPointsOp bag type.
	typedef ContainerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<IntegerVector>::Bag>
		Bag;

	/*!
	 *  \brief Constructs an integer vector two-point crossover operator.
	 *  \param inMatingPbName Register key of the mating probability.
	 *  \param inName Name of the operator, used as its XML tag.
	 */
	explicit CrossoverTwoPointsOp(std::string inMatingPbName = "intvec.cx2p.prob",
	                              std::string inName = "IntVec-CrossoverTwoPointsOp") :
		EC::CrossoverTwoPointsOpT<IntegerVector>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverTwoPointsOp()
	{ }
};

}
}

#endif // Beagle_IntVec_CrossoverTwoPointsOp_hpp
