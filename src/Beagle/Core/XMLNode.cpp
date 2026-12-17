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
 *  \file   Beagle/Core/XMLNode.cpp
 *  \brief  Implementation of the class Beagle::XML::Node and of the element name escaping.
 */

#include "Beagle/Core/XMLNode.hpp"
#include "Beagle/Core/XMLNames.hpp"

#include <cstdio>

using namespace Beagle::XML;


Node::Node() :
	mType(eRoot),
	mParent(0),
	mFirstChild(0),
	mLastChild(0),
	mPrevSibling(0),
	mNextSibling(0)
{ }


Node::Node(const std::string& inValue, NodeType inType) :
	mType(inType),
	mValue(inValue),
	mParent(0),
	mFirstChild(0),
	mLastChild(0),
	mPrevSibling(0),
	mNextSibling(0)
{ }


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


Node::~Node()
{
	eraseChildren();
}


void Node::copyChildren(const Node& inNode)
{
	for(const Node* lChild = inNode.mFirstChild; lChild != 0; lChild = lChild->mNextSibling) {
		Node* lCopy = addChild(lChild->mValue, lChild->mType);
		lCopy->mAttributes = lChild->mAttributes;
		lCopy->copyChildren(*lChild);
	}
}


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


bool Node::isDefined(const std::string& inName) const
{
	for(AttributeList::const_iterator lIter = mAttributes.begin(); lIter != mAttributes.end(); ++lIter) {
		if(lIter->first == inName) return true;
	}
	return false;
}


unsigned int Node::getChildCount() const
{
	unsigned int lCount = 0;
	for(const Node* lChild = mFirstChild; lChild != 0; lChild = lChild->mNextSibling) ++lCount;
	return lCount;
}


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

bool isNameStartChar(unsigned char inChar)
{
	return ((inChar >= 'A') && (inChar <= 'Z')) || ((inChar >= 'a') && (inChar <= 'z')) ||
		(inChar == '_') || (inChar == ':') || (inChar >= 0x80);
}

bool isNameChar(unsigned char inChar)
{
	return isNameStartChar(inChar) || ((inChar >= '0') && (inChar <= '9')) ||
		(inChar == '-') || (inChar == '.');
}

int hexValue(char inChar)
{
	if((inChar >= '0') && (inChar <= '9')) return inChar - '0';
	if((inChar >= 'A') && (inChar <= 'F')) return inChar - 'A' + 10;
	if((inChar >= 'a') && (inChar <= 'f')) return inChar - 'a' + 10;
	return -1;
}

// Return the code of the escape sequence _xHHHH_ at position inPos of inName, or -1.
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

// True if inName holds '_', 'x' and four hexadecimal digits at position inPos.
bool startsHexSequence(const std::string& inName, std::string::size_type inPos)
{
	if((inPos + 6 > inName.size()) || (inName[inPos] != '_') || (inName[inPos + 1] != 'x')) return false;
	for(std::string::size_type i = inPos + 2; i < inPos + 6; ++i) {
		if(hexValue(inName[i]) < 0) return false;
	}
	return true;
}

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

bool startsWith(const std::string& inText, std::string::size_type inPos, const char* inPrefix)
{
	return inText.compare(inPos, std::char_traits<char>::length(inPrefix), inPrefix) == 0;
}

} // namespace


bool Beagle::XML::detail::isValidName(const std::string& inName)
{
	if(inName.empty() || !isNameStartChar(inName[0])) return false;
	for(std::string::size_type i = 1; i < inName.size(); ++i) {
		if(!isNameChar(inName[i])) return false;
	}
	return true;
}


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


std::string Beagle::XML::detail::encodeInvalidTagNames(const std::string& inText)
{
	std::string            lResult;
	std::string::size_type lPos = 0;
	while(lPos < inText.size()) {
		const std::string::size_type lOpen = inText.find('<', lPos);
		if(lOpen == std::string::npos) break;
		lResult.append(inText, lPos, lOpen - lPos);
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
			lResult.append(inText, lOpen, lClose - lOpen);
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
			lResult.append(inText, lOpen, lClose - lOpen);
			lPos = lClose;
			continue;
		}
		// Start or end tag: the name ends at white space, '/' or '>', as PACC read it.
		std::string::size_type lNameBegin = lOpen + 1;
		if((lNameBegin < inText.size()) && (inText[lNameBegin] == '/')) ++lNameBegin;
		std::string::size_type lNameEnd = inText.find_first_of(" \t\r\n/>", lNameBegin);
		if(lNameEnd == std::string::npos) lNameEnd = inText.size();
		lResult.append(inText, lOpen, lNameBegin - lOpen);
		const std::string lName = inText.substr(lNameBegin, lNameEnd - lNameBegin);
		if(!lName.empty() && !isValidName(lName))
			lResult += encodeName(lName);
		else
			lResult += lName;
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
		lResult.append(inText, lNameEnd, lTagEnd - lNameEnd);
		lPos = lTagEnd;
	}
	if(lPos < inText.size()) lResult.append(inText, lPos, std::string::npos);
	return lResult;
}
