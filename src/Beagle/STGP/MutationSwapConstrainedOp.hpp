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
 *  \file   Beagle/STGP/MutationSwapConstrainedOp.hpp
 *  \brief  Definition of the class STGP::MutationSwapConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::STGP::MutationSwapConstrainedOp, the swap (point) mutation
 *  that keeps the trees valid.
 */

#ifndef Beagle_STGP_MutationSwapConstrainedOp_hpp
#define Beagle_STGP_MutationSwapConstrainedOp_hpp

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
#include "Beagle/GP/MutationSwapOp.hpp"

namespace Beagle
{
namespace STGP
{

/*!
 *  \class MutationSwapConstrainedOp Beagle/STGP/MutationSwapConstrainedOp.hpp "Beagle/STGP/MutationSwapConstrainedOp.hpp"
 *  \brief Point mutation that keeps the trees valid: the primitive of one node is
 *    replaced by another of the same arity.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *
 *  The constrained version of Beagle::GP::MutationSwapOp. The shape of the tree
 *  does not change: only the primitive of one node is replaced, for example
 *  `ADD(X, Y)` becomes `SUB(X, Y)`. The new primitive must be valid at the node
 *  and accept the types of the node's children; a refused primitive is put back
 *  and another one is drawn. The probabilities come from
 *  Beagle::GP::MutationSwapOp; this class adds the number of attempts and
 *  replaces mutate().
 *
 *  \par Algorithm
 *  -# A node is drawn uniformly among all the nodes of the individual, which
 *     chooses the tree with a probability proportional to its size.
 *  -# If the tree has more than one node, the node must be a branch with
 *     probability `gp.mutswap.distrpb` and a leaf otherwise; it is redrawn
 *     uniformly in the tree until its kind matches.
 *  -# Up to `gp.try` times, a primitive with the node's number of arguments is
 *     drawn from the tree's primitive set, with the set's weights and without
 *     regard to types (Beagle::GP::PrimitiveSet::select(); the attempts stop if
 *     there is none), and put at the node (Beagle::GP::Primitive::giveReference()).
 *     The subtree rooted at the node is validated
 *     (Beagle::GP::Tree::validateSubTree()): the new primitive's return type
 *     against its parent, and its argument types against its children. The
 *     first valid primitive is kept; a refused one is replaced by the original.
 *
 *  \par
 *  The primitive drawn can be the original one; the mutation then succeeds
 *  without a change, except for an ephemeral constant, whose generator gives a
 *  new value (Beagle::GP::EphemeralT::giveReference()).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.try` | UInt | 2 | Number of primitives tried; 0 means no mutation. Shared with the other GP operators. |
 *  The operator also uses those registered by Beagle::GP::MutationSwapOp:
 *  `gp.mutswap.indpb` (Double, 0.05; the constructor's \c inMutationPbName), the
 *  probability that an individual is mutated, and `gp.mutswap.distrpb` (Float,
 *  0.5; the constructor's \c inDistribPbName), the probability that the mutated
 *  node is a branch.
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the
 *  register keys of the two probabilities (`mutationpb`, `distrpb`):
 *  \code{.xml}
 *  <GP-MutationSwapConstrainedOp/>
 *  <GP-MutationSwapConstrainedOp mutationpb="gp.mutswap.indpb" distrpb="gp.mutswap.distrpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The parameters are read at each mutate(). Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context and randomizer.
 *
 *  \sa Beagle::GP::MutationSwapOp, Beagle::STGP::MutationSwapSubtreeConstrainedOp
 */
class MutationSwapConstrainedOp : public GP::MutationSwapOp
{

public:

	//! STGP::MutationSwapConstrainedOp allocator type.
	typedef AllocatorT<MutationSwapConstrainedOp, GP::MutationSwapOp::Alloc>
		Alloc;
	//! STGP::MutationSwapConstrainedOp handle type.
	typedef PointerT<MutationSwapConstrainedOp, GP::MutationSwapOp::Handle>
		Handle;
	//! STGP::MutationSwapConstrainedOp bag type.
	typedef ContainerT<MutationSwapConstrainedOp, GP::MutationSwapOp::Bag>
		Bag;

	explicit MutationSwapConstrainedOp(std::string inMutationPbName = "gp.mutswap.indpb",
	                                   std::string inDistribPbName = "gp.mutswap.distrpb",
	                                   std::string inName = "GP-MutationSwapConstrainedOp");
	//! Destructor.
	virtual ~MutationSwapConstrainedOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);

protected:

	UInt::Handle mNumberAttempts;     //!< Number of primitives tried (`gp.try`).
};

}
}

#endif // Beagle_STGP_MutationSwapConstrainedOp_hpp
