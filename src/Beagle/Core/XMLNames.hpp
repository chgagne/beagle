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
 *  \file   Beagle/Core/XMLNames.hpp
 *  \brief  Internal helpers of Beagle::XML that escape element names. Not installed.
 *
 *  Declares the reader and writer internals of Beagle::XML that escape element
 *  names (used by Document::parse(), Streamer and the unit tests); they are
 *  defined in XMLNode.cpp. They are not part of the public API and may change;
 *  the public counterpart is Beagle::XML::decodeName().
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

bool isValidName(const std::string& inName);

std::string encodeName(const std::string& inName);

std::string encodeInvalidTagNames(const std::string& inText);

bool hasInvalidTagName(const std::string& inText);

} // namespace detail
} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLNames_hpp
