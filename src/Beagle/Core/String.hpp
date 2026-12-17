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
 *  \file   Beagle/Core/String.hpp
 *  \brief  Definition of the type String and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::String, the Beagle::Object wrapper of `std::string`, with the
 *  comparison operators between two Beagle::String, which compare the wrapped
 *  strings lexicographically, as `std::string` does.
 */

#ifndef Beagle_Core_String_hpp
#define Beagle_Core_String_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of a `std::string`: a Beagle::Object holding one string.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::String` (alias `String`); register
 *  entries such as `lg.file.name` are Strings. In XML the string is the element's
 *  text. Reading keeps only the **first word**: the text is read with
 *  `operator>>`, so leading blanks are skipped and the value stops at the first
 *  blank (`my file.log` reads as `my`); an empty text reads as an empty string.
 *  Writing inserts the string as content without conversion
 *  (Beagle::XML::Streamer::insertStringContent() with `inConvert` false): a value
 *  containing `<` or `&` that parses as an XML fragment is written as markup.
 *  See Beagle::WrapperT for comparison and conversion.
 */
typedef WrapperT<std::string>
	String;

}


/*!
 *  \brief Tests whether a Beagle::String is less than another, in lexicographic order.
 *  \param inLeftString Left operand.
 *  \param inRightString Right operand.
 *  \return True if the left wrapped string is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::String& inLeftString, const Beagle::String& inRightString)
{
	Beagle_StackTraceBeginM();
	return inLeftString.isLess(inRightString);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::String is less than or equal to another, in lexicographic order.
 *  \param inLeftString Left operand.
 *  \param inRightString Right operand.
 *  \return True if the left wrapped string is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::String& inLeftString, const Beagle::String& inRightString)
{
	Beagle_StackTraceBeginM();
	return (inLeftString.isLess(inRightString) || inLeftString.isEqual(inRightString));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::String is greater than another, in lexicographic order.
 *  \param inLeftString Left operand.
 *  \param inRightString Right operand.
 *  \return True if the left wrapped string is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::String& inLeftString, const Beagle::String& inRightString)
{
	Beagle_StackTraceBeginM();
	return inRightString.isLess(inLeftString);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::String is greater than or equal to another, in lexicographic order.
 *  \param inLeftString Left operand.
 *  \param inRightString Right operand.
 *  \return True if the left wrapped string is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::String& inLeftString, const Beagle::String& inRightString)
{
	Beagle_StackTraceBeginM();
	return (inRightString.isLess(inLeftString) || inLeftString.isEqual(inRightString));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::String is equal to another.
 *  \param inLeftString Left operand.
 *  \param inRightString Right operand.
 *  \return True if the left wrapped string is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::String& inLeftString, const Beagle::String& inRightString)
{
	Beagle_StackTraceBeginM();
	return inLeftString.isEqual(inRightString);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::String is not equal to another.
 *  \param inLeftString Left operand.
 *  \param inRightString Right operand.
 *  \return True if the left wrapped string is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::String& inLeftString, const Beagle::String& inRightString)
{
	Beagle_StackTraceBeginM();
	return (inLeftString.isEqual(inRightString) == false);
	Beagle_StackTraceEndM();
}

#endif // Beagle_Core_String_hpp
