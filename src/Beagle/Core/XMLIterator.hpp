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
 */

#ifndef Beagle_Core_XMLIterator_hpp
#define Beagle_Core_XMLIterator_hpp

#include <stdexcept>

#include "Beagle/Core/XMLNode.hpp"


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
 *  \brief Iterator over sibling nodes of an XML tree (as Beagle::XML::ConstIterator).
 *  \ingroup Core
 *
 *  \code
 *  for(ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) { ... }
 *  \endcode
 *  An iterator that points to no node converts to false; it must not be
 *  dereferenced, incremented or decremented (checked in Debug builds).
 */
class ConstIterator
{
public:

	//! Construct an iterator that points to no node.
	ConstIterator() :
		mNode(0)
	{ }
	//! Construct an iterator on node \c inNode.
	ConstIterator(const Node* inNode) :
		mNode(inNode)
	{ }

	//! Move to the next sibling (prefix).
	ConstIterator& operator++()
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot increment an invalid XML iterator!");
		mNode = mNode->getNextSibling();
		return *this;
	}

	//! Move to the next sibling (postfix).
	ConstIterator operator++(int)
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot increment an invalid XML iterator!");
		ConstIterator lTmp = *this;
		mNode = mNode->getNextSibling();
		return lTmp;
	}

	//! Move to the previous sibling (prefix).
	ConstIterator& operator--()
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot decrement an invalid XML iterator!");
		mNode = mNode->getPreviousSibling();
		return *this;
	}

	//! Move to the previous sibling (postfix).
	ConstIterator operator--(int)
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot decrement an invalid XML iterator!");
		ConstIterator lTmp = *this;
		mNode = mNode->getPreviousSibling();
		return lTmp;
	}

	//! Return the current node.
	const Node& operator*() const
	{
		Beagle_XMLIteratorAssertM(mNode, "Cannot dereference an invalid XML iterator!");
		return *mNode;
	}

	//! Return a pointer to the current node.
	const Node* operator->() const
	{
		Beagle_XMLIteratorAssertM(mNode, "Invalid XML iterator!");
		return mNode;
	}

	//! Return true if both iterators point to the same node.
	bool operator==(const ConstIterator& inIter) const { return mNode == inIter.mNode; }
	//! Return true if the iterators point to different nodes.
	bool operator!=(const ConstIterator& inIter) const { return mNode != inIter.mNode; }
	//! Return true if the iterator points to a node.
	operator bool() const { return mNode != 0; }

protected:

	const Node* mNode; //!< Current node.
};

} // namespace XML
} // namespace Beagle

// Used only in the inline members above.
#undef Beagle_XMLIteratorAssertM

#endif // Beagle_Core_XMLIterator_hpp
