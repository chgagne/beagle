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
 *  \file   Beagle/GP/Tree.hpp
 *  \brief  Definition of the types GP::Node and GP::Tree.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Node, one node of a GP tree, and Beagle::GP::Tree, the
 *  genotype of genetic programming.
 */

#ifndef Beagle_GP_Tree_hpp
#define Beagle_GP_Tree_hpp

#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/UncountedPointerT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/Genotype.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveSet.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

class Context;  // Forward declaration.

/*!
 *  \struct Node Beagle/GP/Tree.hpp "Beagle/GP/Tree.hpp"
 *  \brief One node of a GP tree: a primitive and the size of the subtree it roots.
 *  \ingroup GPF
 *  \ingroup GPPop
 *
 *  A Beagle::GP::Tree stores its nodes in prefix order; each node keeps the number
 *  of nodes of the subtree it roots (itself included), which lets the tree find
 *  the children of a node without pointers (see Beagle::GP::Tree).
 *
 *  Since 4.1.0 the primitive is held by a Beagle::UncountedPointerT: a node does
 *  not count its reference to a primitive of the primitive sets (see
 *  Beagle::GP::Tree, Primitives in the nodes). It reads like a
 *  Beagle::GP::Primitive::Handle, converts to one (a counted copy) and is
 *  assigned from one (`lNode.mPrimitive = lPrimitive`); it is not a
 *  Primitive::Handle, so a `Primitive::Handle&` cannot refer to it.
 */
struct Node
{
	//! Primitive of the node (often shared with the primitive set); not counted when the System owns it.
	UncountedPointerT<Primitive, Primitive::Handle> mPrimitive;
	unsigned int                                    mSubTreeSize; //!< Number of nodes of the subtree rooted here, this node included.

	explicit Node(const Primitive::Handle& inPrimitive = Primitive::Handle(), unsigned int inSubTreeSize = 0);
	bool operator==(const Node& inRightNode) const;
};


/*!
 *  \class Tree Beagle/GP/Tree.hpp "Beagle/GP/Tree.hpp"
 *  \brief GP tree: the genotype of genetic programming, a program stored in prefix order.
 *  \ingroup GPF
 *  \ingroup GPPop
 *
 *  A GP individual (Beagle::GP::Individual) holds one or more trees. The first one
 *  is the main program; the others are automatically defined functions (ADFs),
 *  called from the main tree or from each other through invoker primitives. Each
 *  tree draws its primitives from one primitive set of the system's
 *  Beagle::GP::PrimitiveSuperSet, named by its primitive set index.
 *
 *  \par Representation: a tree packed in a vector
 *  The tree is a `std::vector` of Beagle::GP::Node in prefix order (depth first,
 *  each node before its children, children from left to right). No node stores
 *  a pointer to its children or its parent: each one stores only its primitive
 *  and `mSubTreeSize`, the number of nodes of the subtree it roots, itself
 *  included. The program \f$x + x \times 0.57\f$, that is
 *  `ADD(X, MUL(X, 0.57))`, is stored as follows:
 *  \verbatim
         ADD                index  primitive  mSubTreeSize  depth
        /   \                 0     ADD            5          1
       X    MUL               1     X              1          2
           /   \              2     MUL            3          2
          X    0.57           3     X              1          3
                              4     E (0.57)       1          3
    \endverbatim
 *  The structure follows from three rules:
 *  - **Subtrees are contiguous.** The subtree rooted at node \e i is the range
 *    [\e i, \e i + `mSubTreeSize`): above, MUL is nodes 2 to 4. Copying, deleting
 *    or exchanging a subtree is a copy, erase or insert of a range of the vector.
 *  - **Children are found by skipping subtrees.** The first child of node \e i is
 *    node \e i + 1; each next sibling follows the previous one's subtree, at
 *    \e c + `mSubTreeSize` of the previous child \e c. The number of children is
 *    the arity of the node's primitive (Beagle::GP::Primitive::getNumberArguments()).
 *    The children of ADD are nodes 1 and 1 + 1 = 2.
 *  - **Parents are found from the root.** Since nodes do not point to their
 *    parent, the path to a node is rebuilt by walking down from the root:
 *    setContextToNode() leaves the indices of the root, of every ancestor and of
 *    the node on the context's call stack (0, 2, 4 for the constant above). The
 *    size of that stack is the node's depth.
 *
 *  \par
 *  Operators that edit a tree work on ranges and then repair the sizes. A GP
 *  crossover, for example (Beagle::GP::CrossoverOp), exchanges the range of a
 *  subtree of one parent with the range of a subtree of the other, inserting or
 *  erasing the nodes that one range has in excess of the other, and then adds
 *  the size difference to the `mSubTreeSize` of every ancestor recorded on the
 *  call stack; the nodes inside the exchanged ranges need no change. An operator
 *  that rebuilds a tree node by node can instead call fixSubTreeSize(), which
 *  recomputes every size from the arities. Because the vector interface is
 *  public, nothing prevents code from breaking these sizes. Interpretation
 *  (Beagle::GP::Primitive::getChildrenNodeIndex()), validation, depth and XML
 *  writing all rely on them; only writing and deparsing check them, in Debug
 *  builds.
 *
 *  \par
 *  The library counts depth from 1: a tree of a single node has depth 1
 *  (getTreeDepth()), the convention of the `gp.tree.maxdepth` limit. The size
 *  of a tree (getSize()) is its number of nodes.
 *
 *  \par Primitives in the nodes
 *  Nodes hold handles to primitives, obtained from Beagle::GP::Primitive::giveReference().
 *  Most primitives return themselves, so the nodes of all the trees share the
 *  primitive set's instances; generators such as ephemeral constants return a new
 *  instance holding the drawn value. Copying a tree copies the handles, not the
 *  primitives.
 *
 *  \par
 *  Since 4.1.0, the primitives of the sets are owned for the System, which
 *  marks them (Beagle::GP::PrimitiveSuperSet::ownSetPrimitives(),
 *  Beagle::System::getUncountedOwner()), and the nodes do not count their
 *  references to them (Beagle::UncountedPointerT): copying or destroying a tree
 *  then writes no shared reference count, on which the threads of a parallel
 *  breeding contended for the few primitives every tree uses. The per-node
 *  instances (ephemeral constants, ADF invokers, arguments) are still counted.
 *  A tree must therefore be destroyed before the System that built it: the
 *  System releases the primitives when it is destroyed, and a node that still
 *  pointed to one would read freed memory (a Debug build keeps the primitives
 *  and stops the program with a message instead). Keep the System
 *  handle (as the examples' `main()` does) for as long as trees or individuals
 *  are kept.
 *
 *  \par Arguments and root type
 *  The number of arguments is the arity of a tree used as an ADF (0 for the main
 *  tree); argument primitives read it to know how many values they can take. With
 *  RTTI (`BEAGLE_HAVE_RTTI`, the default), a tree may have a required root type for
 *  strongly typed GP: the one set with setRootType() if any, otherwise the root
 *  type of its primitive set (getRootType()).
 *
 *  \par XML
 *  A tree is written as a `Genotype` element whose children are the nodes, each
 *  an element named after its primitive, with the primitive's own attributes:
 *  \code{.xml}
 *  <Genotype type="GP-Tree" size="5" depth="3" primitSetId="0" nbArgs="0">
 *    <ADD><X/><MUL><X/><E value="0.57033052993938327"/></MUL></ADD>
 *  </Genotype>
 *  \endcode
 *  `size` and `depth` are written for the reader's convenience; on reading, `size`
 *  only reserves memory and `depth` is ignored. `primitSetId` (default: the
 *  tree's index in the individual) and `nbArgs` (default 0) may be absent in files
 *  written by old versions. Reading a tree does not move the random number
 *  generator (since 4.0), so restarts reproduce uninterrupted runs.
 *
 *  \par Threading
 *  A tree has no lock. Interpreting a tree changes only the context passed in,
 *  so different threads can interpret different trees, or the same tree, with
 *  their own contexts. getRootType() reads the primitive super set inside an
 *  OpenMP critical section.
 *
 *  \sa Beagle::GP::Individual, Beagle::GP::Primitive, Beagle::GP::PrimitiveSet,
 *      Beagle::GP::Context
 */
class Tree : public Genotype, public std::vector<Node>
{

public:

	//! GP::Tree allocator type.
	typedef AllocatorT<Tree, Genotype::Alloc> Alloc;
	//! GP::Tree handle type.
	typedef PointerT<Tree, Genotype::Handle> Handle;
	//! GP::Tree bag type.
	typedef ContainerT<Tree, Genotype::Bag> Bag;

	explicit Tree(unsigned int inSize = 0,
	              unsigned int inPrimitiveSetIndex = UINT_MAX,
	              unsigned int inNumberArguments = 0);

	virtual void         copy(const Member& inOriginal, System& ioSystem);
	virtual bool         canCopyInPlace() const;
	virtual unsigned int fixSubTreeSize(unsigned int inNodeIndex = 0);
	GP::PrimitiveSet&    getPrimitiveSet(GP::Context& ioContext) const;

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getRootType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual unsigned int       getSize() const;
	virtual const std::string& getType() const;
	virtual void               swap(unsigned int inI, unsigned int inJ);
	unsigned int               getTreeDepth(unsigned int inNodeIndex = 0) const;
	void                       interpret(GP::Datum& outResult, GP::Context& ioContext);
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual std::string        deparse() const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Beagle::Context& ioContext);
	void                       setContextToNode(unsigned int inNodeIndex, GP::Context& ioContext) const;
	bool                       validateSubTree(unsigned int inNodeIndex, GP::Context& ioContext) const;
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the number of arguments of the tree.
	 *  \return Arity of the tree when it is used as an ADF; 0 for a main tree.
	 */
	inline unsigned int getNumberArguments() const
	{
		Beagle_StackTraceBeginM();
		return mNumberArguments;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the index of the tree's primitive set.
	 *  \return Index in the system's Beagle::GP::PrimitiveSuperSet; UINT_MAX until set.
	 */
	inline unsigned int getPrimitiveSetIndex() const
	{
		Beagle_StackTraceBeginM();
		return mPrimitiveSetIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the number of arguments of the tree.
	 *  \param inNumberArguments Arity of the tree when it is used as an ADF.
	 */
	inline void setNumberArguments(unsigned int inNumberArguments)
	{
		Beagle_StackTraceBeginM();
		mNumberArguments = inNumberArguments;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the index of the tree's primitive set.
	 *  \param inIndex Index in the system's Beagle::GP::PrimitiveSuperSet. It is not
	 *    checked here; reading or interpreting the tree checks it.
	 */
	inline void setPrimitiveSetIndex(unsigned int inIndex)
	{
		Beagle_StackTraceBeginM();
		mPrimitiveSetIndex = inIndex;
		Beagle_StackTraceEndM();
	}

#ifdef BEAGLE_HAVE_RTTI
	/*!
	 *  \brief Sets the required type of the tree's root.
	 *  \param inRootType Type the root primitive must return, or NULL to use the
	 *    root type of the tree's primitive set.
	 *
	 *  The value is not written to XML and is not kept by the mutation operators that
	 *  build a new tree, so it holds only for the tree object it is set on.
	 */
	inline void setRootType(const std::type_info* inRootType)
	{
		Beagle_StackTraceBeginM();
		mRootType = inRootType;
		Beagle_StackTraceEndM();
	}
#endif // BEAGLE_HAVE_RTTI

protected:

	unsigned int deparseSubTree(std::string& outResult,
	                            unsigned int inN) const;
	unsigned int readSubTree(Beagle::XML::ConstIterator inIter, GP::Context& ioContext);
	unsigned int writeSubTree(Beagle::XML::Streamer& ioStreamer,
	                          unsigned int           inN,
	                          bool                   inIndent = true) const;

	unsigned int mPrimitiveSetIndex;     //!< Index of the tree's primitive set in the primitive super set.
	unsigned int mNumberArguments;       //!< Arity of the tree when used as an ADF (0 for a main tree).

#ifdef BEAGLE_HAVE_RTTI
	const std::type_info* mRootType;     //!< Required root type set by setRootType(), or NULL.
#endif // BEAGLE_HAVE_RTTI
};

}
}

#endif // Beagle_GP_Tree_hpp
