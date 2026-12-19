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
 *  \file   Beagle/GP/InitGrowOp.hpp
 *  \brief  Definition of the class GP::InitGrowOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::InitGrowOp, the "grow" initialization of GP trees.
 */

#ifndef Beagle_GP_InitGrowOp_hpp
#define Beagle_GP_InitGrowOp_hpp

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


namespace Beagle
{
namespace GP
{

/*!
 *  \class InitGrowOp Beagle/GP/InitGrowOp.hpp "Beagle/GP/InitGrowOp.hpp"
 *  \brief "Grow" initialization: trees of irregular shape between a minimum and a
 *    maximum depth.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 *
 *  The grow method of Koza (1992). Above the minimum depth every node is a
 *  branch; from the minimum depth down, a node can be a leaf or a branch, so the
 *  branches of a tree stop at different depths and the trees vary in shape and
 *  size. The rest of the initialization (number of trees,
 *  arguments, the depth drawn for each tree) is done by
 *  Beagle::GP::InitializationOp; this class only implements initTree(), which
 *  Beagle::GP::MutationStandardOp also uses to grow its new subtrees.
 *
 *  \par Algorithm
 *  initSubTreeGrow(\e m, \e M) builds a subtree whose depth is at least \e m and
 *  at most \e M. It draws from the tree's primitive set
 *  (Beagle::GP::PrimitiveSet::select(), with the primitives' selection weights
 *  and biases):
 *  - a branch (Beagle::GP::Primitive::eBranch) if \e m > 1, so that every path
 *    reaches depth \e m;
 *  - otherwise a leaf (eTerminal) if \e M = 1;
 *  - otherwise any primitive (eAny), leaf or branch.
 *
 *  \par
 *  It appends the node returned by Beagle::GP::Primitive::giveReference(),
 *  builds each child with initSubTreeGrow(max(\e m - 1, 1), \e M - 1) and sets
 *  the node's subtree size. Where both are allowed, the chance of a leaf
 *  is the share of the leaves in the total selection weight of the primitive
 *  set: a set with many leaves gives small trees. While the children of a node
 *  are built, the node's index in the tree is on the context's call stack, so a
 *  primitive drawn below it sees its ancestors there, as Beagle::GP::Module does
 *  to avoid nesting modules. The tree must therefore be the context's genotype.
 *  Until 4.0 the call stack was not updated.
 *
 *  \par
 *  With `gp.init.kozagrow` set, initTree() replaces the minimum depth by 2 (the
 *  root is always a branch, as in Koza's grow), also when the minimum given is
 *  larger, except when the maximum depth is 1, where the tree can only be a
 *  leaf. Otherwise the minimum depth is the one
 *  given, `gp.init.mindepth` at initialization and 1 in a mutation.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.init.kozagrow` | Bool | 0 | Forces a minimum depth of 2 (a branch at the root) whatever minimum depth is given. |
 *  The other parameters are those of Beagle::GP::InitializationOp.
 *
 *  \par XML
 *  `<GP-InitGrowOp/>`, with the optional `repropb` attribute of
 *  Beagle::GP::InitializationOp.
 *
 *  \sa Beagle::GP::InitializationOp, Beagle::GP::InitFullOp,
 *      Beagle::GP::InitHalfOp, Beagle::STGP::InitGrowConstrainedOp
 */
class InitGrowOp : public GP::InitializationOp
{

public:

	//! GP::InitGrowOp allocator type.
	typedef AllocatorT<InitGrowOp, Beagle::GP::InitializationOp::Alloc>
		Alloc;
	//! GP::InitGrowOp handle type.
	typedef PointerT<InitGrowOp, Beagle::GP::InitializationOp::Handle>
		Handle;
	//! GP::InitGrowOp bag type.
	typedef ContainerT<InitGrowOp, Beagle::GP::InitializationOp::Bag>
		Bag;

	explicit InitGrowOp(std::string inReproProbaName = "ec.repro.prob",
	                    std::string inName = "GP-InitGrowOp");
	//! Destructor.
	virtual ~InitGrowOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const;

protected:

	unsigned int initSubTreeGrow(GP::Tree&    ioTree,
	                             unsigned int inMinDepth,
	                             unsigned int inMaxDepth,
	                             GP::Context& ioContext) const;

	Bool::Handle mKozaGrow;         //!< Whether the root is always a branch, as in Koza's grow (`gp.init.kozagrow`).

private:

	unsigned int initSubTreeGrowInSet(GP::Tree&         ioTree,
	                                  GP::PrimitiveSet& ioPrimitSet,
	                                  unsigned int      inMinDepth,
	                                  unsigned int      inMaxDepth,
	                                  GP::Context&      ioContext) const;
};

}
}

#endif // Beagle_GP_InitGrowOp_hpp
