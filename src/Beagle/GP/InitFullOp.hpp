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
 *  \file   Beagle/GP/InitFullOp.hpp
 *  \brief  Definition of the class GP::InitFullOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::InitFullOp, the "full" initialization of GP trees.
 */

#ifndef Beagle_GP_InitFullOp_hpp
#define Beagle_GP_InitFullOp_hpp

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
#include "Beagle/GP/InitializationOp.hpp"
#include "Beagle/GP/Tree.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class InitFullOp Beagle/GP/InitFullOp.hpp "Beagle/GP/InitFullOp.hpp"
 *  \brief "Full" initialization: trees whose leaves are all at the same depth.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 *
 *  The full method of Koza (1992). Each tree is built with exactly the depth
 *  \e d it is given: every node above depth \e d is a branch (a primitive with
 *  arguments) and every node at depth \e d is a leaf. The number of nodes still
 *  varies with the arities of the branches drawn; with binary primitives only,
 *  a tree of depth \e d has \f$2^d - 1\f$ nodes:
 *  \verbatim
    d = 3, primitives ADD, MUL (2 arguments), X, Y (leaves):

            ADD                depth 1   branch
           /   \
        MUL     ADD            depth 2   branch
       /   \    /  \
      X     Y  X    X          depth 3   leaf
    \endverbatim
 *  The rest of the initialization (number of trees, arguments, the depth drawn
 *  for each tree) is done by Beagle::GP::InitializationOp; this class only
 *  implements initTree(). Used alone, it gives a population of bushy trees;
 *  Beagle::GP::InitHalfOp mixes it with Beagle::GP::InitGrowOp.
 *
 *  \par Algorithm
 *  initSubTreeFull(\e d) draws from the tree's primitive set a branch if
 *  \e d > 1, a leaf if \e d = 1 (Beagle::GP::PrimitiveSet::select() with
 *  Beagle::GP::Primitive::eBranch or eTerminal, so with the primitives'
 *  selection weights and biases), appends the node returned by
 *  Beagle::GP::Primitive::giveReference(), then builds each child with
 *  initSubTreeFull(\e d - 1) and sets the node's subtree size. The minimum depth
 *  passed to initTree() is ignored: the tree always has the maximum depth.
 *  While the children of a node are built, the node's index in the tree is on
 *  the context's call stack (pushed after the node is appended, popped after its
 *  last child), so a primitive drawn below it sees its ancestors there, as
 *  Beagle::GP::Module does to avoid nesting modules. The tree must therefore be
 *  the context's genotype. Until 4.0 the call stack was not updated.
 *
 *  \par Register parameters
 *  None of its own; see Beagle::GP::InitializationOp.
 *
 *  \par XML
 *  `<GP-InitFullOp/>`, with the optional `repropb` attribute of
 *  Beagle::GP::InitializationOp.
 *
 *  \sa Beagle::GP::InitializationOp, Beagle::GP::InitGrowOp,
 *      Beagle::GP::InitHalfOp, Beagle::STGP::InitFullConstrainedOp
 */
class InitFullOp : public GP::InitializationOp
{

public:

	//! GP::InitFullOp allocator type.
	typedef AllocatorT<InitFullOp, Beagle::GP::InitializationOp::Alloc>
		Alloc;
	//! GP::InitFullOp handle type.
	typedef PointerT<InitFullOp, Beagle::GP::InitializationOp::Handle>
		Handle;
	//! GP::InitFullOp bag type.
	typedef ContainerT<InitFullOp, Beagle::GP::InitializationOp::Bag>
		Bag;

	explicit InitFullOp(std::string inReproProbaName = "ec.repro.prob",
	                    std::string inName = "GP-InitFullOp");
	//! Destructor.
	virtual ~InitFullOp()
	{ }

	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const;

protected:

	unsigned int initSubTreeFull(GP::Tree&    ioTree,
	                             unsigned int inSubTreeDepth,
	                             GP::Context& ioContext) const;

private:

	unsigned int initSubTreeFullInSet(GP::Tree&         ioTree,
	                                  GP::PrimitiveSet& ioPrimitSet,
	                                  unsigned int      inSubTreeDepth,
	                                  GP::Context&      ioContext) const;
};

}
}

#endif // Beagle_GP_InitFullOp_hpp
