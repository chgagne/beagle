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
 *  \file   Beagle/Core/XMLStreamer.hpp
 *  \brief  Definition of the class Beagle::XML::Streamer.
 */

#ifndef Beagle_Core_XMLStreamer_hpp
#define Beagle_Core_XMLStreamer_hpp

#include <memory>
#include <ostream>
#include <sstream>
#include <string>


namespace Beagle
{
namespace XML
{

/*!
 *  \class Streamer Beagle/Core/XMLStreamer.hpp "Beagle/Core/XMLStreamer.hpp"
 *  \brief Writes XML into an output stream (as Beagle::XML::Streamer).
 *  \ingroup Core
 *
 *  \code
 *  Streamer lStreamer(std::cout);
 *  lStreamer.insertHeader();
 *  lStreamer.openTag("MyTag");
 *  lStreamer.insertAttribute("name", "value");
 *  lStreamer.openTag("Sub", false);
 *  lStreamer.insertStringContent("text");
 *  lStreamer.closeTag();
 *  lStreamer.closeTag();
 *  \endcode
 *  writes
 *  \code
 *  <?xml version="1.0"?>
 *  <MyTag name="value">
 *    <Sub>text</Sub>
 *  </MyTag>
 *  \endcode
 *
 *  Values are formatted by the Streamer (numbers through the output stream's
 *  flags and precision, as PACC did), and pugixml writes the markup: escaping,
 *  quoting and indentation. Each element is written when it is closed; the
 *  opening tags of its still-open ancestors are written just before it (or when
 *  they close, if they have no child element). Log entries therefore reach the
 *  stream as they close, and an interrupted output holds complete elements.
 *  The stream is flushed after each closeTag().
 *
 *  Output appears only when an element closes (closeTag() or closeAll()).
 *  PACC wrote each opening tag as soon as it was opened; this Streamer does not.
 *  Destroying a Streamer that still has open elements discards the output not
 *  yet printed: call closeAll() before it goes out of scope.
 *
 *  An element opened with \c inIndent false (and every element inside it) is
 *  written on one line, when it closes. An indentation width of 0 writes
 *  everything on one line. Element names that are not valid XML names are
 *  escaped as _xHHHH_ sequences (reversed by decodeName()).
 */
class Streamer
{
public:

	//! Construct a streamer writing into \c inStream with indentation width \c inWidth.
	Streamer(std::ostream& inStream, unsigned int inWidth = 2);
	~Streamer();

	Streamer(const Streamer&) = delete;
	Streamer& operator=(const Streamer&) = delete;

	//! Close every open element.
	void closeAll();
	//! Close the last open element.
	void closeTag();
	//! Return the precision of the output stream (used for floating-point attribute values).
	unsigned int getPrecision() const { return (unsigned int)mStream.precision(); }
	//! Set the precision of the output stream to \c inValue digits.
	void setPrecision(unsigned int inValue) { mStream.precision(inValue); }

	//! Insert attribute \c inName with value \c inValue into the open element.
	void insertAttribute(const std::string& inName, const std::string& inValue);
	//! Insert attribute \c inName with value \c inValue into the open element.
	void insertAttribute(const std::string& inName, const char* inValue)
	{
		insertAttribute(inName, std::string(inValue));
	}
	/*!
	 *  \brief Insert attribute \c inName with value \c inValue into the open element.
	 *
	 *  The value is formatted with operator<< and the flags, precision, fill and
	 *  locale of the output stream, as PACC wrote it into that stream.
	 */
	template <typename Type>
	void insertAttribute(const std::string& inName, Type inValue)
	{
		std::ostringstream lOSS;
		lOSS.flags(mStream.flags());
		lOSS.precision(mStream.precision());
		lOSS.fill(mStream.fill());
		lOSS.imbue(mStream.getloc());
		lOSS << inValue;
		insertAttribute(inName, lOSS.str());
	}

	//! Insert CDATA section \c inCDATA into the open element.
	void insertCDATA(const std::string& inCDATA);
	//! Insert comment \c inComment into the open element (or at the top level).
	void insertComment(const std::string& inComment);
	/*!
	 *  \brief Write the XML declaration <?xml version="1.0"?>.
	 *
	 *  The output is always UTF-8, which needs no encoding declaration.
	 *  \c inEncoding (kept for PACC compatibility) must be empty or name UTF-8;
	 *  any other value throws std::invalid_argument, since declaring, say,
	 *  ISO-8859-1 over UTF-8 bytes would make readers decode them twice.
	 */
	void insertHeader(const std::string& inEncoding = "");
	/*!
	 *  \brief Insert \c inContent as content of the open element.
	 *
	 *  With \c inConvert true, the content is text. With \c inConvert false, it
	 *  is markup (PACC wrote it unchanged): when it parses as an XML fragment,
	 *  its nodes are inserted, otherwise it is inserted as text. Outside any
	 *  element, the content is written as it is (escaped if \c inConvert is true).
	 */
	void insertStringContent(const std::string& inContent, bool inConvert = true);
	//! Open element \c inName; \c inIndent false writes it on one line.
	void openTag(const std::string& inName, bool inIndent = true);

private:

	struct Impl;

	std::ostream&         mStream;      //!< Output stream.
	std::unique_ptr<Impl> mImpl;        //!< Open elements (pugixml nodes).
};

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLStreamer_hpp
