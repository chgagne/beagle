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
 *  \file   Beagle/Core/XMLNames.hpp
 *  \brief  Internal helpers of Beagle::XML that escape element names. Not installed.
 *
 *  These are the reader and writer internals of Beagle::XML (used by
 *  Document::parse(), Streamer and the unit tests). They are not part of the public
 *  API and may change; the public counterpart is Beagle::XML::decodeName().
 */

#ifndef Beagle_Core_XMLNames_hpp
#define Beagle_Core_XMLNames_hpp

#include <string>


namespace Beagle
{
namespace XML
{
namespace detail
{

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

/*!
 *  \brief Escape, in XML text \c inText, the element names that are not valid XML names.
 *
 *  Open BEAGLE before 4.0 wrote GP primitive names as element names, for
 *  example <0/>, which XML parsers reject. This rewrites the name after each
 *  '<' or '</' (up to white space, '/' or '>', as PACC read it) with
 *  encodeName() when it is not a valid name, outside comments, CDATA sections,
 *  processing instructions and document type declarations. The rest of each tag
 *  (its attributes, with quoted values) is copied unchanged. Document::parse
 *  applies it before parsing.
 */
std::string encodeInvalidTagNames(const std::string& inText);

} // namespace detail
} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLNames_hpp
