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
 *  \file   Beagle/Core/XMLDocument.cpp
 *  \brief  Implementation of the class Beagle::XML::Document (parsing with pugixml).
 */

#include "Beagle/Core/XMLDocument.hpp"
#include "Beagle/Core/XMLNames.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

#include "pugixml.hpp"

using namespace Beagle::XML;


namespace
{

/*!
 *  \brief pugixml options: every node type, entity decoding, end-of-line normalization.
 *
 *  Attribute white space is kept as written (PACC did not normalize it). Parsed as
 *  a fragment, as PACC did: text outside any element is kept, so that a bare value
 *  such as "0.485843" parses to one string root (GP::EphemeralT::read() relies on it).
 */
const unsigned int kParseOptions = (pugi::parse_full | pugi::parse_fragment) & ~pugi::parse_wconv_attribute;

/*!
 *  \brief Tests whether the text starts with a UTF-16 byte order mark or has a zero byte in its first two bytes.
 *
 *  Such text (UTF-16 or UTF-32) is left to pugixml's own detection and conversion.
 */
bool isWideEncoding(const std::string& inText)
{
	if(inText.size() < 2) return false;
	const unsigned char lC0 = inText[0], lC1 = inText[1];
	return ((lC0 == 0xFE) && (lC1 == 0xFF)) || ((lC0 == 0xFF) && (lC1 == 0xFE)) ||
		(lC0 == 0) || (lC1 == 0);
}

/*!
 *  \brief Tests whether the XML declaration at the start of the text names ISO-8859-1 (latin1), the encoding PACC declared.
 *
 *  Text with a UTF-8 byte order mark, or without a declaration, is not latin1.
 *  The comparison ignores case and accepts the spellings iso-8859-1, iso_8859-1,
 *  iso8859-1, latin1, latin-1 and l1.
 */
bool isDeclaredLatin1(const std::string& inText)
{
	if(inText.compare(0, 3, "\xEF\xBB\xBF") == 0) return false; // UTF-8 byte order mark
	// pugixml accepts the declaration after leading white space.
	std::string::size_type lStart = inText.find_first_not_of(" \t\r\n");
	if(lStart == std::string::npos) return false;
	if(inText.compare(lStart, 5, "<?xml") != 0) return false;
	const std::string::size_type lEnd = inText.find("?>", lStart);
	if(lEnd == std::string::npos) return false;
	std::string lDecl = inText.substr(lStart, lEnd - lStart);
	std::transform(lDecl.begin(), lDecl.end(), lDecl.begin(), [](unsigned char c) { return char(std::tolower(c)); });
	std::string::size_type lPos = lDecl.find("encoding");
	if(lPos == std::string::npos) return false;
	lPos = lDecl.find_first_of("\"'", lPos);
	if(lPos == std::string::npos) return false;
	const std::string::size_type lClose = lDecl.find(lDecl[lPos], lPos + 1);
	if(lClose == std::string::npos) return false;
	const std::string lEncoding = lDecl.substr(lPos + 1, lClose - lPos - 1);
	return (lEncoding == "iso-8859-1") || (lEncoding == "iso_8859-1") || (lEncoding == "iso8859-1") ||
		(lEncoding == "latin1") || (lEncoding == "latin-1") || (lEncoding == "l1");
}

/*!
 *  \brief Converts ISO-8859-1 text to UTF-8: bytes of 0x80 and above become two bytes.
 */
std::string latin1ToUTF8(const std::string& inText)
{
	std::string lResult;
	lResult.reserve(inText.size() + inText.size() / 8);
	for(std::string::size_type i = 0; i < inText.size(); ++i) {
		const unsigned char lChar = inText[i];
		if(lChar < 0x80)
			lResult += char(lChar);
		else {
			lResult += char(0xC0 | (lChar >> 6));
			lResult += char(0x80 | (lChar & 0x3F));
		}
	}
	return lResult;
}

/*!
 *  \brief Returns the text without leading and trailing blanks (space, tab, carriage return, line feed).
 */
std::string trim(const char* inText)
{
	const std::string            lText(inText);
	const std::string::size_type lBegin = lText.find_first_not_of(" \t\r\n");
	if(lBegin == std::string::npos) return std::string();
	const std::string::size_type lEnd = lText.find_last_not_of(" \t\r\n");
	return lText.substr(lBegin, lEnd - lBegin + 1);
}

/*!
 *  \brief Copies the children of pugixml node \p inSource, recursively, under \p ioDestination.
 *
 *  Element names are decoded, text is trimmed and dropped when empty, and
 *  node types without a Beagle::XML::NodeType equivalent are skipped.
 */
void convertChildren(const pugi::xml_node& inSource, Node& ioDestination)
{
	for(pugi::xml_node lChild = inSource.first_child(); lChild; lChild = lChild.next_sibling()) {
		switch(lChild.type()) {
			case pugi::node_element: {
				Node* lNode = ioDestination.addChild(decodeName(lChild.name()), eData);
				for(pugi::xml_attribute lAttr = lChild.first_attribute(); lAttr; lAttr = lAttr.next_attribute()) {
					lNode->setAttribute(lAttr.name(), lAttr.value());
				}
				convertChildren(lChild, *lNode);
				break;
			}
			case pugi::node_pcdata: {
				// PACC trimmed text and dropped white space between elements.
				const std::string lText = trim(lChild.value());
				if(!lText.empty()) ioDestination.addChild(lText, eString);
				break;
			}
			case pugi::node_cdata:
				ioDestination.addChild(lChild.value(), eCDATA);
				break;
			case pugi::node_comment:
				ioDestination.addChild(lChild.value(), eComment);
				break;
			case pugi::node_pi: {
				std::string lValue = lChild.name();
				if(*lChild.value() != '\0') lValue += std::string(" ") + lChild.value();
				ioDestination.addChild(lValue, ePI);
				break;
			}
			case pugi::node_declaration: {
				Node* lNode = ioDestination.addChild("xml", eDecl);
				for(pugi::xml_attribute lAttr = lChild.first_attribute(); lAttr; lAttr = lAttr.next_attribute()) {
					lNode->setAttribute(lAttr.name(), lAttr.value());
				}
				break;
			}
			case pugi::node_doctype:
				ioDestination.addChild(std::string("DOCTYPE ") + lChild.value(), eSpecial);
				break;
			default:
				break;
		}
	}
}

} // namespace


/*!
 *  \brief Constructs an empty document, with no root.
 */
Document::Document()
{ }


/*!
 *  \brief Constructs a document by parsing a stream.
 *  \param inStream Stream read to its end.
 *  \param inName Name of the stream (usually the file name), used in error
 *    messages; may be empty.
 *  \throw std::runtime_error If the stream holds malformed XML (see parse()).
 */
Document::Document(std::istream& inStream, const std::string& inName)
{
	parse(inStream, inName);
}


/*!
 *  \brief Destroys the document and its tree; iterators on it become invalid.
 */
Document::~Document()
{ }


/*!
 *  \brief Deletes every root node, leaving an empty document.
 */
void Document::eraseRoots()
{
	mRoot.eraseChildren();
}


/*!
 *  \brief Returns the first root element (the first root of type eData).
 *  \return Iterator on the root element, or an iterator that points to no node
 *    if the document has no element.
 */
ConstIterator Document::getFirstDataTag() const
{
	for(ConstIterator lTag = mRoot.getFirstChild(); lTag; ++lTag) {
		if(lTag->getType() == eData) return lTag;
	}
	return ConstIterator();
}


/*!
 *  \brief Returns the first root node, whatever its type.
 *  \return Iterator on the first root (the declaration, when there is one), or an
 *    iterator that points to no node for an empty document.
 */
ConstIterator Document::getFirstRoot() const
{
	return mRoot.getFirstChild();
}


/*!
 *  \brief Parses a file, replacing the content of the document.
 *  \param inFileName Name of the file, opened in binary mode.
 *  \throw std::runtime_error If the file cannot be opened or holds malformed XML.
 */
void Document::parse(const std::string& inFileName)
{
	std::ifstream lStream(inFileName.c_str(), std::ios::binary);
	if(!lStream.good()) throw std::runtime_error(std::string("Document::parse() unable to open file ") + inFileName);
	parse(lStream, inFileName);
}


/*!
 *  \brief Parses a stream, replacing the content of the document.
 *  \param inStream Stream read to its end.
 *  \param inName Name of the stream (usually the file name), used in error
 *    messages; may be empty.
 *  \throw std::runtime_error If the stream holds malformed XML; the message gives
 *    \p inName, the line number and pugixml's description of the error.
 *
 *  The previous roots are deleted first. The steps (encoding, name escaping,
 *  parsing, conversion to Node objects) are given in the class description. An
 *  empty stream, or one with no element, gives a document without any data tag,
 *  as with PACC.
 */
void Document::parse(std::istream& inStream, const std::string& inName)
{
	eraseRoots();
	std::string lText;
	if(std::streambuf* lBuf = inStream.rdbuf()) {
		char            lBlock[16384];
		std::streamsize lRead;
		while((lRead = lBuf->sgetn(lBlock, sizeof(lBlock))) > 0) lText.append(lBlock, std::string::size_type(lRead));
	}

	pugi::xml_encoding lEncoding = pugi::encoding_auto;
	if(!isWideEncoding(lText)) {
		// 8-bit text: convert latin1 to UTF-8 here (so that error offsets count
		// in this buffer), then escape the element names that are not XML names.
		if(isDeclaredLatin1(lText)) lText = latin1ToUTF8(lText);
		if(detail::hasInvalidTagName(lText)) lText = detail::encodeInvalidTagNames(lText);
		lEncoding = pugi::encoding_utf8;
	}

	pugi::xml_document           lDocument;
	const pugi::xml_parse_result lResult =
		lDocument.load_buffer(lText.data(), lText.size(), kParseOptions, lEncoding);
	if(!lResult && (lResult.status != pugi::status_no_document_element)) {
		std::string::size_type lOffset = std::string::size_type(lResult.offset);
		if(lOffset > lText.size()) lOffset = lText.size();
		const long         lLine = 1 + std::count(lText.begin(), lText.begin() + lOffset, '\n');
		std::ostringstream lOSS;
		lOSS << "XML parse error";
		if(!inName.empty()) lOSS << " in file \"" << inName << "\",";
		lOSS << " at line " << lLine << ": " << lResult.description();
		throw std::runtime_error(lOSS.str());
	}
	convertChildren(lDocument, mRoot);
}
