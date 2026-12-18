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
 *  \file   Beagle/GP/MutationSwapSubtreeOp.hpp
 *  \brief  Definition of the class GP::MutationSwapSubtreeOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Jianjun Hu <hujianju@msu.edu>
 *  \author Marc Parizeau <parizeau@gel.ulaval.ca>
 *
 *  Declares Beagle::GP::MutationSwapSubtreeOp, the mutation that rearranges
 *  subtrees inside one tree.
 */

#ifndef Beagle_GP_MutationSwapSubtreeOp_hpp
#define Beagle_GP_MutationSwapSubtreeOp_hpp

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

namespace Beagle
{
namespace GP
{

/*!
 *  \class MutationSwapSubtreeOp Beagle/GP/MutationSwapSubtreeOp.hpp "Beagle/GP/MutationSwapSubtreeOp.hpp"
 *  \brief Swap subtree mutation: rearranges subtrees of one tree, either by
 *    exchanging two disjoint subtrees or by swapping two nested levels.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  The mutation reuses the material of a tree in a new arrangement, without adding
 *  or removing nodes. It implements mutate(); choosing the individuals,
 *  invalidating the fitness of the mutated ones and recording the history are done
 *  by Beagle::EC::MutationOp, as a standard operator or as a breeder. Its default
 *  probability is 0, so it does nothing unless `gp.mutsst.indpb` is set.
 *
 *  \par The two kinds of swap
 *  An **external** swap exchanges two subtrees \e S1 and \e S2 of the tree, neither
 *  inside the other. An **internal** swap takes three nested points: a subtree
 *  \e A, a subtree \e B inside \e A (rooted at a branch), and a subtree \e C inside
 *  \e B; \e B takes the place of \e A, \e A takes the place of \e C inside \e B, and
 *  \e C takes the place of \e B inside \e A. The chain A above B above C becomes B
 *  above A above C:
 *  \verbatim
    external (S1 = SIN, S2 = MUL)          internal (A = SIN, B = MUL, C = X)
         ADD               ADD                  SIN               MUL
        /   \             /   \                  |               /   \
      SIN   MUL    ->   MUL   SIN               MUL      ->    SIN    Y
       |    / \         / \    |               /   \            |
       X   Y   Z       Y   Z   X              X     Y           X
    \endverbatim
 *  In the internal example, MUL goes to the root, SIN takes the place of X below
 *  MUL, and X takes the place of MUL below SIN.
 *
 *  \par Algorithm
 *  mutate() makes up to `gp.try` attempts; the first one that respects the depth
 *  limit is kept, and if none does the individual is left unchanged. Each attempt:
 *  -# draws a node \e n1 uniformly among all the nodes of the individual, which
 *     picks a tree with a probability proportional to its size; a tree of one node
 *     ends the attempt;
 *  -# chooses the internal swap with probability `gp.mutsst.distrpb`, and
 *     otherwise the external one, with two exceptions: a tree with a single
 *     branch (its root) gets the external swap, and a tree whose root has a single
 *     child gets the internal swap (and ends the attempt if it has two nodes);
 *  -# internal swap: redraws \e n1 uniformly in the tree while its subtree has no
 *     branch below its root; draws \e n2 uniformly among the nodes of the subtree
 *     of \e n1 except \e n1, redrawing until it is a branch; draws \e n3 uniformly
 *     among the nodes of the subtree of \e n2 except \e n2;
 *  -# external swap: the nodes on the chain of single children from the root
 *     (the root, its child if it is the only one, and so on) are ancestors of every
 *     other node and cannot be used; if \e n1 is one of them it is redrawn
 *     uniformly among the others; \e n2 is drawn uniformly among the usable nodes
 *     that are neither in the subtree of \e n1 nor an ancestor of it;
 *  -# applies the swap and keeps it if the whole tree is no deeper than
 *     `gp.tree.maxdepth`.
 *
 *  \par
 *  The swaps are made of subtree exchanges between two copies of the tree, with
 *  exchangeSubTrees(), which works on ranges of the prefix-order vectors (see
 *  Beagle::GP::Tree). The external swap needs two exchanges: copy 1 receives \e S2
 *  at \e n1, then the original \e S1, taken from copy 2, at the position of \e S2
 *  in copy 1, which moved by \f$|S2| - |S1|\f$ if \e n1 < \e n2. The internal swap
 *  needs three, with \e o2 and \e o3 the offsets of \e n2 in \e A and of \e n3 in
 *  \e B: copy 1 receives \e B at \e n1, then \e A at \e n1 + \e o3 (where \e C sits
 *  in the moved \e B), then \e C at \e n1 + \e o3 + \e o2 (where \e B sits in the
 *  moved \e A). Copy 1 becomes the individual's tree; copy 2 is discarded.
 *
 *  \par
 *  The depth test covers the whole tree, so a tree already deeper than the limit
 *  (after a module expansion, for example) is mutated only when the swap brings
 *  it back within the limit. The operator does not
 *  check types (strongly typed GP) nor the position of ADF, module and argument
 *  primitives; use `GP-MutationSwapSubtreeConstrainedOp` (STGP library) in those
 *  cases.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.mutsst.indpb` | Double | 0.0 | Probability that an individual is mutated. The key is the constructor's \c inMutationPbName. |
 *  | `gp.mutsst.distrpb` | Float | 0.5 | Probability of an internal swap rather than an external one. The key is the constructor's \c inDistribPbName. |
 *  | `gp.tree.maxdepth` | UInt | 17 | Maximum depth of a tree, root at depth 1. |
 *  | `gp.try` | UInt | 2 | Number of attempts per mutation; must be > 0. |
 *  The 0.0 default replaces the 0.1 of Beagle::EC::MutationOp, because this class
 *  registers the key first. `gp.tree.maxdepth` and `gp.try` are shared with the
 *  other GP operators that register them.
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the register
 *  keys of the two probabilities (`mutationpb`, default `gp.mutsst.indpb`;
 *  `distrpb`, default `gp.mutsst.distrpb`):
 *  \code{.xml}
 *  <GP-MutationSwapSubtreeOp/>
 *  <GP-MutationSwapSubtreeOp mutationpb="gp.mutsst.indpb" distrpb="gp.mutsst.distrpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized; the
 *  parameters are read from the register at each mutation. Each mutate() clones
 *  the context for the second copy of the tree. Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context, and so its own call stacks; the system gives
 *  each thread its own randomizer.
 *
 *  \sa Beagle::GP::MutationSwapOp, Beagle::GP::CrossoverOp, Beagle::EC::MutationOp
 */
class MutationSwapSubtreeOp : public Beagle::EC::MutationOp
{

public:

	//! GP::MutationSwapSubtreeOp allocator type.
	typedef AllocatorT<MutationSwapSubtreeOp, Beagle::EC::MutationOp::Alloc>
		Alloc;
	//! GP::MutationSwapSubtreeOp handle type.
	typedef PointerT<MutationSwapSubtreeOp, Beagle::EC::MutationOp::Handle>
		Handle;
	//! GP::MutationSwapSubtreeOp bag type.
	typedef ContainerT<MutationSwapSubtreeOp, Beagle::EC::MutationOp::Bag>
		Bag;

	explicit MutationSwapSubtreeOp(std::string inMutationPbName = "gp.mutsst.indpb",
	                               std::string inDistribPbName = "gp.mutsst.distrpb",
	                               std::string inName = "GP-MutationSwapSubtreeOp");
	//! Destructor.
	virtual ~MutationSwapSubtreeOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	void exchangeSubTrees(GP::Tree& ioTree1, unsigned int inNode1, GP::Context& ioContext1,
	                      GP::Tree& ioTree2, unsigned int inNode2, GP::Context& ioContext2);

	Float::Handle mDistributionProba;  //!< Probability of an internal swap (`gp.mutsst.distrpb`).
	UInt::Handle  mMaxTreeDepth;       //!< Maximum tree depth (`gp.tree.maxdepth`).
	UInt::Handle  mNumberAttempts;     //!< Number of attempts per mutation (`gp.try`).
	std::string   mDistribPbName;      //!< Register key of the internal swap probability.
};

}
}

#endif // Beagle_GP_MutationSwapSubtreeOp_hpp
