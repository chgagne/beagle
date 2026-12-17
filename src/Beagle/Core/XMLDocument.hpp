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
 *  \file   Beagle/Core/XMLDocument.hpp
 *  \brief  Definition of the class Beagle::XML::Document.
 *
 *  Declares Beagle::XML::Document, which parses XML text into a tree of
 *  Beagle::XML::Node for reading.
 */

#ifndef Beagle_Core_XMLDocument_hpp
#define Beagle_Core_XMLDocument_hpp

#include <iosfwd>
#include <string>

#include "Beagle/Core/XMLNode.hpp"
#include "Beagle/Core/XMLIterator.hpp"


namespace Beagle
{
namespace XML
{

/*!
 *  \class Document Beagle/Core/XMLDocument.hpp "Beagle/Core/XMLDocument.hpp"
 *  \brief Parsed XML document, kept as a tree of Beagle::XML::Node for reading.
 *  \ingroup Core
 *
 *  A Document is how configuration files and milestones are read: parse() a
 *  stream or a file, take the root element with getFirstDataTag(), and give an
 *  iterator on it, or on a node found with Beagle::XML::ConstFinder, to the
 *  objects' read methods. Beagle::Evolver::readVivarium(), for example, does
 *  \code
 *  Beagle::XML::Document      lDocument(lStream, inFileName);
 *  Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
 *  Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle/Vivarium");
 *  \endcode
 *  The document owns the tree: iterators on it are valid until the document is
 *  destroyed, parsed again, or emptied with eraseRoots().
 *
 *  \par Parsing
 *  parse() reads the whole stream into memory, then:
 *  1. Text that starts with a UTF-16 or UTF-32 byte order mark, or with a zero
 *     byte in its first two bytes, is handed to pugixml as it is, which detects
 *     and converts the encoding. Other text is 8-bit: if its XML declaration
 *     names ISO-8859-1 or latin1 (as PACC wrote it), it is converted to UTF-8;
 *     otherwise it is taken as UTF-8.
 *  2. In 8-bit text, element names that are not valid XML names, such as `<0/>`
 *     written by versions before 4.0, are escaped (`<_x0030_/>`) by
 *     `Beagle::XML::detail::encodeInvalidTagNames()`.
 *  3. pugixml parses the text as a fragment, keeping every node type, decoding
 *     entities and normalizing line ends, but leaving attribute values as
 *     written. As a fragment, text outside any element is kept: a bare value such
 *     as "0.485843" parses to one text root, which Beagle::GP::EphemeralT::read()
 *     relies on.
 *  4. The pugixml tree is copied into Node objects: element names are decoded
 *     (Beagle::XML::decodeName(), so getValue() returns "0" as before), text is
 *     trimmed of leading and trailing white space, and text that is only white
 *     space is dropped, as PACC did.
 *
 *  The roots of the document (the declaration, comments, the root element) are
 *  the children of an internal node of type eRoot; getFirstRoot() returns the
 *  first of them. A parse error throws std::runtime_error with the stream name
 *  and the line number.
 *
 *  \sa Beagle::XML::Node, Beagle::XML::ConstIterator, Beagle::XML::Streamer
 */
class Document
{
public:

	Document();
	Document(std::istream& inStream, const std::string& inName = "");
	~Document();

	ConstIterator getFirstDataTag() const;
	ConstIterator getFirstRoot() const;
	void          parse(const std::string& inFileName);
	void          parse(std::istream& inStream, const std::string& inName = "");
	void          eraseRoots();

private:

	Node mRoot; //!< Internal node (type eRoot) whose children are the roots of the document.
};

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLDocument_hpp
