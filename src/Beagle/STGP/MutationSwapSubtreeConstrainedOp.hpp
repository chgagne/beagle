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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/STGP/MutationSwapSubtreeConstrainedOp.hpp
 *  \brief  Definition of the class STGP::MutationSwapSubtreeConstrainedOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Jianjun Hu <hujianju@msu.edu>
 *  \author Marc Parizeau <parizeau@gel.ulaval.ca>
 *
 *  Declares Beagle::STGP::MutationSwapSubtreeConstrainedOp, the swap-subtree
 *  mutation that keeps the trees valid.
 */

#ifndef Beagle_STGP_MutationSwapSubtreeConstrainedOp_hpp
#define Beagle_STGP_MutationSwapSubtreeConstrainedOp_hpp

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
#include "Beagle/GP/MutationSwapSubtreeOp.hpp"

namespace Beagle
{
namespace STGP
{

/*!
 *  \class MutationSwapSubtreeConstrainedOp Beagle/STGP/MutationSwapSubtreeConstrainedOp.hpp "Beagle/STGP/MutationSwapSubtreeConstrainedOp.hpp"
 *  \brief Swap-subtree mutation that keeps the trees valid: subtrees of one tree
 *    change places.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *
 *  The constrained version of Beagle::GP::MutationSwapSubtreeOp. The mutation
 *  rearranges the material of one tree without adding or removing primitives,
 *  in one of two ways:
 *  - **external**: two disjoint subtrees (neither contains the other) exchange
 *    their places;
 *  - **internal**: three nested subtrees A, B in A, and C in B change their
 *    nesting from A, B, C to B, A, C: B takes A's place, A (where B is replaced
 *    by C) takes C's place inside B.
 *
 *  \verbatim
    internal, A = f, B = g, C = h        external, g and z exchanged
       f             g                      f              f
      / \           / \                    / \            / \
     g   a   ->    f   b                  g   h    ->    z   h
    / \           / \                    / \   \              \
   h   b         h   a                  x   y   z              g
   |             |                                            / \
   x             x                                           x   y
    \endverbatim
 *  The changed subtrees are validated (types against their new parents, ADF
 *  and module rules); a refused or too deep result is dropped and another attempt
 *  starts. The probabilities, depth limit and number of attempts come from
 *  Beagle::GP::MutationSwapSubtreeOp; this class replaces mutate().
 *
 *  \par Algorithm
 *  mutate() makes up to `gp.try` attempts on copies of the tree; the first valid
 *  copy replaces the tree, and if no attempt gives one the individual is
 *  unchanged. Each attempt:
 *  -# draws a node uniformly among all the nodes of the individual, which
 *     chooses the tree with a probability proportional to its size; a tree of
 *     one node ends the attempt;
 *  -# chooses an internal mutation with probability `gp.mutsst.distrpb`, an
 *     external one otherwise, with two exceptions: when every argument of the
 *     root is a leaf, no internal mutation is possible and it is external; when
 *     the root has a single argument, it is internal (and a tree of two nodes ends
 *     the attempt);
 *  -# **internal**: redraws the first point uniformly in the tree until it is a
 *     branch with at least one branch among its arguments (A); draws the second
 *     point B uniformly among the branches strictly inside A, and the third point
 *     C uniformly among the nodes strictly inside B; then performs the rotation
 *     with three exchanges (Beagle::GP::MutationSwapSubtreeOp::exchangeSubTrees())
 *     between two copies of the tree: A with B, then the C inside the moved B with
 *     the original A, then the B inside that A with C;
 *  -# **external**: computes \e m, the first node whose subtree does not end at
 *     the end of the tree; the nodes before it (the root and its chain of single
 *     arguments) are ancestors of every other node and cannot be exchanged. Since
 *     an external mutation only happens when the root has two arguments or more,
 *     \e m is 1 and only the root is skipped. The first point is redrawn uniformly
 *     in [\e m, size - 1] if it is below \e m; the second point is drawn uniformly
 *     among the nodes from \e m that are neither in the first point's subtree nor
 *     its ancestors (there is always one, in another argument of the root). The
 *     two subtrees are then exchanged with two exchanges between two copies of
 *     the tree;
 *  -# fails if the result is deeper than `gp.tree.maxdepth`;
 *  -# validates with Beagle::GP::Tree::validateSubTree() the subtree at the first
 *     point (internal: it holds the three moved subtrees), or the two moved
 *     subtrees at their new positions (external), and keeps the copy if they are
 *     valid.
 *
 *  \par Register parameters
 *  No parameter of its own. It uses those of Beagle::GP::MutationSwapSubtreeOp:
 *  `gp.mutsst.indpb` (Double, 0.0; the constructor's \c inMutationPbName), the
 *  probability that an individual is mutated, so the operator does nothing
 *  unless it is set; `gp.mutsst.distrpb` (Float, 0.5; the constructor's
 *  \c inDistribPbName), the probability of an internal mutation;
 *  `gp.tree.maxdepth` (UInt, 17); and `gp.try` (UInt, 2, must be > 0).
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the
 *  register keys of the two probabilities (`mutationpb`, `distrpb`):
 *  \code{.xml}
 *  <GP-MutationSwapSubtreeConstrainedOp/>
 *  <GP-MutationSwapSubtreeConstrainedOp mutationpb="gp.mutsst.indpb" distrpb="gp.mutsst.distrpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The parameters are read at each mutate(), which also clones the context (from
 *  the `Context` concept) to hold the call stack of the second copy. Under
 *  OpenMP, Beagle::EC::MutationOp::operate() mutates the individuals in parallel,
 *  each thread with its own context and randomizer.
 *
 *  \sa Beagle::GP::MutationSwapSubtreeOp, Beagle::STGP::MutationSwapConstrainedOp
 */
class MutationSwapSubtreeConstrainedOp : public GP::MutationSwapSubtreeOp
{

public:

	//! STGP::MutationSwapSubtreeConstrainedOp allocator type.
	typedef AllocatorT<MutationSwapSubtreeConstrainedOp, GP::MutationSwapSubtreeOp::Alloc>
		Alloc;
	//! STGP::MutationSwapSubtreeConstrainedOp handle type.
	typedef PointerT<MutationSwapSubtreeConstrainedOp, GP::MutationSwapSubtreeOp::Handle>
		Handle;
	//! STGP::MutationSwapSubtreeConstrainedOp bag type.
	typedef ContainerT<MutationSwapSubtreeConstrainedOp, GP::MutationSwapSubtreeOp::Bag>
		Bag;

	explicit MutationSwapSubtreeConstrainedOp(std::string inMutationPbName = "gp.mutsst.indpb",
	                                          std::string inDistribPbName = "gp.mutsst.distrpb",
	                                          std::string inName = "GP-MutationSwapSubtreeConstrainedOp");
	//! Destructor.
	virtual ~MutationSwapSubtreeConstrainedOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
};

}
}

#endif // Beagle_STGP_MutationSwapSubtreeConstrainedOp_hpp
