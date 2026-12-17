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
 *  \file   Beagle/Core/XMLNode.hpp
 *  \brief  Definition of the class Beagle::XML::Node and of the element name escaping.
 *
 *  Declares the namespace Beagle::XML, the node types (Beagle::XML::NodeType),
 *  Beagle::XML::Node, a node of a parsed XML tree, and Beagle::XML::decodeName(),
 *  which reverses the escaping of element names.
 */

#ifndef Beagle_Core_XMLNode_hpp
#define Beagle_Core_XMLNode_hpp

#include <string>
#include <utility>
#include <vector>


namespace Beagle
{

/*!
 *  \namespace Beagle::XML
 *  \brief XML parsing and writing, built on pugixml.
 *  \ingroup Core
 *
 *  Configuration files, milestones and XML logs are read and written through
 *  this namespace. The names are those of PACC's XML classes (Document, Node,
 *  ConstIterator, ConstFinder, Streamer, eData, eString), which Open BEAGLE used
 *  up to 4.0; the classes keep their interface, so that the reading and writing
 *  code of every Beagle::Object was not changed. pugixml parses and writes the
 *  markup; it never appears in these headers, and Beagle links it privately.
 *
 *  \par Reading
 *  Beagle::XML::Document parses a stream or a file into a tree of
 *  Beagle::XML::Node objects. Objects read themselves from a
 *  Beagle::XML::ConstIterator on a node (Beagle::Object::read()): the iterator
 *  moves between siblings, and getFirstChild() goes down one level.
 *  Beagle::XML::ConstFinder finds nodes by a path such as "/Beagle/Vivarium".
 *
 *  \par Writing
 *  Beagle::XML::Streamer writes elements, attributes and text into an output
 *  stream as they are opened, filled and closed (Beagle::Object::write()).
 *
 *  \par Element names
 *  Open BEAGLE up to 4.0.0-alpha2 wrote GP primitive names as element names,
 *  some of which are not XML names (`<0/>`, `<-2.5/>`). The Streamer escapes such
 *  names as `_xHHHH_` sequences (`<_x0030_/>`), the Document accepts both forms,
 *  and Beagle::XML::decodeName() gives the original name back.
 */
namespace XML
{

/*!
 *  \brief Types of the nodes of a parsed XML tree (Beagle::XML::Node::getType()).
 *  \ingroup Core
 *
 *  The enumerators and their order are those of `PACC::XML::NodeType`, so that
 *  code written for PACC compiles unchanged. Reading code mostly tests for
 *  eData (an element) and eString (text).
 */
enum NodeType
{
	eCDATA,   //!< CDATA section (<![CDATA[ ... ]]>).
	eComment, //!< Comment (<!-- ... -->).
	eData,    //!< Element.
	eNoParse, //!< Unparsed content (kept for PACC compatibility; never produced).
	eDecl,    //!< XML declaration (<?xml ... ?>).
	ePI,      //!< Processing instruction (<? ... ?>).
	eRoot,    //!< Document root (internal).
	eSpecial, //!< Document type declaration (<!DOCTYPE ... >).
	eString   //!< Text.
};

//! Attribute (name, value) pairs of a node, in document order.
typedef std::vector<std::pair<std::string, std::string>> AttributeList;

/*!
 *  \class Node Beagle/Core/XMLNode.hpp "Beagle/Core/XMLNode.hpp"
 *  \brief Node of a parsed XML tree: an element, a text, a comment, or another node type.
 *  \ingroup Core
 *
 *  A node has a type (Beagle::XML::NodeType), a value, attributes and children.
 *  getValue() depends on the type:
 *  | Type | Value |
 *  |---|---|
 *  | eData | the element name (decoded, see Beagle::XML::decodeName()) |
 *  | eString | the text, with leading and trailing white space removed, as PACC did |
 *  | eComment, eCDATA | the content, unchanged |
 *  | ePI | the target and the content, separated by a space |
 *  | eDecl | "xml"; the declaration's version and encoding are attributes |
 *  | eSpecial | "DOCTYPE " followed by the declaration |
 *  | eRoot | empty: the invisible root of a Beagle::XML::Document |
 *  Text that is only white space (between elements) produces no node.
 *
 *  \par Data layout
 *  The children form a doubly linked list: each node points to its parent, its
 *  first and last children, and its previous and next siblings, as PACC's nodes
 *  did. Beagle::XML::ConstIterator walks the list. For the text
 *  \verbatim
    <Entry key="ec.pop.size">100</Entry>
    \endverbatim
 *  the tree is an eData node "Entry" with the attribute (key, ec.pop.size) and one
 *  child, an eString node "100". A node owns its children and deletes them when
 *  it is destroyed; copying a node copies its whole subtree. Attributes are kept
 *  in a vector, in document order, and looked up by a linear search.
 *
 *  Nodes are normally built by Beagle::XML::Document::parse(); a node can also be
 *  built on its own, for instance a text node wrapping a value to read.
 *
 *  \sa Beagle::XML::Document, Beagle::XML::ConstIterator
 */
class Node
{
public:

	Node();
	Node(const std::string& inValue, NodeType inType = eData);
	Node(const Node& inNode);
	Node& operator=(const Node& inNode);
	~Node();

	/*!
	 *  \brief Returns the first child of this node.
	 *  \return The first child, or NULL if the node has none.
	 */
	const Node* getFirstChild() const { return mFirstChild; }

	/*!
	 *  \brief Returns the last child of this node.
	 *  \return The last child, or NULL if the node has none.
	 */
	const Node* getLastChild() const { return mLastChild; }

	/*!
	 *  \brief Returns the next sibling of this node.
	 *  \return The next sibling, or NULL if the node is the last child.
	 */
	const Node* getNextSibling() const { return mNextSibling; }

	/*!
	 *  \brief Returns the previous sibling of this node.
	 *  \return The previous sibling, or NULL if the node is the first child.
	 */
	const Node* getPreviousSibling() const { return mPrevSibling; }

	/*!
	 *  \brief Returns the parent of this node.
	 *  \return The parent, or NULL for a node without one: the internal root of a
	 *    Beagle::XML::Document, or a node built on its own. The parent of a
	 *    document's root element is that internal root, of type eRoot.
	 */
	const Node* getParent() const { return mParent; }

	/*!
	 *  \brief Returns the node type.
	 *  \return The type, such as eData for an element or eString for text.
	 */
	const NodeType& getType() const { return mType; }

	/*!
	 *  \brief Returns the node value: the element name, the text, or the content (see the class description).
	 *  \return The value; for an element, its name, decoded.
	 */
	const std::string& getValue() const { return mValue; }

	const std::string& getAttribute(const std::string& inName) const;
	bool               isDefined(const std::string& inName) const;

	/*!
	 *  \brief Returns all the attributes.
	 *  \return The (name, value) pairs, in document order.
	 */
	const AttributeList& getAttributes() const { return mAttributes; }

	unsigned int getChildCount() const;
	void         setAttribute(const std::string& inName, const std::string& inValue);
	Node*        addChild(const std::string& inValue, NodeType inType = eData);
	void         eraseChildren();

private:

	NodeType      mType;        //!< Node type.
	std::string   mValue;       //!< Node value (see the class description).
	AttributeList mAttributes;  //!< Attributes, in document order.
	Node*         mParent;      //!< Parent node, NULL if none.
	Node*         mFirstChild;  //!< First child, NULL if none; the node owns all its children.
	Node*         mLastChild;   //!< Last child, NULL if none (for appending in constant time).
	Node*         mPrevSibling; //!< Previous sibling, NULL for a first child.
	Node*         mNextSibling; //!< Next sibling, NULL for a last child.

	void copyChildren(const Node& inNode);
};

std::string decodeName(const std::string& inName);

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLNode_hpp
