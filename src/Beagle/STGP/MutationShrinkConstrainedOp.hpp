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
 *  \file   Beagle/STGP/MutationShrinkConstrainedOp.hpp
 *  \brief  Definition of the class STGP::MutationShrinkConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::STGP::MutationShrinkConstrainedOp, the shrink mutation that
 *  keeps the trees valid.
 */

#ifndef Beagle_STGP_MutationShrinkConstrainedOp_hpp
#define Beagle_STGP_MutationShrinkConstrainedOp_hpp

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
#include "Beagle/GP/MutationShrinkOp.hpp"

namespace Beagle
{
namespace STGP
{

/*!
 *  \class MutationShrinkConstrainedOp Beagle/STGP/MutationShrinkConstrainedOp.hpp "Beagle/STGP/MutationShrinkConstrainedOp.hpp"
 *  \brief Shrink mutation that keeps the trees valid: a branch is replaced by one
 *    of its arguments.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *
 *  The constrained version of Beagle::GP::MutationShrinkOp. The mutation removes
 *  a branch and the arguments it does not keep, and promotes one argument's
 *  subtree to its place; the tree loses at least one node and never gets deeper:
 *  \verbatim
     before         after (g replaced by its 2nd argument)
       f               f
      / \             / \
     a   g           a   y
        / \
       x   y
    \endverbatim
 *  The promoted subtree must be valid at its new position (its return type must
 *  be the one expected there); a refused shrink is undone and retried elsewhere.
 *  The mutation probability comes from Beagle::GP::MutationShrinkOp; this class
 *  adds the number of attempts and replaces mutate().
 *
 *  \par Algorithm
 *  -# A node is drawn uniformly among all the nodes of the individual, which
 *     chooses the tree with a probability proportional to its size. If that tree
 *     has fewer than two nodes, mutate() returns at once without mutating.
 *  -# Each of up to `gp.try` attempts redraws the node uniformly in the tree until
 *     it is a branch, draws one of its arguments uniformly, and builds the
 *     shrunk tree in a new tree object (with the old tree's primitive set index
 *     and number of arguments): the nodes before the branch, the argument's
 *     subtree, then the nodes after the branch's subtree. The subtree size of
 *     each ancestor of the branch drops by the number of nodes removed.
 *  -# The promoted subtree is validated at the branch's former index
 *     (Beagle::GP::Tree::validateSubTree()). If it is valid the new tree replaces
 *     the old one in the individual. If not, the next attempt starts from a new
 *     node drawn uniformly in the same tree; after the last attempt the old tree
 *     is put back.
 *
 *  \par
 *  The new tree object does not keep a root type set on the old one with
 *  Beagle::GP::Tree::setRootType().
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.try` | UInt | 2 | Number of attempts; must be > 0. Shared with the other GP operators. |
 *  The operator also uses `gp.mutshrink.indpb` (Double, 0.05; the constructor's
 *  \c inMutationPbName), the probability that an individual is mutated,
 *  registered by Beagle::GP::MutationShrinkOp.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `mutationpb`,
 *  the register key of the mutation probability (see Beagle::EC::MutationOp):
 *  \code{.xml}
 *  <GP-MutationShrinkConstrainedOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The parameters are read at each mutate(). Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context and randomizer.
 *
 *  \sa Beagle::GP::MutationShrinkOp, Beagle::STGP::MutationInsertConstrainedOp
 */
class MutationShrinkConstrainedOp : public GP::MutationShrinkOp
{

public:

	//! STGP::MutationShrinkConstrainedOp allocator type.
	typedef AllocatorT<MutationShrinkConstrainedOp, GP::MutationShrinkOp::Alloc>
		Alloc;
	//! STGP::MutationShrinkConstrainedOp handle type.
	typedef PointerT<MutationShrinkConstrainedOp, GP::MutationShrinkOp::Handle>
		Handle;
	//! STGP::MutationShrinkConstrainedOp bag type.
	typedef ContainerT<MutationShrinkConstrainedOp, GP::MutationShrinkOp::Bag>
		Bag;

	explicit MutationShrinkConstrainedOp(std::string inMutationPbName = "gp.mutshrink.indpb",
	                                     std::string inName = "GP-MutationShrinkConstrainedOp");
	//! Destructor.
	virtual ~MutationShrinkConstrainedOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);

protected:

	UInt::Handle mNumberAttempts;   //!< Number of attempts to shrink an individual (`gp.try`).
};

}
}

#endif // Beagle_STGP_MutationShrinkConstrainedOp_hpp
