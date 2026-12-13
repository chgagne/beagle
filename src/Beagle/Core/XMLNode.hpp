/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  The names are those of PACC's XML classes (Document, Node, ConstIterator,
 *  ConstFinder, Streamer, eData, eString), which Open BEAGLE used up to 4.0.
 *  pugixml parses and writes the markup; it never appears in these headers.
 */
namespace XML
{

/*!
 *  \brief Types of tree node (same enumerators and order as Beagle::XML::NodeType).
 *  \ingroup Core
 */
enum NodeType {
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

//! Attribute name/value pairs of a node, in document order.
typedef std::vector< std::pair<std::string,std::string> > AttributeList;

/*!
 *  \class Node Beagle/Core/XMLNode.hpp "Beagle/Core/XMLNode.hpp"
 *  \brief Node of a parsed XML tree.
 *  \ingroup Core
 *
 *  getValue() is the element name for eData nodes (decoded, see decodeName()),
 *  the text for eString nodes (leading and trailing white space removed, as
 *  PACC did), the content of comments, CDATA sections and processing
 *  instructions, and "xml" for the declaration. getAttribute() returns the
 *  empty string for an absent attribute.
 *
 *  A node owns its children. Nodes are normally built by Document::parse; a
 *  node can also be built on its own, for instance a text node wrapping a value.
 */
class Node
{
public:

	//! Construct an empty root node.
	Node();
	//! Construct a node of type \c inType with value \c inValue.
	Node(const std::string& inValue, NodeType inType=eData);
	//! Deep copy of node \c inNode and of its children (the copy has no parent).
	Node(const Node& inNode);
	//! Replace this node's content and children with a deep copy of \c inNode.
	Node& operator=(const Node& inNode);
	~Node();

	//! Return the first child of this node, or NULL.
	const Node* getFirstChild() const {return mFirstChild;}
	//! Return the last child of this node, or NULL.
	const Node* getLastChild() const {return mLastChild;}
	//! Return the next sibling of this node, or NULL.
	const Node* getNextSibling() const {return mNextSibling;}
	//! Return the previous sibling of this node, or NULL.
	const Node* getPreviousSibling() const {return mPrevSibling;}
	//! Return the parent of this node, or NULL.
	const Node* getParent() const {return mParent;}
	//! Return the node type.
	const NodeType& getType() const {return mType;}
	//! Return the node value (element name for eData nodes).
	const std::string& getValue() const {return mValue;}
	//! Return the value of attribute \c inName, or the empty string if it is absent.
	const std::string& getAttribute(const std::string& inName) const;
	//! Return true if attribute \c inName is defined.
	bool isDefined(const std::string& inName) const;
	//! Return the attributes in document order.
	const AttributeList& getAttributes() const {return mAttributes;}
	//! Return the number of children.
	unsigned int getChildCount() const;

	//! Set attribute \c inName to \c inValue (replacing a previous value).
	void setAttribute(const std::string& inName, const std::string& inValue);
	//! Append a new child of type \c inType and value \c inValue; return it.
	Node* addChild(const std::string& inValue, NodeType inType=eData);
	//! Delete all children.
	void eraseChildren();

private:

	NodeType      mType;        //!< Node type.
	std::string   mValue;       //!< Node value.
	AttributeList mAttributes;  //!< Attributes, in document order.
	Node*         mParent;      //!< Parent node.
	Node*         mFirstChild;  //!< First child (owned).
	Node*         mLastChild;   //!< Last child.
	Node*         mPrevSibling; //!< Previous sibling.
	Node*         mNextSibling; //!< Next sibling.

	void copyChildren(const Node& inNode);

};

/*!
 *  \brief Return true if \c inName is a valid XML element name.
 *
 *  ASCII letters, '_' and ':' may start a name; digits, '-' and '.' may also
 *  follow. Bytes of 0x80 and above (UTF-8 sequences) are accepted anywhere, as
 *  pugixml does.
 */
bool isValidName(const std::string& inName);

/*!
 *  \brief Escape element name \c inName so that it is a valid XML name.
 *
 *  Each character that is invalid at its position becomes _xHHHH_ (its code,
 *  four upper-case hexadecimal digits), as in .NET's XmlConvert.EncodeName: "0"
 *  becomes "_x0030_", "-2.5" becomes "_x002D_2.5". A literal '_' followed by
 *  'x' and four hexadecimal digits is escaped ("_x005F_"), so that decodeName()
 *  is exact.
 *  Every other valid name is returned unchanged.
 */
std::string encodeName(const std::string& inName);

//! Reverse encodeName(): replace each _xHHHH_ sequence by the character (in UTF-8).
std::string decodeName(const std::string& inName);

/*!
 *  \brief Escape, in XML text \c inText, the element names that are not valid XML names.
 *
 *  Open BEAGLE before 4.0 wrote GP primitive names as element names, for
 *  example <0/>, which XML parsers reject. This rewrites the name after each
 *  '<' or '</' (up to white space, '/' or '>', as PACC read it) with
 *  encodeName() when it is not a valid name, outside comments, CDATA sections,
 *  processing instructions and document type declarations. Document::parse
 *  applies it before parsing.
 */
std::string encodeInvalidTagNames(const std::string& inText);

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLNode_hpp
