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
 *  \file   Beagle/Core/XMLStreamer.cpp
 *  \brief  Implementation of the class Beagle::XML::Streamer (writing with pugixml).
 *
 *  The open elements form a pugixml tree. When an element closes, pugixml
 *  prints it with its pending content, at its depth, and it is removed from
 *  the tree. Before that, the opening tags of the open ancestors not written
 *  yet are printed (by pugixml, from a copy of the element without children),
 *  with the text and comments they hold. Content added to an element whose
 *  opening tag is already written is printed at once. Closing tags of written
 *  elements are printed by the Streamer. Elements opened with inIndent false,
 *  and their descendants, stay in the tree until the outermost of them closes.
 */

#include "Beagle/Core/XMLStreamer.hpp"
#include "Beagle/Core/XMLNode.hpp"
#include "Beagle/Core/XMLNames.hpp"

#include <cctype>
#include <stdexcept>
#include <vector>

#include "pugixml.hpp"

using namespace Beagle::XML;


namespace
{

struct OpenElement
{
	pugi::xml_node mNode;    //!< Element in the pending tree.
	std::string    mName;    //!< Element name, escaped.
	bool           mWritten; //!< Whether its opening tag is written.
	bool           mIndent;  //!< False: written on one line when it closes.
};

// Writes pugixml output into a std::ostream. pugixml's own std::ostream
// overloads are not used: a system pugixml built against another C++ standard
// library (libc++ for Homebrew, used with g++) does not link with them.
class StreamWriter : public pugi::xml_writer
{
public:
	explicit StreamWriter(std::ostream& inStream) :
		mStream(inStream)
	{ }
	void write(const void* inData, size_t inSize) override
	{
		mStream.write(static_cast<const char*>(inData), std::streamsize(inSize));
	}
private:
	std::ostream& mStream;
};

// Fragment parsing for unconverted content: like Document::parse, without
// declaration and document type.
const unsigned int kFragmentOptions =
	pugi::parse_cdata | pugi::parse_escapes | pugi::parse_eol | pugi::parse_comments |
	pugi::parse_pi | pugi::parse_fragment;

} // namespace


struct Streamer::Impl
{
	pugi::xml_document       mDocument; //!< Pending tree of the open elements.
	std::vector<OpenElement> mOpen;     //!< Open elements, outermost first.

	std::ostream& mStream;
	std::string   mIndent;  //!< One indentation step.
	bool          mOneLine; //!< Indentation width 0.

	Impl(std::ostream& inStream, unsigned int inWidth) :
		mStream(inStream),
		mIndent(inWidth, ' '),
		mOneLine(inWidth == 0)
	{ }

	void writeIndent(std::size_t inDepth)
	{
		if(mOneLine) return;
		for(std::size_t i = 0; i < inDepth; ++i) mStream << mIndent;
	}

	void writeNewline()
	{
		if(!mOneLine) mStream << '\n';
	}

	// Print node inNode (any type) and its subtree at depth inDepth.
	void writeNode(const pugi::xml_node& inNode, std::size_t inDepth, bool inOneLine)
	{
		if(mOneLine || inOneLine || (inNode.type() != pugi::node_element)) {
			writeIndent(inDepth);
			StreamWriter lWriter(mStream);
			inNode.print(lWriter, "", pugi::format_raw, pugi::encoding_utf8);
			writeNewline();
		} else {
			StreamWriter lWriter(mStream);
			inNode.print(lWriter, mIndent.c_str(), pugi::format_indent, pugi::encoding_utf8, (unsigned int)inDepth);
		}
	}

	// Print the opening tag of open element ioElement at depth inDepth, then the
	// content it holds before inStop (an open child or the closing element).
	void writeOpening(OpenElement& ioElement, std::size_t inDepth, const pugi::xml_node& inStop)
	{
		pugi::xml_document lCopy;
		pugi::xml_node     lElement = lCopy.append_child(ioElement.mName.c_str());
		for(pugi::xml_attribute lAttr = ioElement.mNode.first_attribute(); lAttr; lAttr = lAttr.next_attribute()) {
			lElement.append_attribute(lAttr.name()).set_value(lAttr.value());
		}
		std::ostringstream lOSS;
		StreamWriter       lWriter(lOSS);
		lElement.print(lWriter, "", pugi::format_raw | pugi::format_no_empty_element_tags, pugi::encoding_utf8);
		std::string lTag = lOSS.str();
		lTag.erase(lTag.size() - (ioElement.mName.size() + 3));  // drop "</name>"
		writeIndent(inDepth);
		mStream << lTag;
		writeNewline();
		ioElement.mWritten = true;
		pugi::xml_node lChild = ioElement.mNode.first_child();
		while(lChild && (lChild != inStop)) {
			pugi::xml_node lNext = lChild.next_sibling();
			writeNode(lChild, inDepth + 1, false);
			ioElement.mNode.remove_child(lChild);
			lChild = lNext;
		}
	}

	// Write the opening tags of the open elements not written yet; inLast is the
	// child of the innermost open element about to be printed.
	void writeAncestors(const pugi::xml_node& inLast)
	{
		for(std::size_t i = 0; i < mOpen.size(); ++i) {
			if(mOpen[i].mWritten) continue;
			const pugi::xml_node lStop = (i + 1 < mOpen.size()) ? mOpen[i + 1].mNode : inLast;
			writeOpening(mOpen[i], i, lStop);
		}
	}

	// Append the nodes of content inContent to the innermost open element, and
	// print them at once if its opening tag is written.
	void appendContent(pugi::xml_node_type inType, const std::string& inContent, bool inMarkup)
	{
		OpenElement&   lTop = mOpen.back();
		pugi::xml_node lFirst;
		if(inMarkup) {
			// Unconverted content (PACC wrote it as is): insert it as markup when
			// it is a well-formed fragment, else as text.
			const std::string  lText = detail::encodeInvalidTagNames(inContent);
			pugi::xml_document lFragment;
			if(lFragment.load_buffer(lText.data(), lText.size(), kFragmentOptions, pugi::encoding_utf8)) {
				for(pugi::xml_node lNode = lFragment.first_child(); lNode; lNode = lNode.next_sibling()) {
					pugi::xml_node lCopy = lTop.mNode.append_copy(lNode);
					if(!lFirst) lFirst = lCopy;
				}
			} else
				inMarkup = false;
		}
		if(!inMarkup && (inType == pugi::node_pcdata) && !lTop.mWritten && lTop.mIndent && !mOneLine &&
		   (lTop.mNode.last_child().type() == pugi::node_pcdata)) {
			// Consecutive text contents of an indented element: PACC wrote each one on its own
			// line at the content depth, so the text read back holds those line breaks
			// (AntSimulator writes its trail one row at a time). pugixml would print the two
			// text nodes back to back, so join them here with the same separator.
			pugi::xml_node lLast = lTop.mNode.last_child();
			std::string    lJoined = lLast.value();
			lJoined += '\n';
			for(std::size_t i = 0; i < mOpen.size(); ++i) lJoined += mIndent;
			lJoined += inContent;
			lLast.set_value(lJoined.c_str());
			return;
		}
		if(!inMarkup) {
			lFirst = lTop.mNode.append_child(inType);
			lFirst.set_value(inContent.c_str());
		}
		if(lTop.mWritten && lFirst) {
			pugi::xml_node lNode = lFirst;
			while(lNode) {
				pugi::xml_node lNext = lNode.next_sibling();
				writeNode(lNode, mOpen.size(), false);
				lTop.mNode.remove_child(lNode);
				lNode = lNext;
			}
		}
	}

	// Print a node of type inType with value inContent outside any element.
	void writeTopLevel(pugi::xml_node_type inType, const std::string& inContent)
	{
		pugi::xml_document lDocument;
		pugi::xml_node     lNode = lDocument.append_child(inType);
		lNode.set_value(inContent.c_str());
		StreamWriter lWriter(mStream);
		lNode.print(lWriter, "", pugi::format_raw, pugi::encoding_utf8);
	}
};


Streamer::Streamer(std::ostream& inStream, unsigned int inWidth) :
	mStream(inStream),
	mImpl(new Impl(inStream, inWidth))
{ }


Streamer::~Streamer()
{ }


/*!
 *  \brief Close every open element.
 */
void Streamer::closeAll()
{
	while(!mImpl->mOpen.empty()) closeTag();
}


/*!
 *  \brief Close the innermost open element; write it unless an enclosing element is one-line.
 *  \throw std::logic_error If no element is open.
 */
void Streamer::closeTag()
{
	if(mImpl->mOpen.empty()) throw std::logic_error("Streamer::closeTag() no tag to close!");
	const OpenElement lElement = mImpl->mOpen.back();
	mImpl->mOpen.pop_back();
	const std::size_t lDepth = mImpl->mOpen.size();
	pugi::xml_node    lParent = lElement.mNode.parent();
	if(lElement.mWritten) {
		mImpl->writeIndent(lDepth);
		mStream << "</" << lElement.mName << ">";
		mImpl->writeNewline();
		lParent.remove_child(lElement.mNode);
	} else if(!mImpl->mOpen.empty() && !mImpl->mOpen.back().mIndent) {
		// Inside a one-line element: written with it.
		return;
	} else {
		mImpl->writeAncestors(lElement.mNode);
		mImpl->writeNode(lElement.mNode, lDepth, !lElement.mIndent);
		lParent.remove_child(lElement.mNode);
	}
	mStream.flush();
}


/*!
 *  \brief Insert attribute \c inName with value \c inValue into the innermost open element.
 *  \throw std::logic_error If no element is open, or its opening tag is already written.
 */
void Streamer::insertAttribute(const std::string& inName, const std::string& inValue)
{
	if(mImpl->mOpen.empty()) throw std::logic_error("Streamer::insertAttribute() no open tag!");
	OpenElement& lTop = mImpl->mOpen.back();
	if(lTop.mWritten)
		throw std::logic_error(std::string("Streamer::insertAttribute() attribute '") + inName +
		                       "' inserted after the content of tag '" + lTop.mName + "'");
	lTop.mNode.append_attribute(inName.c_str()).set_value(inValue.c_str());
}


void Streamer::insertCDATA(const std::string& inCDATA)
{
	if(mImpl->mOpen.empty())
		mImpl->writeTopLevel(pugi::node_cdata, inCDATA);
	else
		mImpl->appendContent(pugi::node_cdata, inCDATA, false);
}


void Streamer::insertComment(const std::string& inComment)
{
	if(mImpl->mOpen.empty()) {
		mImpl->writeTopLevel(pugi::node_comment, inComment);
		mImpl->writeNewline();
	} else
		mImpl->appendContent(pugi::node_comment, inComment, false);
}


/*!
 *  \brief Write the XML declaration <?xml version="1.0"?> (the output is UTF-8).
 *  \throw std::invalid_argument If \c inEncoding is neither empty nor UTF-8.
 */
void Streamer::insertHeader(const std::string& inEncoding)
{
	std::string lEncoding;
	for(std::string::size_type i = 0; i < inEncoding.size(); ++i) {
		lEncoding += char(std::tolower((unsigned char)inEncoding[i]));
	}
	if(!lEncoding.empty() && (lEncoding != "utf-8") && (lEncoding != "utf8"))
		throw std::invalid_argument(std::string("Streamer::insertHeader() the output is UTF-8; encoding '") +
		                            inEncoding + "' cannot be declared");
	pugi::xml_document lDocument;
	pugi::xml_node     lDeclaration = lDocument.append_child(pugi::node_declaration);
	lDeclaration.append_attribute("version").set_value("1.0");
	StreamWriter lWriter(mStream);
	lDeclaration.print(lWriter, "", pugi::format_raw, pugi::encoding_utf8);
	mImpl->writeNewline();
	mStream.flush();
}


void Streamer::insertStringContent(const std::string& inContent, bool inConvert)
{
	if(inContent.empty()) return;
	if(mImpl->mOpen.empty()) {
		// Outside any element (Object::serialize() of a value): as it is.
		if(inConvert)
			mImpl->writeTopLevel(pugi::node_pcdata, inContent);
		else
			mStream << inContent;
		return;
	}
	const bool lMarkup = !inConvert && (inContent.find_first_of("<&") != std::string::npos);
	mImpl->appendContent(pugi::node_pcdata, inContent, lMarkup);
}


/*!
 *  \brief Open element \c inName (escaped as _xHHHH_ sequences if it is not a valid XML name).
 *  \throw std::logic_error If the name is empty.
 */
void Streamer::openTag(const std::string& inName, bool inIndent)
{
	if(inName.empty()) throw std::logic_error("Streamer::openTag() empty tag name!");
	OpenElement lElement;
	lElement.mName = detail::encodeName(inName);
	pugi::xml_node lParent = mImpl->mDocument;
	if(!mImpl->mOpen.empty()) {
		lParent = mImpl->mOpen.back().mNode;
		if(!mImpl->mOpen.back().mIndent) inIndent = false;
	}
	lElement.mNode = lParent.append_child(lElement.mName.c_str());
	lElement.mWritten = false;
	lElement.mIndent = inIndent;
	mImpl->mOpen.push_back(lElement);
}
