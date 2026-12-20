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
 *  \file   Beagle/Core/XMLNode.cpp
 *  \brief  Implementation of the class Beagle::XML::Node and of the element name escaping.
 *
 *  Also defines the internal name helpers declared in `Beagle/Core/XMLNames.hpp`.
 */

#include "Beagle/Core/XMLNode.hpp"
#include "Beagle/Core/XMLNames.hpp"

#include <cstdio>

using namespace Beagle::XML;


/*!
 *  \brief Constructs an empty root node (type eRoot, no value, no parent).
 */
Node::Node() :
	mType(eRoot),
	mParent(0),
	mFirstChild(0),
	mLastChild(0),
	mPrevSibling(0),
	mNextSibling(0)
{ }


/*!
 *  \brief Constructs a node with no parent and no child.
 *  \param inValue Value of the node (element name, text...; see the class description).
 *  \param inType Type of the node.
 */
Node::Node(const std::string& inValue, NodeType inType) :
	mType(inType),
	mValue(inValue),
	mParent(0),
	mFirstChild(0),
	mLastChild(0),
	mPrevSibling(0),
	mNextSibling(0)
{ }


/*!
 *  \brief Constructs a deep copy of a node and of its subtree.
 *  \param inNode Node copied: its type, value, attributes and, recursively, its
 *    children. The copy has no parent and no sibling.
 */
Node::Node(const Node& inNode) :
	mType(inNode.mType),
	mValue(inNode.mValue),
	mAttributes(inNode.mAttributes),
	mParent(0),
	mFirstChild(0),
	mLastChild(0),
	mPrevSibling(0),
	mNextSibling(0)
{
	copyChildren(inNode);
}


/*!
 *  \brief Replaces this node's type, value, attributes and children by a deep copy of another node's.
 *  \param inNode Node copied.
 *  \return Reference to this node.
 *
 *  The previous children are deleted. The node keeps its own parent and
 *  siblings. Assigning a node to itself does nothing.
 */
Node& Node::operator=(const Node& inNode)
{
	if(&inNode == this) return *this;
	eraseChildren();
	mType = inNode.mType;
	mValue = inNode.mValue;
	mAttributes = inNode.mAttributes;
	copyChildren(inNode);
	return *this;
}


/*!
 *  \brief Destroys the node and, recursively, its children.
 *
 *  The node is not unlinked from its parent: delete a node only through its
 *  parent (eraseChildren()) or when it has no parent.
 */
Node::~Node()
{
	eraseChildren();
}


/*!
 *  \brief Appends to this node a deep copy of each child of another node.
 *  \param inNode Node whose children are copied, in order.
 */
void Node::copyChildren(const Node& inNode)
{
	for(const Node* lChild = inNode.mFirstChild; lChild != 0; lChild = lChild->mNextSibling) {
		Node* lCopy = addChild(lChild->mValue, lChild->mType);
		lCopy->mAttributes = lChild->mAttributes;
		lCopy->copyChildren(*lChild);
	}
}


/*!
 *  \brief Deletes all the children of this node, and their subtrees.
 */
void Node::eraseChildren()
{
	Node* lChild = mFirstChild;
	while(lChild != 0) {
		Node* lNext = lChild->mNextSibling;
		delete lChild;
		lChild = lNext;
	}
	mFirstChild = mLastChild = 0;
}


/*!
 *  \brief Appends a new child to this node.
 *  \param inValue Value of the child.
 *  \param inType Type of the child.
 *  \return Pointer to the new child, owned by this node.
 */
Node* Node::addChild(const std::string& inValue, NodeType inType)
{
	Node* lChild = new Node(inValue, inType);
	lChild->mParent = this;
	if(mLastChild == 0)
		mFirstChild = lChild;
	else {
		mLastChild->mNextSibling = lChild;
		lChild->mPrevSibling = mLastChild;
	}
	mLastChild = lChild;
	return lChild;
}


/*!
 *  \brief Returns the value of an attribute.
 *  \param inName Name of the attribute. The empty name returns the node value,
 *    as in PACC, which stored the value under the attribute name "".
 *  \return The attribute value, or an empty string if the node has no attribute
 *    of that name. Use isDefined() to tell an absent attribute from an empty one.
 */
const std::string& Node::getAttribute(const std::string& inName) const
{
	static const std::string lEmpty;
	// PACC kept the node value under the attribute name "".
	if(inName.empty()) return mValue;
	for(AttributeList::const_iterator lIter = mAttributes.begin(); lIter != mAttributes.end(); ++lIter) {
		if(lIter->first == inName) return lIter->second;
	}
	return lEmpty;
}


/*!
 *  \brief Tests whether the node has an attribute.
 *  \param inName Name of the attribute.
 *  \return True if the attribute is present, even with an empty value.
 */
bool Node::isDefined(const std::string& inName) const
{
	for(AttributeList::const_iterator lIter = mAttributes.begin(); lIter != mAttributes.end(); ++lIter) {
		if(lIter->first == inName) return true;
	}
	return false;
}


/*!
 *  \brief Returns the number of children, counted along the list.
 *  \return The number of children, of every type.
 */
unsigned int Node::getChildCount() const
{
	unsigned int lCount = 0;
	for(const Node* lChild = mFirstChild; lChild != 0; lChild = lChild->mNextSibling) ++lCount;
	return lCount;
}


/*!
 *  \brief Sets an attribute, replacing its value if it is present, appending it otherwise.
 *  \param inName Name of the attribute.
 *  \param inValue New value.
 */
void Node::setAttribute(const std::string& inName, const std::string& inValue)
{
	for(AttributeList::iterator lIter = mAttributes.begin(); lIter != mAttributes.end(); ++lIter) {
		if(lIter->first == inName) {
			lIter->second = inValue;
			return;
		}
	}
	mAttributes.push_back(std::make_pair(inName, inValue));
}


namespace
{

/*!
 *  \brief Tests whether a byte may start an XML name: an ASCII letter, '_', ':' or a byte of 0x80 and above.
 */
bool isNameStartChar(unsigned char inChar)
{
	return ((inChar >= 'A') && (inChar <= 'Z')) || ((inChar >= 'a') && (inChar <= 'z')) ||
		(inChar == '_') || (inChar == ':') || (inChar >= 0x80);
}

/*!
 *  \brief Tests whether a byte may follow in an XML name: a start byte, a digit, '-' or '.'.
 */
bool isNameChar(unsigned char inChar)
{
	return isNameStartChar(inChar) || ((inChar >= '0') && (inChar <= '9')) ||
		(inChar == '-') || (inChar == '.');
}

/*!
 *  \brief Returns the value of a hexadecimal digit, or -1 if the character is not one.
 */
int hexValue(char inChar)
{
	if((inChar >= '0') && (inChar <= '9')) return inChar - '0';
	if((inChar >= 'A') && (inChar <= 'F')) return inChar - 'A' + 10;
	if((inChar >= 'a') && (inChar <= 'f')) return inChar - 'a' + 10;
	return -1;
}

/*!
 *  \brief Returns the code of the escape sequence `_xHHHH_` at position \p inPos of \p inName, or -1 if there is none.
 */
long escapeAt(const std::string& inName, std::string::size_type inPos)
{
	if((inPos + 7 > inName.size()) || (inName[inPos] != '_') || (inName[inPos + 1] != 'x') ||
	   (inName[inPos + 6] != '_')) return -1;
	long lCode = 0;
	for(std::string::size_type i = inPos + 2; i < inPos + 6; ++i) {
		const int lDigit = hexValue(inName[i]);
		if(lDigit < 0) return -1;
		lCode = (lCode * 16) + lDigit;
	}
	return lCode;
}

/*!
 *  \brief Tests whether \p inName holds '_', 'x' and four hexadecimal digits at position \p inPos.
 */
bool startsHexSequence(const std::string& inName, std::string::size_type inPos)
{
	if((inPos + 6 > inName.size()) || (inName[inPos] != '_') || (inName[inPos + 1] != 'x')) return false;
	for(std::string::size_type i = inPos + 2; i < inPos + 6; ++i) {
		if(hexValue(inName[i]) < 0) return false;
	}
	return true;
}

/*!
 *  \brief Appends the UTF-8 encoding of a code point up to 0xFFFF (one to three bytes).
 */
void appendUTF8(std::string& ioString, long inCode)
{
	if(inCode < 0x80)
		ioString += char(inCode);
	else if(inCode < 0x800) {
		ioString += char(0xC0 | (inCode >> 6));
		ioString += char(0x80 | (inCode & 0x3F));
	} else {
		ioString += char(0xE0 | (inCode >> 12));
		ioString += char(0x80 | ((inCode >> 6) & 0x3F));
		ioString += char(0x80 | (inCode & 0x3F));
	}
}

/*!
 *  \brief Tests whether \p inText holds \p inPrefix at position \p inPos.
 */
bool startsWith(const std::string& inText, std::string::size_type inPos, const char* inPrefix)
{
	return inText.compare(inPos, std::char_traits<char>::length(inPrefix), inPrefix) == 0;
}

} // namespace


/*!
 *  \brief Tests whether a string is a valid XML element name.
 *  \param inName Name tested.
 *  \return True if \p inName is not empty, starts with an ASCII letter, '_' or
 *    ':', and continues with those, digits, '-' or '.'. Bytes of 0x80 and above
 *    (UTF-8 sequences) are accepted anywhere, as pugixml does.
 */
bool Beagle::XML::detail::isValidName(const std::string& inName)
{
	if(inName.empty() || !isNameStartChar(inName[0])) return false;
	for(std::string::size_type i = 1; i < inName.size(); ++i) {
		if(!isNameChar(inName[i])) return false;
	}
	return true;
}


/*!
 *  \brief Escapes an element name so that it is a valid XML name.
 *  \param inName Name to escape.
 *  \return \p inName itself when it is valid and holds no "_x"; otherwise the
 *    name with each byte that is invalid at its position replaced by `_xHHHH_`,
 *    its code in four upper-case hexadecimal digits.
 *
 *  The scheme is that of .NET's XmlConvert.EncodeName: "0" becomes `_x0030_` and
 *  "-2.5" becomes `_x002D_2.5`. A literal '_' followed by 'x' and four
 *  hexadecimal digits is escaped too (`_x005F_`), so that decodeName() returns
 *  exactly \p inName. Beagle::XML::Streamer::openTag() applies it to every name.
 */
std::string Beagle::XML::detail::encodeName(const std::string& inName)
{
	if(isValidName(inName) && (inName.find("_x") == std::string::npos)) return inName;
	std::string lResult;
	lResult.reserve(inName.size() + 8);
	for(std::string::size_type i = 0; i < inName.size(); ++i) {
		const unsigned char lChar = inName[i];
		const bool          lValid = (i == 0) ? isNameStartChar(lChar) : isNameChar(lChar);
		// A literal '_' followed by 'x' and four hexadecimal digits is always
		// escaped: whatever follows, the decoder could otherwise see a sequence.
		if(lValid && !((lChar == '_') && startsHexSequence(inName, i)))
			lResult += char(lChar);
		else {
			char lBuffer[8];
			std::snprintf(lBuffer, sizeof(lBuffer), "_x%04X_", (unsigned int)lChar);
			lResult += lBuffer;
		}
	}
	return lResult;
}


/*!
 *  \brief Reverses the escaping of element names: replaces each `_xHHHH_` sequence by its character.
 *  \param inName Name, possibly escaped.
 *  \return The name with each `_xHHHH_` sequence replaced by the UTF-8 encoding of
 *    the code HHHH; \p inName unchanged when it holds no "_x".
 *
 *  Beagle::XML::Streamer writes element names that are not valid XML names
 *  escaped ("0" as `_x0030_`, see detail::encodeName()), and
 *  Beagle::XML::Document::parse() decodes the names of the element nodes it
 *  builds. Code that reads element names from XML text by other means, such as
 *  Beagle::GP::PrimitiveUsageStatsOp, calls decodeName() to get the original
 *  name back.
 */
std::string Beagle::XML::decodeName(const std::string& inName)
{
	if(inName.find("_x") == std::string::npos) return inName;
	std::string lResult;
	lResult.reserve(inName.size());
	for(std::string::size_type i = 0; i < inName.size();) {
		const long lCode = escapeAt(inName, i);
		if(lCode >= 0) {
			appendUTF8(lResult, lCode);
			i += 7;
		} else
			lResult += inName[i++];
	}
	return lResult;
}


namespace
{

/*!
 *  \brief Tests whether the name `inText[inBegin, inEnd)` is not empty and not a valid XML name.
 */
bool isInvalidNameRange(const std::string& inText, std::string::size_type inBegin, std::string::size_type inEnd)
{
	if(inEnd <= inBegin) return false;
	if(!isNameStartChar((unsigned char)inText[inBegin])) return true;
	for(std::string::size_type i = inBegin + 1; i < inEnd; ++i) {
		if(!isNameChar((unsigned char)inText[i])) return true;
	}
	return false;
}

/*!
 *  \brief Scans XML text for tag names that are not valid XML names, as
 *    Beagle::XML::detail::encodeInvalidTagNames() describes.
 *  \param inText XML text, in UTF-8.
 *  \param ioResult With null, nothing is copied and the scan stops at the first
 *    invalid name; otherwise receives \p inText with each invalid name encoded.
 *  \return True if a start or end tag has a non-empty name that is not valid.
 *
 *  The one scanner of encodeInvalidTagNames() and hasInvalidTagName(), so that
 *  both find the same names.
 */
bool scanInvalidTagNames(const std::string& inText, std::string* ioResult)
{
	bool                   lFound = false;
	std::string::size_type lPos = 0;
	while(lPos < inText.size()) {
		const std::string::size_type lOpen = inText.find('<', lPos);
		if(lOpen == std::string::npos) break;
		if(ioResult != NULL) ioResult->append(inText, lPos, lOpen - lPos);
		// Constructs that are not tags are copied unchanged.
		const char* lEnd = 0;
		if(startsWith(inText, lOpen, "<!--"))
			lEnd = "-->";
		else if(startsWith(inText, lOpen, "<![CDATA["))
			lEnd = "]]>";
		else if(startsWith(inText, lOpen, "<?"))
			lEnd = "?>";
		if(lEnd != 0) {
			std::string::size_type lClose = inText.find(lEnd, lOpen + 2);
			lClose = (lClose == std::string::npos) ? inText.size() : lClose + std::char_traits<char>::length(lEnd);
			if(ioResult != NULL) ioResult->append(inText, lOpen, lClose - lOpen);
			lPos = lClose;
			continue;
		}
		if(startsWith(inText, lOpen, "<!")) {
			// Document type declaration, with an optional internal subset in brackets.
			std::string::size_type lClose = lOpen + 2;
			int                    lDepth = 0;
			for(; lClose < inText.size(); ++lClose) {
				if(inText[lClose] == '[')
					++lDepth;
				else if(inText[lClose] == ']')
					--lDepth;
				else if((inText[lClose] == '>') && (lDepth <= 0))
					break;
			}
			lClose = (lClose < inText.size()) ? lClose + 1 : inText.size();
			if(ioResult != NULL) ioResult->append(inText, lOpen, lClose - lOpen);
			lPos = lClose;
			continue;
		}
		// Start or end tag: the name ends at white space, '/' or '>', as PACC read it.
		std::string::size_type lNameBegin = lOpen + 1;
		if((lNameBegin < inText.size()) && (inText[lNameBegin] == '/')) ++lNameBegin;
		std::string::size_type lNameEnd = inText.find_first_of(" \t\r\n/>", lNameBegin);
		if(lNameEnd == std::string::npos) lNameEnd = inText.size();
		const bool lInvalid = isInvalidNameRange(inText, lNameBegin, lNameEnd);
		if(lInvalid) {
			if(ioResult == NULL) return true;
			lFound = true;
		}
		if(ioResult != NULL) {
			ioResult->append(inText, lOpen, lNameBegin - lOpen);
			if(lInvalid)
				*ioResult += Beagle::XML::detail::encodeName(inText.substr(lNameBegin, lNameEnd - lNameBegin));
			else
				ioResult->append(inText, lNameBegin, lNameEnd - lNameBegin);
		}
		// Copy the rest of the tag unchanged, up to its closing '>': a '<' inside a
		// quoted attribute value is not the start of another tag.
		std::string::size_type lTagEnd = lNameEnd;
		while(lTagEnd < inText.size()) {
			const char lChar = inText[lTagEnd];
			if((lChar == '"') || (lChar == '\'')) {
				const std::string::size_type lQuote = inText.find(lChar, lTagEnd + 1);
				if(lQuote == std::string::npos) {
					lTagEnd = inText.size();
					break;
				}
				lTagEnd = lQuote + 1;
			} else if(lChar == '>') {
				++lTagEnd;
				break;
			} else
				++lTagEnd;
		}
		if(ioResult != NULL) ioResult->append(inText, lNameEnd, lTagEnd - lNameEnd);
		lPos = lTagEnd;
	}
	if((ioResult != NULL) && (lPos < inText.size())) ioResult->append(inText, lPos, std::string::npos);
	return lFound;
}

} // namespace


/*!
 *  \brief Escapes, in XML text, the element names that are not valid XML names.
 *  \param inText XML text, in UTF-8.
 *  \return The text with each invalid name of a start or end tag replaced by
 *    encodeName() of it; everything else unchanged.
 *
 *  Open BEAGLE before 4.0 wrote GP primitive names as element names, for example
 *  `<0/>`, which XML parsers reject. The text is scanned for '<':
 *  - comments, CDATA sections and processing instructions are copied up to
 *    their end ("-->", "]]>", "?>");
 *  - a document type declaration ("<!") is copied up to the '>' that is not
 *    inside its bracketed internal subset;
 *  - otherwise the '<' opens a start or end tag. Its name runs up to white
 *    space, '/' or '>', as PACC read it, and is replaced by encodeName() if it
 *    is not valid. The rest of the tag is copied up to its '>', skipping quoted
 *    attribute values, so that a '>' or '<' inside quotes does not end the tag.
 *
 *  So `<0/>` becomes `<_x0030_/>` and `<a>1</a>` is unchanged. Valid names
 *  that contain "_x" are not changed here; Beagle::XML::Document::parse() calls
 *  this function before parsing, and decodes all names afterwards.
 */
std::string Beagle::XML::detail::encodeInvalidTagNames(const std::string& inText)
{
	std::string lResult;
	lResult.reserve(inText.size());
	scanInvalidTagNames(inText, &lResult);
	return lResult;
}


/*!
 *  \brief Tests whether encodeInvalidTagNames() would change a text.
 *  \param inText XML text, in UTF-8.
 *  \return True if a start or end tag of \p inText has a non-empty name that is
 *    not a valid XML name (the same scan as encodeInvalidTagNames()).
 *
 *  Nothing is copied, and the scan stops at the first such name.
 *  Beagle::XML::Document::parse() calls encodeInvalidTagNames(), which copies the
 *  whole text, only when this returns true: only texts written before 4.0, with
 *  GP primitives such as `<0/>`, need it.
 */
bool Beagle::XML::detail::hasInvalidTagName(const std::string& inText)
{
	return scanInvalidTagNames(inText, NULL);
}
