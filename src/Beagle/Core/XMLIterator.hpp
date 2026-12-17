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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/XMLIterator.hpp
 *  \brief  Definition of the class Beagle::XML::ConstIterator.
 *
 *  Declares Beagle::XML::ConstIterator, the iterator over sibling nodes of a
 *  parsed XML tree with which Beagle objects read themselves.
 */

#ifndef Beagle_Core_XMLIterator_hpp
#define Beagle_Core_XMLIterator_hpp

#include <stdexcept>

#include "Beagle/Core/XMLNode.hpp"


/*!
 *  \def   Beagle_XMLIteratorAssertM
 *  \brief Throws std::logic_error with \p MESSAGE if \p COND is false; does nothing with BEAGLE_NDEBUG.
 *  \param COND    Condition checked, that the iterator points to a node.
 *  \param MESSAGE Message of the exception.
 *
 *  Used only by the inline members of Beagle::XML::ConstIterator, and undefined
 *  at the end of the header.
 */
#ifndef BEAGLE_NDEBUG
#define Beagle_XMLIteratorAssertM(COND, MESSAGE) \
	do { \
		if(!(COND)) throw std::logic_error(MESSAGE); \
	} while(0)
#else
#define Beagle_XMLIteratorAssertM(COND, MESSAGE) \
	do { \
	} while(0)
#endif


namespace Beagle
{
namespace XML
{

/*!
 *  \class ConstIterator Beagle/Core/XMLIterator.hpp "Beagle/Core/XMLIterator.hpp"
 *  \brief Read-only iterator over the sibling nodes of a parsed XML tree.
 *  \ingroup Core
 *
 *  A ConstIterator is a pointer to a Beagle::XML::Node. Incrementing it moves to
 *  the next sibling, decrementing to the previous one; to go down a level, take
 *  the node's first child with `lIter->getFirstChild()`, which converts to a new
 *  iterator. The usual loop over the children of an element is
 *  \code
 *  for(ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
 *    if(lChild->getType() != Beagle::XML::eData) continue;
 *    ...
 *  }
 *  \endcode
 *  An iterator that points to no node (default-constructed, or moved past the
 *  last sibling) converts to false; it must not be dereferenced, incremented or
 *  decremented. Debug builds check this and throw std::logic_error; with
 *  BEAGLE_NDEBUG the check is removed. The iterator does not own the node: it
 *  is valid as long as the Beagle::XML::Document that holds the tree.
 *
 *  The interface is that of PACC's XML::ConstIterator, the type that
 *  Beagle::Object::read() and its overrides take.
 *
 *  \sa Beagle::XML::Node, Beagle::XML::ConstFinder
 */
class ConstIterator
{
public:

	/*!
	 *  \brief Constructs an iterator that points to no node.
	 */
	ConstIterator() :
		mNode(0)
	{ }
	/*!
	 *  \brief Constructs an iterator on a node.
	 *  \param inNode Node pointed to; NULL gives an iterator that points to no node.
	 */
	ConstIterator(const Node* inNode) :
		mNode(inNode)
	{ }

	/*!
	 *  \brief Moves to the next sibling (prefix form).
	 *  \return Reference to this iterator, which points to no node if there was no next sibling.
	 */
	ConstIterator& operator++()
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot increment an invalid XML iterator!");
		mNode = mNode->getNextSibling();
		return *this;
	}

	/*!
	 *  \brief Moves to the next sibling (postfix form).
	 *  \return A copy of the iterator taken before the move.
	 */
	ConstIterator operator++(int)
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot increment an invalid XML iterator!");
		ConstIterator lTmp = *this;
		mNode = mNode->getNextSibling();
		return lTmp;
	}

	/*!
	 *  \brief Moves to the previous sibling (prefix form).
	 *  \return Reference to this iterator, which points to no node if there was no previous sibling.
	 */
	ConstIterator& operator--()
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot decrement an invalid XML iterator!");
		mNode = mNode->getPreviousSibling();
		return *this;
	}

	/*!
	 *  \brief Moves to the previous sibling (postfix form).
	 *  \return A copy of the iterator taken before the move.
	 */
	ConstIterator operator--(int)
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot decrement an invalid XML iterator!");
		ConstIterator lTmp = *this;
		mNode = mNode->getPreviousSibling();
		return lTmp;
	}

	/*!
	 *  \brief Returns the node pointed to.
	 *  \return Reference to the node.
	 */
	const Node& operator*() const
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot dereference an invalid XML iterator!");
		return *mNode;
	}

	/*!
	 *  \brief Gives access to the members of the node pointed to.
	 *  \return Pointer to the node.
	 */
	const Node* operator->() const
	{
		Beagle_XMLIteratorAssertM(mNode, "Invalid XML iterator!");
		return mNode;
	}

	/*!
	 *  \brief Tests whether two iterators point to the same node.
	 *  \param inIter Iterator compared.
	 *  \return True if both point to the same node, or both to no node.
	 */
	bool operator==(const ConstIterator& inIter) const { return mNode == inIter.mNode; }
	/*!
	 *  \brief Tests whether two iterators point to different nodes.
	 *  \param inIter Iterator compared.
	 *  \return True if they point to different nodes.
	 */
	bool operator!=(const ConstIterator& inIter) const { return mNode != inIter.mNode; }
	/*!
	 *  \brief Tests whether the iterator points to a node.
	 *  \return True if it points to a node, false if not.
	 */
	operator bool() const { return mNode != 0; }

protected:

	const Node* mNode; //!< Node pointed to, NULL for none.
};

} // namespace XML
} // namespace Beagle

// Used only in the inline members above.
#undef Beagle_XMLIteratorAssertM

#endif // Beagle_Core_XMLIterator_hpp
