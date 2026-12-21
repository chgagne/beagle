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
 *  \file   Beagle/Core/BreederNode.hpp
 *  \brief  Definition of the class BreederNode.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BreederNode, a node of the breeder trees of replacement
 *  strategies.
 */


#ifndef Beagle_Core_BreederNode_hpp
#define Beagle_Core_BreederNode_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/Individual.hpp"


namespace Beagle
{

// Forward declaration.
class BreederOp;

/*!
 *  \class BreederNode Beagle/Core/BreederNode.hpp "Beagle/Core/BreederNode.hpp"
 *  \brief Node of a breeder tree: one breeder operator, a first child and a next sibling.
 *  \ingroup Core
 *  \ingroup Op
 *
 *  A replacement strategy (Beagle::ReplacementStrategyOp, such as
 *  Beagle::EC::GenerationalOp) does not apply its operators to a whole deme one
 *  after the other. It builds each new individual by calling a tree of breeder
 *  operators (Beagle::BreederOp): a node asks its children for individuals, works
 *  on them, and returns one. BreederNode is the node of that tree. It holds a
 *  handle to its operator, to its first child and to its next sibling, so a node
 *  with any number of children is stored as a chain of siblings (the
 *  first-child/next-sibling representation of an ordered tree).
 *
 *  \par Structure, with an example
 *  The replacement strategy of `onemax-generational.conf`:
 *  \code{.xml}
 *  <GenerationalOp>
 *    <OneMaxEvalOp>
 *      <BitStr-CrossoverOnePointOp>
 *        <SelectTournamentOp/>
 *        <SelectTournamentOp/>
 *      </BitStr-CrossoverOnePointOp>
 *    </OneMaxEvalOp>
 *    <OneMaxEvalOp>
 *      <BitStr-MutationFlipBitOp>
 *        <SelectTournamentOp/>
 *      </BitStr-MutationFlipBitOp>
 *    </OneMaxEvalOp>
 *    <SelectTournamentOp/>
 *  </GenerationalOp>
 *  \endcode
 *  is held as these nodes (`|` is a first-child link, `->` a next-sibling link):
 *  \verbatim
    GenerationalOp.getRootNode()
     |
    [OneMaxEvalOp] ---------------------------> [OneMaxEvalOp] -------------> [SelectTournamentOp]
     |                                           |
    [BitStr-CrossoverOnePointOp]                [BitStr-MutationFlipBitOp]
     |                                           |
    [SelectTournamentOp] -> [SelectTournamentOp] [SelectTournamentOp]
    \endverbatim
 *  The replacement strategy holds the first node of its top-level chain
 *  (ReplacementStrategyOp::getRootNode()); the top-level nodes are the alternative
 *  ways of producing an individual.
 *
 *  \par How the tree is used
 *  For each individual it produces, the replacement strategy draws one top-level
 *  node with a roulette whose weights are the nodes' breeding probabilities
 *  (BreederOp::getBreedingProba(), such as `ec.repro.prob` for a selection
 *  operator or `bitstr.cx1p.prob` for a crossover), then calls
 *  `node->getBreederOp()->breed(pool, node->getFirstChild(), context)`. Each
 *  operator receives the first node of its own children and calls them the same
 *  way: a mutation calls its single child, a crossover its first child and that
 *  child's next sibling, an evaluation operator its child and then evaluates the
 *  returned individual if its fitness is not valid, a selection operator calls nothing and returns a copy of an individual
 *  of the pool. An operator that passes a probability through (an evaluation
 *  operator) returns the breeding probability of its child. The tree is only walked
 *  by the operators: BreederNode itself has no breeding logic.
 *
 *  \par Life cycle
 *  registerParams() and init() visit the whole tree, in prefix order: the node's
 *  operator, then its children, then its next siblings. They are called by the
 *  replacement strategy's own registerParams() and init().
 *
 *  \par XML
 *  A node is written as the element of its operator, holding the elements of its
 *  children, as in the example above (write()); it is read back with
 *  readWithSystem(). The element name is the operator's type name in the
 *  Beagle::Factory; its attributes are read by the operator.
 */
class BreederNode : public Object
{

public:

	//! BreederNode allocator type.
	typedef AllocatorT<BreederNode, Object::Alloc>
		Alloc;
	//! BreederNode handle type.
	typedef PointerT<BreederNode, Object::Handle>
		Handle;
	//! BreederNode bag type.
	typedef ContainerT<BreederNode, Object::Bag>
		Bag;

	BreederNode(PointerT<BreederOp, Operator::Handle> inBreederOp = NULL,
	            PointerT<BreederNode, Object::Handle> inFirstChild = NULL,
	            PointerT<BreederNode, Object::Handle> inNextSibling = NULL);
	//! Destroys the node; the operator and the linked nodes are released through their handles.
	virtual ~BreederNode()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	BreederOp* getBreederOp() const;

	/*!
	 *  \brief  Returns the first child of this node; the others follow as its siblings.
	 *  \return Reference to the node's handle to its first child, NULL for a leaf;
	 *    valid while the node lives and its child is not replaced. A reference
	 *    rather than a copy, so that walking the tree from several breeding
	 *    threads does not write the child's reference count.
	 */
	inline const PointerT<BreederNode, Object::Handle>& getFirstChild() const
	{
		Beagle_StackTraceBeginM();
		return mChild;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the next sibling of this node.
	 *  \return Reference to the node's handle to its next sibling, NULL for the
	 *    last child of its parent; valid while the node lives and its sibling is
	 *    not replaced (see getFirstChild()).
	 */
	inline const PointerT<BreederNode, Object::Handle>& getNextSibling() const
	{
		Beagle_StackTraceBeginM();
		return mSibling;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the breeder operator of this node.
	 *  \param inBreederOp Operator; it is not registered or initialized here.
	 */
	inline void setBreederOp(PointerT<BreederOp, Operator::Handle> inBreederOp)
	{
		Beagle_StackTraceBeginM();
		mBreederOp = inBreederOp;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the first child of this node, replacing the whole list of children.
	 *  \param inChild New first child (with its siblings), or NULL.
	 */
	inline void setFirstChild(PointerT<BreederNode, Object::Handle> inChild)
	{
		Beagle_StackTraceBeginM();
		mChild = inChild;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the next sibling of this node, replacing the rest of the chain.
	 *  \param inSibling New next sibling (with the siblings that follow it), or NULL.
	 */
	inline void setNextSibling(PointerT<BreederNode, Object::Handle> inSibling)
	{
		Beagle_StackTraceBeginM();
		mSibling = inSibling;
		Beagle_StackTraceEndM();
	}

private:
	PointerT<BreederOp, Operator::Handle> mBreederOp;  //!< Operator of the node; NULL if none.
	PointerT<BreederNode, Object::Handle> mChild;      //!< First child; NULL for a leaf.
	PointerT<BreederNode, Object::Handle> mSibling;    //!< Next sibling; NULL for the last child.

public:
	virtual void read(Beagle::XML::ConstIterator inIter);       // Undefined read method!
};

}

#endif // Beagle_Core_BreederNode_hpp
