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
 *  \file   Beagle/Core/Char.hpp
 *  \brief  Definition of the type Char and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares the typedef Beagle::Char and its comparison and arithmetic operators,
 *  with another Char or with a char.
 */

#ifndef Beagle_Core_Char_hpp
#define Beagle_Core_Char_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"


namespace Beagle
{

/*!
 *  \brief A char as a Beagle::Object (Beagle::WrapperT<char>).
 *  \ingroup Adapt
 *
 *  Written as the character itself and read with `operator>>`, which skips blanks.
 *  The arithmetic operators below compute in int, as C++ does for char, and
 *  convert the result back to char.
 */
typedef WrapperT<char>
	Char;

}


/*!
 *  \brief     Tests whether a Char is less than another (WrapperT::isLess).
 *  \param     inLeftChar  Left operand.
 *  \param     inRightChar Right operand.
 *  \return    True if \p inLeftChar < \p inRightChar.
 */
inline bool operator<(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.isLess(inRightChar);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief     Tests whether a Char is less than or equal to another (isLess or isEqual).
 *  \param     inLeftChar  Left operand.
 *  \param     inRightChar Right operand.
 *  \return    True if \p inLeftChar <= \p inRightChar.
 */
inline bool operator<=(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return (inLeftChar.isLess(inRightChar) || inLeftChar.isEqual(inRightChar));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief     Tests whether a Char is greater than another (WrapperT::isLess, operands swapped).
 *  \param     inLeftChar  Left operand.
 *  \param     inRightChar Right operand.
 *  \return    True if \p inLeftChar > \p inRightChar.
 */
inline bool operator>(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return inRightChar.isLess(inLeftChar);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief     Tests whether a Char is greater than or equal to another (isLess or isEqual).
 *  \param     inLeftChar  Left operand.
 *  \param     inRightChar Right operand.
 *  \return    True if \p inLeftChar >= \p inRightChar.
 */
inline bool operator>=(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return (inRightChar.isLess(inLeftChar) || inLeftChar.isEqual(inRightChar));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief     Tests whether two Char are equal (WrapperT::isEqual).
 *  \param     inLeftChar  Left operand.
 *  \param     inRightChar Right operand.
 *  \return    True if the values are equal.
 */
inline bool operator==(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.isEqual(inRightChar);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief     Tests whether two Char differ (WrapperT::isEqual).
 *  \param     inLeftChar  Left operand.
 *  \param     inRightChar Right operand.
 *  \return    True if the values differ.
 */
inline bool operator!=(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return (inLeftChar.isEqual(inRightChar) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether the value of a Char equals a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  Result of `inLeftChar.getWrappedValue() == inRightChar`.
 */
inline bool operator==(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() == inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether the value of a Char differs from a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  Result of `inLeftChar.getWrappedValue() != inRightChar`.
 */
inline bool operator!=(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() != inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether the value of a Char is less than a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  Result of `inLeftChar.getWrappedValue() < inRightChar`.
 */
inline bool operator<(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() < inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether the value of a Char is less than or equal to a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  Result of `inLeftChar.getWrappedValue() <= inRightChar`.
 */
inline bool operator<=(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() <= inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether the value of a Char is greater than a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  Result of `inLeftChar.getWrappedValue() > inRightChar`.
 */
inline bool operator>(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() > inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether the value of a Char is greater than or equal to a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  Result of `inLeftChar.getWrappedValue() >= inRightChar`.
 */
inline bool operator>=(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() >= inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Increments a Char in place (prefix).
 *  \param   inChar Char to increment.
 *  \return  Reference to \p inChar, incremented.
 */
inline Beagle::Char& operator++(Beagle::Char& inChar)
{
	Beagle_StackTraceBeginM();
	inChar.getWrappedValue()++;
	return inChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Increments a Char in place (postfix).
 *  \param   inChar Char to increment.
 *  \return  Copy of \p inChar before the increment.
 */
inline Beagle::Char operator++(Beagle::Char& inChar, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Char lChar = inChar;
	inChar.getWrappedValue()++;
	return lChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the sum of a Char and a Char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator+(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() + inRightChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the sum of a Char and a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator+(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() + inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `+=` with a Char to a Char in place.
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  \p inLeftChar, modified.
 */
inline Beagle::Char& operator+=(Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() += inRightChar.getWrappedValue();
	return inLeftChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `+=` with a char to a Char in place.
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  \p inLeftChar, modified.
 */
inline Beagle::Char& operator+=(Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() += inRightChar;
	return inLeftChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Decrements a Char in place (prefix).
 *  \param   inChar Char to decrement.
 *  \return  Reference to \p inChar, decremented.
 */
inline Beagle::Char& operator--(Beagle::Char& inChar)
{
	Beagle_StackTraceBeginM();
	inChar.getWrappedValue()--;
	return inChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Decrements a Char in place (postfix).
 *  \param   inChar Char to decrement.
 *  \return  Copy of \p inChar before the decrement.
 */
inline Beagle::Char operator--(Beagle::Char& inChar, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Char lChar = inChar;
	inChar.getWrappedValue()--;
	return lChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the difference of a Char and a Char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator-(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() - inRightChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the difference of a Char and a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator-(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() - inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `-=` with a Char to a Char in place.
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  \p inLeftChar, modified.
 */
inline Beagle::Char& operator-=(Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() -= inRightChar.getWrappedValue();
	return inLeftChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `-=` with a char to a Char in place.
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  \p inLeftChar, modified.
 */
inline Beagle::Char& operator-=(Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() -= inRightChar;
	return inLeftChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the product of a Char and a Char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator*(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() * inRightChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the product of a Char and a char.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator*(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() * inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `*=` with a Char to a Char in place.
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  \p inLeftChar, modified.
 */
inline Beagle::Char& operator*=(Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() *= inRightChar.getWrappedValue();
	return inLeftChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `*=` with a char to a Char in place.
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  \p inLeftChar, modified.
 */
inline Beagle::Char& operator*=(Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() *= inRightChar;
	return inLeftChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the quotient of a Char and a Char; integer division, undefined if the divisor is 0.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator/(const Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() / inRightChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the quotient of a Char and a char; integer division, undefined if the divisor is 0.
 *  \param   inLeftChar Left operand.
 *  \param   inRightChar Right operand.
 *  \return  New Char holding the result, computed in int and converted to char.
 */
inline Beagle::Char operator/(const Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	return inLeftChar.getWrappedValue() / inRightChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `/=` with a Char to a Char in place (integer division, undefined if the divisor is 0).
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  \p inLeftChar, modified.
 */
inline Beagle::Char& operator/=(Beagle::Char& inLeftChar, const Beagle::Char& inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() /= inRightChar.getWrappedValue();
	return inLeftChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Applies `/=` with a char to a Char in place (integer division, undefined if the divisor is 0).
 *  \param   inLeftChar Char modified.
 *  \param   inRightChar Right operand.
 *  \return  A copy of \p inLeftChar after the operation (this overload returns by value).
 */
inline Beagle::Char operator/=(Beagle::Char& inLeftChar, char inRightChar)
{
	Beagle_StackTraceBeginM();
	inLeftChar.getWrappedValue() /= inRightChar;
	return inLeftChar;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Char_hpp
