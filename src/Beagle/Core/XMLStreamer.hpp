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
 *  \file   Beagle/Core/XMLStreamer.hpp
 *  \brief  Definition of the class Beagle::XML::Streamer.
 *
 *  Declares Beagle::XML::Streamer, which writes XML elements, attributes and
 *  content into an output stream.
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
 *  \brief Writes XML into an output stream, element by element.
 *  \ingroup Core
 *
 *  Every Beagle::Object writes itself through a Streamer (Beagle::Object::write()),
 *  for milestones, XML logs and Beagle::Object::serialize(). The calls follow
 *  the nesting of the output: openTag() opens an element inside the innermost
 *  open one, insertAttribute() adds an attribute to it, the insert methods add
 *  content, and closeTag() closes it.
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
 *  \code{.xml}
 *  <?xml version="1.0"?>
 *  <MyTag name="value">
 *    <Sub>text</Sub>
 *  </MyTag>
 *  \endcode
 *
 *  The Streamer formats the values (numbers through the output stream's flags
 *  and precision, as PACC did), and pugixml writes the markup: escaping, quoting
 *  and indentation. Element names that are not valid XML names are escaped as
 *  `_xHHHH_` sequences (`<0/>` is written `<_x0030_ />`; see
 *  Beagle::XML::decodeName()). The output is always UTF-8.
 *
 *  \par When output is written
 *  The open elements are kept in a pugixml tree, and nothing is printed when an
 *  element is opened. An element is printed, with its content, when it closes.
 *  Just before it, the opening tags of its open ancestors not printed yet are
 *  printed, each followed by the content it received before this child; from
 *  then on, content added to such an ancestor is printed at once, and its
 *  closing tag is printed when it closes. For the sequence
 *  \verbatim
    openTag("A"); insertStringContent("t");
    openTag("B"); closeTag();          // prints "<A>", "  t", "  <B />"
    insertComment("c");                // prints "  <!--c-->" at once
    closeTag();                        // prints "</A>"
    \endverbatim
 *  So log entries reach the stream as they close, and an interrupted output holds
 *  complete elements. The stream is flushed after insertHeader() and after each
 *  closeTag() that prints something, unless auto-flush is turned off with
 *  setAutoFlush(false); the bytes written are the same either way, only the
 *  flushes are left to the caller (Beagle::LoggerXML flushes once per message,
 *  milestones are flushed when their file closes). PACC wrote each opening tag as soon as it
 *  was opened; this Streamer does not. Attributes must therefore be inserted
 *  before the element's opening tag is printed, that is, before an element
 *  inside it is printed (insertAttribute() throws otherwise). Destroying a Streamer
 *  that still has open elements discards the output not yet printed: call
 *  closeAll() before it goes out of scope.
 *
 *  \par Layout
 *  The constructor's width is the number of spaces of one indentation level; a
 *  width of 0 writes everything on one line. An element opened with \c inIndent
 *  false, and every element inside it, is written on one line when the
 *  outermost of them closes, as `<Entry key="a">100</Entry>` above. Text added
 *  twice in a row to an indented element is joined by a line break and the
 *  indentation, as PACC printed each piece on its own line (the ant trail of
 *  the artificial ant example relies on it).
 *
 *  \sa Beagle::XML::Document, Beagle::Object::write()
 */
class Streamer
{
public:

	Streamer(std::ostream& inStream, unsigned int inWidth = 2);
	~Streamer();

	Streamer(const Streamer&) = delete;
	Streamer& operator=(const Streamer&) = delete;

	void closeAll();
	void closeTag();

	bool getAutoFlush() const;
	void setAutoFlush(bool inAutoFlush);

	/*!
	 *  \brief Returns the precision of the output stream.
	 *  \return The stream's precision, used by the template insertAttribute() for
	 *    floating-point values.
	 */
	unsigned int getPrecision() const { return (unsigned int)mStream.precision(); }

	/*!
	 *  \brief Sets the precision of the output stream.
	 *  \param inValue Number of significant digits for the floating-point values
	 *    formatted by the template insertAttribute().
	 */
	void setPrecision(unsigned int inValue) { mStream.precision(inValue); }

	void insertAttribute(const std::string& inName, const std::string& inValue);

	/*!
	 *  \brief Adds an attribute with a C string value to the innermost open element.
	 *  \param inName Name of the attribute.
	 *  \param inValue Value, as text; escaped by pugixml.
	 *  \throw std::logic_error In the cases of the std::string overload.
	 */
	void insertAttribute(const std::string& inName, const char* inValue)
	{
		insertAttribute(inName, std::string(inValue));
	}

	/*!
	 *  \brief Adds an attribute to the innermost open element, formatting the value as the output stream would.
	 *  \tparam Type Type of the value; it must have an operator<<.
	 *  \param inName Name of the attribute.
	 *  \param inValue Value, formatted with operator<< and the flags, precision,
	 *    fill and locale of the output stream, as PACC wrote it into that stream.
	 *  \throw std::logic_error In the cases of the std::string overload.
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

	void insertCDATA(const std::string& inCDATA);
	void insertComment(const std::string& inComment);
	void insertHeader(const std::string& inEncoding = "");
	void insertStringContent(const std::string& inContent, bool inConvert = true);
	void openTag(const std::string& inName, bool inIndent = true);

private:

	struct Impl;

	std::ostream&         mStream;      //!< Output stream.
	std::unique_ptr<Impl> mImpl;        //!< Open elements and printing state (pugixml nodes).
};

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLStreamer_hpp
