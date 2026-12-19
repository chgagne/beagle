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
 *  \file   Beagle/STGP/InitFullConstrainedOp.hpp
 *  \brief  Definition of the class STGP::InitFullConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::STGP::InitFullConstrainedOp, the "full" initialization that
 *  builds valid, typed trees.
 */

#ifndef Beagle_STGP_InitFullConstrainedOp_hpp
#define Beagle_STGP_InitFullConstrainedOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Tree.hpp"
#include "Beagle/GP/InitFullOp.hpp"


namespace Beagle
{
namespace STGP
{

/*!
 *  \class InitFullConstrainedOp Beagle/STGP/InitFullConstrainedOp.hpp "Beagle/STGP/InitFullConstrainedOp.hpp"
 *  \brief "Full" initialization of valid, typed trees: every leaf at the same
 *    depth.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 *
 *  The constrained version of Beagle::GP::InitFullOp. The individuals and their
 *  trees (number of trees, primitive set and number of arguments of each tree,
 *  depth drawn for each tree) are set up by
 *  Beagle::GP::InitializationOp::initIndividual(); this class replaces initTree(),
 *  which fills one tree. It is used directly, as half of
 *  Beagle::STGP::InitHalfConstrainedOp, or as the subtree generator of
 *  Beagle::STGP::MutationStandardConstrainedOp.
 *
 *  \par Algorithm
 *  initTree() builds a tree of depth \e d (its \c inMaxDepth argument; the
 *  minimum depth is ignored) node by node, in prefix order, with a recursive
 *  backtracking search (initConstrainedSubTreeFull()). For the node to add, at
 *  remaining depth \e r (\e d at the root):
 *  -# the **desired type** is the tree's root type
 *     (Beagle::GP::Tree::getRootType()) if the tree is empty, and otherwise the
 *     type that the parent, on top of the call stack, expects for this argument
 *     (Beagle::GP::Primitive::getArgType(); the argument's rank is found by
 *     skipping the subtrees of the siblings already built);
 *  -# a primitive is drawn among those of the tree's primitive set that return
 *     the desired type (Beagle::GP::PrimitiveSet::selectWithType(); NULL types
 *     match anything): a terminal if \f$r = 1\f$, a branch otherwise. If there is
 *     none, the node fails at once;
 *  -# the node is appended and validated (Beagle::GP::Primitive::validate(), which
 *     also applies the ADF, argument and module rules);
 *  -# if it is valid, its arguments are built in turn at remaining depth
 *     \f$r - 1\f$; if one of them fails, the arguments already built are removed;
 *  -# a node that is refused or whose arguments fail is removed, and another
 *     primitive is drawn, up to `gp.try` times; after that the node fails, and its
 *     parent removes it and tries another primitive in turn.
 *
 *  \par
 *  If the root fails, initTree() starts again with an empty tree, up to 1000
 *  times; it then throws a Beagle::RunTimeException, which happens when no tree
 *  of that depth can be built (for example when no terminal returns a type that
 *  some branch needs). The search works on any tree whose nodes before the
 *  insertion point are in place and whose call stack holds the path to the
 *  parent of the insertion point; Beagle::STGP::MutationStandardConstrainedOp
 *  uses it this way to grow a subtree inside an existing tree.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.try` | UInt | 2 | Number of primitives tried at each node before backtracking; must be > 0. Shared with the other GP operators. |
 *  The operator also uses the parameters of Beagle::GP::InitializationOp
 *  (`gp.init.mindepth`, `gp.init.maxdepth`, `gp.init.mintree`, `gp.init.maxtree`,
 *  `gp.tree.minargs`, `gp.tree.maxargs`) and of Beagle::EC::InitializationOp
 *  (`ec.repro.prob` by default, the constructor's \c inReproProbaName,
 *  `ec.pop.size`, `ec.init.seedsfile`).
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `repropb`, the
 *  register key of the reproduction probability (see
 *  Beagle::EC::InitializationOp):
 *  \code{.xml}
 *  <GP-InitFullConstrainedOp/>
 *  \endcode
 *
 *  \sa Beagle::GP::InitFullOp, Beagle::STGP::InitGrowConstrainedOp,
 *      Beagle::STGP::InitHalfConstrainedOp
 */
class InitFullConstrainedOp : public GP::InitFullOp
{

public:

	//! STGP::InitFullConstrainedOp allocator type.
	typedef AllocatorT<InitFullConstrainedOp, GP::InitFullOp::Alloc>
		Alloc;
	//! STGP::InitFullConstrainedOp handle type.
	typedef PointerT<InitFullConstrainedOp, GP::InitFullOp::Handle>
		Handle;
	//! STGP::InitFullConstrainedOp bag type.
	typedef ContainerT<InitFullConstrainedOp, GP::InitFullOp::Bag>
		Bag;

	explicit InitFullConstrainedOp(std::string inReproProbaName = "ec.repro.prob",
	                               std::string inName = "GP-InitFullConstrainedOp");
	//! Destructor.
	virtual ~InitFullConstrainedOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const;

protected:

	unsigned int initConstrainedSubTreeFull(GP::Tree&    ioTree,
	                                        unsigned int inSubTreeDepth,
	                                        GP::Context& ioContext) const;

	UInt::Handle mNumberAttempts;   //!< Number of primitives tried at each node (`gp.try`).

private:

	unsigned int initConstrainedSubTreeFullInSet(GP::Tree&         ioTree,
	                                             GP::PrimitiveSet& ioPrimitSet,
	                                             unsigned int      inSubTreeDepth,
	                                             GP::Context&      ioContext) const;
};

}
}

#endif // Beagle_STGP_InitFullConstrainedOp_hpp
