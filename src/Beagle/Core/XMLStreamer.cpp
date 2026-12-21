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

/*!
 *  \brief An open element of a Streamer: its node in the pending tree and its state.
 */
struct OpenElement
{
	pugi::xml_node mNode;    //!< Element in the pending tree.
	std::string    mName;    //!< Element name, escaped.
	bool           mWritten; //!< Whether its opening tag is written.
	bool           mIndent;  //!< False: written on one line when it closes.
};

/*!
 *  \brief pugixml writer that writes into a std::ostream.
 *
 *  pugixml's own std::ostream overloads are not used: a system pugixml built
 *  against another C++ standard library (libc++ for Homebrew, used with g++)
 *  does not link with them.
 */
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

/*!
 *  \brief pugixml options to parse unconverted content: those of Document::parse, without declaration and document type.
 */
const unsigned int kFragmentOptions =
	pugi::parse_cdata | pugi::parse_escapes | pugi::parse_eol | pugi::parse_comments |
	pugi::parse_pi | pugi::parse_fragment;

} // namespace


namespace
{

/*!
 *  \brief Appends text escaped as pugixml 1.16 escapes it (text_output_escaped(), default flags).
 *  \param ioOut String receiving the text.
 *  \param inText NUL-terminated text, as pugixml stores it.
 *  \param inAttribute True for an attribute value (ctx_special_attr), false for
 *    character data (ctx_special_pcdata).
 */
void appendEscaped(std::string& ioOut, const char* inText, bool inAttribute)
{
	for(const char* lChar = inText; *lChar != '\0'; ++lChar) {
		const unsigned char lC = (unsigned char)*lChar;
		switch(lC) {
			case '&': ioOut += "&amp;"; break;
			case '<': ioOut += "&lt;"; break;
			case '>':
				if(inAttribute)
					ioOut += '>';
				else
					ioOut += "&gt;";
				break;
			case '"':
				if(inAttribute)
					ioOut += "&quot;";
				else
					ioOut += '"';
				break;
			default:
				if((lC < 32) && (inAttribute || ((lC != '\t') && (lC != '\r') && (lC != '\n')))) {
					ioOut += '&';
					ioOut += '#';
					ioOut += char((lC / 10) + '0');
					ioOut += char((lC % 10) + '0');
					ioOut += ';';
				} else
					ioOut += char(lC);
		}
	}
}

/*!
 *  \brief Appends the name and attributes of an element as pugixml prints them: `<name a="v"` (no closing bracket).
 *  \param ioOut String receiving the text.
 *  \param inNode Element whose attributes are written.
 *  \param inName Name written for the element.
 *
 *  An attribute without a name is written `:anonymous`, as pugixml does.
 */
void appendStartTag(std::string& ioOut, const pugi::xml_node& inNode, const char* inName)
{
	ioOut += '<';
	ioOut += (inName[0] != '\0') ? inName : ":anonymous";
	for(pugi::xml_attribute lAttr = inNode.first_attribute(); lAttr; lAttr = lAttr.next_attribute()) {
		ioOut += ' ';
		const char* lName = lAttr.name();
		ioOut += (lName[0] != '\0') ? lName : ":anonymous";
		ioOut += "=\"";
		appendEscaped(ioOut, lAttr.value(), true);
		ioOut += '"';
	}
}

/*!
 *  \brief Prints in raw format an element whose children are all character data, as pugixml's format_raw does.
 *  \param ioOut String receiving the text.
 *  \param inNode Node to print.
 *  \return False, with nothing appended, if the node is not an element whose
 *    children (if any) are all character data (node_pcdata).
 *
 *  An element without children is written `<name/>`; otherwise
 *  `<name a="v">text</name>`, the text escaped as character data. An element
 *  without a name is written `:anonymous`. An element whose only child is one
 *  empty character data node is written `<name/>` with pugixml 1.16 and later
 *  (its node_output_empty()); older versions print `<name></name>`, so with
 *  them that case is left to pugixml (false is returned), and the bytes are
 *  those of the linked pugixml either way.
 */
bool appendRawSimpleElement(std::string& ioOut, const pugi::xml_node& inNode)
{
	if(inNode.type() != pugi::node_element) return false;
	if(inNode.value()[0] != '\0') return false;  // Embedded character data (parse_embed_pcdata): left to pugixml.
	unsigned int lChildren = 0;
	bool         lEmptyText = false;
	for(pugi::xml_node lChild = inNode.first_child(); lChild; lChild = lChild.next_sibling()) {
		if(lChild.type() != pugi::node_pcdata) return false;
		++lChildren;
		lEmptyText = (lChild.value()[0] == '\0');
	}
#if PUGIXML_VERSION < 1160
	if((lChildren == 1) && lEmptyText) return false;  // Printed by pugixml: <name></name> before 1.16.
#endif
	const char* lName = inNode.name();
	if(lName[0] == '\0') lName = ":anonymous";
	appendStartTag(ioOut, inNode, lName);
	if((lChildren == 0) || ((lChildren == 1) && lEmptyText)) {
		ioOut += "/>";
		return true;
	}
	ioOut += '>';
	for(pugi::xml_node lChild = inNode.first_child(); lChild; lChild = lChild.next_sibling()) {
		appendEscaped(ioOut, lChild.value(), false);
	}
	ioOut += "</";
	ioOut += lName;
	ioOut += '>';
	return true;
}

} // namespace

/*!
 *  \brief State and printing code of a Beagle::XML::Streamer.
 *
 *  The open elements are nodes of the pugixml document mDocument, nested as in
 *  the output; mOpen lists them from the outermost to the innermost, with
 *  whether each opening tag is printed. Depth \f$d\f$ in the output is the
 *  index in mOpen, and is indented by \f$d\f$ copies of mIndent. See the class
 *  description of Beagle::XML::Streamer for when nodes are printed.
 */
struct Streamer::Impl
{
	pugi::xml_document       mDocument; //!< Pending tree of the open elements.
	std::vector<OpenElement> mOpen;     //!< Open elements, outermost first.

	std::ostream& mStream;    //!< Output stream, the Streamer's.
	std::string   mIndent;    //!< One indentation step.
	bool          mOneLine;   //!< Indentation width 0.
	bool          mAutoFlush; //!< Flush the stream after insertHeader() and after each printing closeTag().
	std::string   mLine;      //!< Scratch text of writeNode() and writeOpening(), reused so that writing a line allocates nothing once it has grown.

	/*!
	 *  \brief Constructs the state of a Streamer with no open element.
	 *  \param inStream Output stream.
	 *  \param inWidth Number of spaces of one indentation level; 0 for one-line output.
	 */
	Impl(std::ostream& inStream, unsigned int inWidth) :
		mStream(inStream),
		mIndent(inWidth, ' '),
		mOneLine(inWidth == 0),
		mAutoFlush(true)
	{ }

	/*!
	 *  \brief Prints the indentation of a depth, unless the output is on one line.
	 *  \param inDepth Depth, the number of indentation levels.
	 */
	void writeIndent(std::size_t inDepth)
	{
		if(mOneLine) return;
		for(std::size_t i = 0; i < inDepth; ++i) mStream << mIndent;
	}

	/*!
	 *  \brief Prints a line feed, unless the output is on one line.
	 */
	void writeNewline()
	{
		if(!mOneLine) mStream << '\n';
	}

	/*!
	 *  \brief Prints a node (any type) and its subtree.
	 *  \param inNode Node printed.
	 *  \param inDepth Depth of the node.
	 *  \param inOneLine Whether to print the subtree on one line.
	 *
	 *  An element is printed by pugixml with indentation, unless \p inOneLine is
	 *  true or the output is on one line; other nodes are printed raw on one
	 *  indented line. An element whose children are all character data (a leaf
	 *  such as `<Avg>0.5</Avg>`, most of what Beagle writes) printed on one line
	 *  is written directly (appendRawSimpleElement()), with the bytes pugixml
	 *  would print.
	 */
	void writeNode(const pugi::xml_node& inNode, std::size_t inDepth, bool inOneLine)
	{
		if(mOneLine || inOneLine || (inNode.type() != pugi::node_element)) {
			mLine.clear();
			if(!mOneLine)
				for(std::size_t i = 0; i < inDepth; ++i) mLine += mIndent;
			if(appendRawSimpleElement(mLine, inNode)) {
				if(!mOneLine) mLine += '\n';
				mStream.write(mLine.data(), std::streamsize(mLine.size()));
				return;
			}
			writeIndent(inDepth);
			StreamWriter lWriter(mStream);
			inNode.print(lWriter, "", pugi::format_raw, pugi::encoding_utf8);
			writeNewline();
		} else {
			StreamWriter lWriter(mStream);
			inNode.print(lWriter, mIndent.c_str(), pugi::format_indent, pugi::encoding_utf8, (unsigned int)inDepth);
		}
	}

	/*!
	 *  \brief Prints the opening tag of an open element, then the content it holds before a given child.
	 *  \param ioElement Open element; marked as printed.
	 *  \param inDepth Depth of the element.
	 *  \param inStop Child before which printing stops (the next open element, or
	 *    the element about to close); the children before it are printed at
	 *    depth \p inDepth + 1 and removed from the pending tree.
	 *
	 *  The tag is written directly (appendStartTag()), as pugixml prints the
	 *  start of a childless copy of the element without the empty-element form:
	 *  `<name a="v">`, the attribute values escaped as pugixml escapes them.
	 */
	void writeOpening(OpenElement& ioElement, std::size_t inDepth, const pugi::xml_node& inStop)
	{
		mLine.clear();
		if(!mOneLine)
			for(std::size_t i = 0; i < inDepth; ++i) mLine += mIndent;
		appendStartTag(mLine, ioElement.mNode, ioElement.mName.c_str());
		mLine += '>';
		if(!mOneLine) mLine += '\n';
		mStream.write(mLine.data(), std::streamsize(mLine.size()));
		ioElement.mWritten = true;
		pugi::xml_node lChild = ioElement.mNode.first_child();
		while(lChild && (lChild != inStop)) {
			pugi::xml_node lNext = lChild.next_sibling();
			writeNode(lChild, inDepth + 1, false);
			ioElement.mNode.remove_child(lChild);
			lChild = lNext;
		}
	}

	/*!
	 *  \brief Prints the opening tags, and pending content, of the open elements not printed yet.
	 *  \param inLast Child of the innermost open element that is about to be
	 *    printed; the content of that element is printed up to it.
	 */
	void writeAncestors(const pugi::xml_node& inLast)
	{
		for(std::size_t i = 0; i < mOpen.size(); ++i) {
			if(mOpen[i].mWritten) continue;
			const pugi::xml_node lStop = (i + 1 < mOpen.size()) ? mOpen[i + 1].mNode : inLast;
			writeOpening(mOpen[i], i, lStop);
		}
	}

	/*!
	 *  \brief Adds content to the innermost open element, printing it at once if the element's opening tag is printed.
	 *  \param inType pugixml node type of the content (text, CDATA, comment).
	 *  \param inContent The content.
	 *  \param inMarkup Whether \p inContent is markup to insert as nodes; when it
	 *    does not parse as a well-formed fragment, it is inserted as text.
	 *
	 *  Text added to an indented element whose last pending child is text is
	 *  joined to it with a line break and the indentation (see the class
	 *  description of Beagle::XML::Streamer).
	 */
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

	/*!
	 *  \brief Prints a node outside any element.
	 *  \param inType pugixml node type.
	 *  \param inContent Value of the node, escaped as its type requires.
	 */
	void writeTopLevel(pugi::xml_node_type inType, const std::string& inContent)
	{
		pugi::xml_document lDocument;
		pugi::xml_node     lNode = lDocument.append_child(inType);
		lNode.set_value(inContent.c_str());
		StreamWriter lWriter(mStream);
		lNode.print(lWriter, "", pugi::format_raw, pugi::encoding_utf8);
	}
};


/*!
 *  \brief Constructs a streamer that writes into a stream.
 *  \param inStream Output stream; it must outlive the Streamer. Its precision and
 *    flags format the numbers given to the template insertAttribute().
 *  \param inWidth Number of spaces of one indentation level; 0 writes everything
 *    on one line.
 */
Streamer::Streamer(std::ostream& inStream, unsigned int inWidth) :
	mStream(inStream),
	mImpl(new Impl(inStream, inWidth))
{ }


/*!
 *  \brief Destroys the streamer; elements still open are not printed (call closeAll() first).
 */
Streamer::~Streamer()
{ }


/*!
 *  \brief Closes every open element, innermost first.
 */
void Streamer::closeAll()
{
	while(!mImpl->mOpen.empty()) closeTag();
}


/*!
 *  \brief Returns whether the stream is flushed after each element printed.
 *  \return True (the default) if insertHeader() and each closeTag() that prints
 *    something flush the output stream; false if setAutoFlush(false) was called.
 */
bool Streamer::getAutoFlush() const
{
	return mImpl->mAutoFlush;
}


/*!
 *  \brief Sets whether the stream is flushed after each element printed.
 *  \param inAutoFlush True (the default, as in 4.0.0) to flush the output
 *    stream after insertHeader() and after each closeTag() that prints
 *    something; false to leave the flushes to the caller.
 *
 *  The bytes written do not depend on this setting, only when they reach the
 *  stream's destination. With auto-flush off, a caller that needs its output
 *  visible at some point (a console log line, say) flushes the stream itself;
 *  the output still pending when the stream is destroyed or closed is flushed
 *  then, as by any std::ostream. Flushing after every closed element costs one
 *  write system call per element on a file or the console, which dominated the
 *  run time of small evolutions that log statistics every generation.
 */
void Streamer::setAutoFlush(bool inAutoFlush)
{
	mImpl->mAutoFlush = inAutoFlush;
}


/*!
 *  \brief Closes the innermost open element and prints what can be printed.
 *  \throw std::logic_error If no element is open.
 *
 *  If the element's opening tag is printed, its closing tag is printed.
 *  Otherwise, if the enclosing element is one-line, nothing is printed yet: the
 *  element is printed with it. Otherwise the opening tags of the ancestors not
 *  printed yet are printed, then the whole element. The stream is flushed in the
 *  first and last cases, if auto-flush is on (setAutoFlush()).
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
	if(mImpl->mAutoFlush) mStream.flush();
}


/*!
 *  \brief Adds an attribute to the innermost open element.
 *  \param inName Name of the attribute.
 *  \param inValue Value, as text; escaped by pugixml.
 *  \throw std::logic_error If no element is open, or if its opening tag is already
 *    printed (an element inside it has been printed).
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


/*!
 *  \brief Adds a CDATA section to the innermost open element, or prints it if no element is open.
 *  \param inCDATA Content of the section.
 */
void Streamer::insertCDATA(const std::string& inCDATA)
{
	if(mImpl->mOpen.empty())
		mImpl->writeTopLevel(pugi::node_cdata, inCDATA);
	else
		mImpl->appendContent(pugi::node_cdata, inCDATA, false);
}


/*!
 *  \brief Adds a comment to the innermost open element, or prints it on its own line if no element is open.
 *  \param inComment Text of the comment.
 */
void Streamer::insertComment(const std::string& inComment)
{
	if(mImpl->mOpen.empty()) {
		mImpl->writeTopLevel(pugi::node_comment, inComment);
		mImpl->writeNewline();
	} else
		mImpl->appendContent(pugi::node_comment, inComment, false);
}


/*!
 *  \brief Prints the XML declaration `<?xml version="1.0"?>` and a line feed.
 *  \param inEncoding Kept for PACC compatibility: must be empty or name UTF-8
 *    ("utf-8" or "utf8", any case). The output is always UTF-8, which needs no
 *    encoding declaration.
 *  \throw std::invalid_argument If \p inEncoding is neither empty nor UTF-8: declaring,
 *    say, ISO-8859-1 over UTF-8 bytes would make readers decode them twice.
 *
 *  Flushes the stream if auto-flush is on (setAutoFlush()).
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
	if(mImpl->mAutoFlush) mStream.flush();
}


/*!
 *  \brief Adds text or markup to the innermost open element.
 *  \param inContent Content; an empty string adds nothing.
 *  \param inConvert True: \p inContent is text, escaped on output. False: it is
 *    markup, as PACC wrote it unchanged; if it holds '<' or '&' and parses as a
 *    well-formed XML fragment, its nodes are inserted, otherwise it is inserted
 *    as text.
 *
 *  Outside any element (Beagle::Object::serialize() of a value), the content is
 *  printed at once, escaped if \p inConvert is true and unchanged otherwise.
 */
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
 *  \brief Opens an element inside the innermost open element (or at the top level).
 *  \param inName Name of the element; escaped as `_xHHHH_` sequences if it is not a
 *    valid XML name (`Beagle::XML::detail::encodeName()`).
 *  \param inIndent False to write the element, and everything inside it, on one
 *    line. Inside a one-line element, the element is one-line whatever this value.
 *  \throw std::logic_error If the name is empty.
 *
 *  Nothing is printed yet (see the class description).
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
