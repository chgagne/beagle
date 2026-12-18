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
 *  \file   Beagle/GP/MutationEphemeralDoubleOp.hpp
 *  \brief  Definition and implementation of the class GP::MutationEphemeralDoubleOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::MutationEphemeralDoubleOp, the ephemeral mutation for
 *  Double constants.
 */

#ifndef Beagle_GP_MutationEphemeralDoubleOp_hpp
#define Beagle_GP_MutationEphemeralDoubleOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/MutationOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Individual.hpp"
#include "Beagle/GP/EphemeralT.hpp"
#include "Beagle/GP/MutationEphemeralOpT.hpp"

namespace Beagle
{
namespace GP
{


/*!
 *  \class MutationEphemeralDoubleOp Beagle/GP/MutationEphemeralDoubleOp.hpp "Beagle/GP/MutationEphemeralDoubleOp.hpp"
 *  \brief Ephemeral mutation of Double constants: replaces one constant of an
 *    individual by a newly drawn one.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  Beagle::GP::MutationEphemeralOpT for Beagle::Double, with its own register keys
 *  so that it can be used next to another ephemeral mutation. Its factory name is
 *  `GP-MutationEphemeralDoubleOp` (since 4.0). With the default primitive name `E`,
 *  it mutates the constants of Beagle::GP::EphemeralDouble, each new value drawn
 *  uniformly in [-1, 1). See Beagle::GP::MutationEphemeralOpT for the algorithm and
 *  the XML attributes.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.mutephdbl.indpb` | Double | 0.05 | Probability that an individual is mutated. |
 *  | `gp.mutephdbl.primit` | String | E | Name of the ephemeral primitive whose values are mutated. |
 *  The keys are the constructor's arguments, or the XML attributes `mutationpb`
 *  and `primitname`.
 *
 *  \sa Beagle::GP::MutationEphemeralOpT, Beagle::GP::EphemeralDouble
 */
class MutationEphemeralDoubleOp : public Beagle::GP::MutationEphemeralOpT<Double>
{

public:

	//! GP::MutationEphemeralDoubleOp allocator type.
	typedef AllocatorT<MutationEphemeralDoubleOp, Beagle::GP::MutationEphemeralOpT<Double>::Alloc>
		Alloc;
	//! GP::MutationEphemeralDoubleOp handle type.
	typedef PointerT<MutationEphemeralDoubleOp, Beagle::GP::MutationEphemeralOpT<Double>::Handle>
		Handle;
	//! GP::MutationEphemeralDoubleOp bag type.
	typedef ContainerT<MutationEphemeralDoubleOp, Beagle::GP::MutationEphemeralOpT<Double>::Bag>
		Bag;

	/*!
	 *  \brief Constructs an ephemeral mutation operator for Double constants.
	 *  \param inMutationPbName Register key of the mutation probability.
	 *  \param inEphemeralNameParamName Register key of the name of the mutated
	 *    ephemeral primitive.
	 *  \param inName Name of the operator, used as its XML tag.
	 */
	explicit MutationEphemeralDoubleOp(std::string inMutationPbName = "gp.mutephdbl.indpb",
	                                   std::string inEphemeralNameParamName = "gp.mutephdbl.primit",
	                                   std::string inName = "GP-MutationEphemeralDoubleOp") :
		Beagle::GP::MutationEphemeralOpT<Double>(inMutationPbName, inEphemeralNameParamName, inName)
	{ }

	//! Destructor.
	virtual ~MutationEphemeralDoubleOp()
	{ }
};

}
}


#endif // Beagle_GP_MutationEphemeralDoubleOp_hpp
