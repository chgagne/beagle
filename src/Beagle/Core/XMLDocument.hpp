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
 *  \file   Beagle/Core/XMLDocument.hpp
 *  \brief  Definition of the class Beagle::XML::Document.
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
 *  \brief Parsed XML document (as Beagle::XML::Document, for reading).
 *  \ingroup Core
 *
 *  pugixml parses the text, and the result is kept as a tree of Node. The
 *  document holds a list of root nodes: the declaration, comments, and the
 *  root element; getFirstDataTag() returns the root element.
 *
 *  Encodings: UTF-8 (the default), files declared ISO-8859-1 or latin1 (as
 *  PACC wrote them; converted to UTF-8), and UTF-16/32 with a byte order mark.
 *  Element names written by earlier versions that are not valid XML names
 *  (<0/>) are escaped before parsing and decoded in the tree (see
 *  encodeInvalidTagNames() and decodeName()), so getValue() returns "0" as
 *  before. Errors throw std::runtime_error with the stream name and the line.
 */
class Document
{
public:

	//! Construct an empty document.
	Document();
	//! Construct a document by parsing \c inStream (named \c inName in error messages).
	Document(std::istream& inStream, const std::string& inName="");
	~Document();

	//! Return the first root element (type eData) of the document, or an invalid iterator.
	ConstIterator getFirstDataTag() const;
	//! Return the first root node of the document (usually the declaration).
	ConstIterator getFirstRoot() const;
	//! Parse the file named \c inFileName.
	void parse(const std::string& inFileName);
	//! Parse stream \c inStream, named \c inName in error messages.
	void parse(std::istream& inStream, const std::string& inName="");
	//! Delete every root node.
	void eraseRoots();

private:

	Node mRoot; //!< Root (type eRoot) holding the root nodes.

};

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLDocument_hpp
