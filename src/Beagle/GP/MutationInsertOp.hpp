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
 *  \file   Beagle/GP/MutationInsertOp.hpp
 *  \brief  Definition of the class GP::MutationInsertOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::MutationInsertOp, the mutation that inserts a new branch
 *  above a node.
 */

#ifndef Beagle_GP_MutationInsertOp_hpp
#define Beagle_GP_MutationInsertOp_hpp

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
 *  \class MutationInsertOp Beagle/GP/MutationInsertOp.hpp "Beagle/GP/MutationInsertOp.hpp"
 *  \brief Insert mutation: puts a new branch above a random node, the node's
 *    subtree becoming one of its children.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  The mutation grows a tree by one level along one path while keeping the
 *  existing subtree. It implements mutate(); choosing the individuals,
 *  invalidating the fitness of the mutated ones and recording the history are done
 *  by Beagle::EC::MutationOp, as a standard operator or as a breeder.
 *  Beagle::GP::MutationShrinkOp does the reverse.
 *
 *  \par Algorithm
 *  mutate() makes up to `gp.try` attempts; the first one that succeeds is kept,
 *  and if none does the individual is left unchanged. Each attempt:
 *  -# draws a tree with a probability proportional to its size, then a node
 *     \e i uniformly in it (Beagle::GP::Individual::chooseRandomTree() and
 *     chooseRandomNode());
 *  -# fails if the tree would get too deep: with \e d the depth of node \e i (root
 *     at depth 1) and \e h the depth of its subtree, the deepest node below \e i
 *     moves from depth \e d + \e h - 1 to \e d + \e h, which must not exceed
 *     `gp.tree.maxdepth`;
 *  -# draws a branch primitive from the tree's primitive set
 *     (Beagle::GP::PrimitiveSet::select() with `eBranch`); fails if there is none;
 *  -# draws, uniformly among the branch's \e a arguments, the position of the old
 *     subtree, and fills each other argument with a terminal drawn from the
 *     primitive set; fails if no terminal can be drawn;
 *  -# writes the new tree: the nodes before \e i, the branch, its children in
 *     order, then the rest of the old tree, and adds \e a, the number of new
 *     nodes, to the subtree size of each ancestor of \e i.
 *
 *  \par
 *  For example, with node 1 of `ADD(X, Y)` and a drawn `MUL` whose second argument
 *  receives the old subtree, the tree becomes `ADD(MUL(T, X), Y)`, where \e T is
 *  the drawn terminal.
 *
 *  \par
 *  The new tree is a copy: the individual's handle is replaced, so other holders of
 *  the old tree are not affected. The operator does not check types (strongly
 *  typed GP) nor the position of ADF, module and argument primitives; use
 *  `GP-MutationInsertConstrainedOp` (STGP library) in those cases.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.mutinsert.indpb` | Double | 0.05 | Probability that an individual is mutated. The key is the constructor's \c inMutationPbName. |
 *  | `gp.tree.maxdepth` | UInt | 17 | Maximum depth of a tree, root at depth 1. |
 *  | `gp.try` | UInt | 2 | Number of attempts per mutation. |
 *  `gp.tree.maxdepth` and `gp.try` are shared with the other GP operators that
 *  register them. The 0.05 default replaces the 0.1 of Beagle::EC::MutationOp,
 *  because this class registers the key first.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `mutationpb`, the
 *  register key of the mutation probability (default `gp.mutinsert.indpb`):
 *  \code{.xml}
 *  <GP-MutationInsertOp/>
 *  <GP-MutationInsertOp mutationpb="gp.mutinsert.indpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized; the
 *  parameters are read from the register at each mutation. Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context, and so its own call stack; the system gives
 *  each thread its own randomizer.
 *
 *  \sa Beagle::GP::MutationShrinkOp, Beagle::GP::MutationStandardOp,
 *      Beagle::EC::MutationOp
 */
class MutationInsertOp : public Beagle::EC::MutationOp
{

public:

	//! GP::MutationInsertOp allocator type.
	typedef AllocatorT<MutationInsertOp, Beagle::EC::MutationOp::Alloc>
		Alloc;
	//! GP::MutationInsertOp handle type.
	typedef PointerT<MutationInsertOp, Beagle::EC::MutationOp::Handle>
		Handle;
	//! GP::MutationInsertOp bag type.
	typedef ContainerT<MutationInsertOp, Beagle::EC::MutationOp::Bag>
		Bag;

	explicit MutationInsertOp(std::string inMutationPbName = "gp.mutinsert.indpb",
	                          std::string inName = "GP-MutationInsertOp");
	//! Destructor.
	virtual ~MutationInsertOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mMaxTreeDepth;    //!< Maximum tree depth (`gp.tree.maxdepth`).
	Beagle::UInt::Handle mNumberAttempts;  //!< Number of attempts per mutation (`gp.try`).
};

}
}

#endif // Beagle_GP_MutationInsertOp_hpp
