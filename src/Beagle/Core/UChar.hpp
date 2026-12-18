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
 *  \file   Beagle/Core/UChar.hpp
 *  \brief  Definition of the type UChar and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::UChar, the Beagle::Object wrapper of `unsigned char`, with the
 *  comparison and arithmetic operators that let a Beagle::UChar be used like the
 *  value it wraps. The operators compute in `int` (the operands are promoted) and
 *  convert the result back to `unsigned char`, modulo 256: 250 + 10 gives 4,
 *  3 - 5 gives 254, and ++ and -- wrap likewise. Division truncates, and division
 *  by zero is undefined behaviour. There is no array type for `unsigned char`.
 */

#ifndef Beagle_Core_UChar_hpp
#define Beagle_Core_UChar_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of an `unsigned char`: a Beagle::Object holding one value.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::UChar` (alias `UChar`). In XML the value
 *  is written as a number from 0 to 255 (65 is written `65`) and read strictly:
 *  a number above 255, a negative one or other text throws a
 *  Beagle::IOException; an empty text reads as 0. Before Open BEAGLE 4.0 the
 *  value was written as the character of its code (65 as `A`, 0 as a NUL), so
 *  that 0, the blanks and the codes above 127 could not be read back; a single
 *  non-blank character that is not a digit is still read as its code. See
 *  Beagle::WrapperT for reading, comparison and conversion.
 */
typedef WrapperT<unsigned char>
	UChar;

}


/*!
 *  \brief Tests whether a Beagle::UChar is less than another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the left wrapped value is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.isLess(inRightUChar);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is less than or equal to another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the left wrapped value is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return (inLeftUChar.isLess(inRightUChar) || inLeftUChar.isEqual(inRightUChar));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is greater than another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the left wrapped value is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inRightUChar.isLess(inLeftUChar);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is greater than or equal to another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the left wrapped value is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return (inRightUChar.isLess(inLeftUChar) || inLeftUChar.isEqual(inRightUChar));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is equal to another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the left wrapped value is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.isEqual(inRightUChar);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is not equal to another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the left wrapped value is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return (inLeftUChar.isEqual(inRightUChar) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is equal to an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the wrapped value is equal to \p inRightUChar.
 */
inline bool operator==(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() == inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is not equal to an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the wrapped value is not equal to \p inRightUChar.
 */
inline bool operator!=(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() != inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is less than an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the wrapped value is less than \p inRightUChar.
 */
inline bool operator<(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() < inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is less than or equal to an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightUChar.
 */
inline bool operator<=(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() <= inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is greater than an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the wrapped value is greater than \p inRightUChar.
 */
inline bool operator>(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() > inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UChar is greater than or equal to an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightUChar.
 */
inline bool operator>=(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() >= inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::UChar (prefix version).
 *  \param inUChar Wrapper changed in place.
 *  \return \p inUChar, after the increment.
 */
inline Beagle::UChar& operator++(Beagle::UChar& inUChar)
{
	Beagle_StackTraceBeginM();
	inUChar.getWrappedValue()++;
	return inUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::UChar (postfix version).
 *  \param inUChar Wrapper changed in place.
 *  \return A copy of \p inUChar taken before the increment.
 */
inline Beagle::UChar operator++(Beagle::UChar& inUChar, int)
{
	Beagle_StackTraceBeginM();
	Beagle::UChar lUChar = inUChar;
	inUChar.getWrappedValue()++;
	return lUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two Beagle::UChar.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value plus the right wrapped value.
 */
inline Beagle::UChar operator+(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() + inRightUChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an `unsigned char` to a Beagle::UChar.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value plus \p inRightUChar.
 */
inline Beagle::UChar operator+(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() + inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds another Beagle::UChar to a Beagle::UChar in place.
 *  \param inLeftUChar Wrapper to which \p inRightUChar is added; changed in place.
 *  \param inRightUChar Right operand.
 *  \return \p inLeftUChar.
 */
inline Beagle::UChar& operator+=(Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() += inRightUChar.getWrappedValue();
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an `unsigned char` to a Beagle::UChar in place.
 *  \param inLeftUChar Wrapper to which \p inRightUChar is added; changed in place.
 *  \param inRightUChar Right operand.
 *  \return \p inLeftUChar.
 */
inline Beagle::UChar& operator+=(Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() += inRightUChar;
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::UChar (prefix version).
 *  \param inUChar Wrapper changed in place.
 *  \return \p inUChar, after the decrement.
 */
inline Beagle::UChar& operator--(Beagle::UChar& inUChar)
{
	Beagle_StackTraceBeginM();
	inUChar.getWrappedValue()--;
	return inUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::UChar (postfix version).
 *  \param inUChar Wrapper changed in place.
 *  \return A copy of \p inUChar taken before the decrement.
 */
inline Beagle::UChar operator--(Beagle::UChar& inUChar, int)
{
	Beagle_StackTraceBeginM();
	Beagle::UChar lUChar = inUChar;
	inUChar.getWrappedValue()--;
	return lUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::UChar from another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value minus the right wrapped value.
 */
inline Beagle::UChar operator-(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() - inRightUChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an `unsigned char` from a Beagle::UChar.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value minus \p inRightUChar.
 */
inline Beagle::UChar operator-(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() - inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts another Beagle::UChar from a Beagle::UChar in place.
 *  \param inLeftUChar Wrapper from which \p inRightUChar is subtracted; changed in place.
 *  \param inRightUChar Right operand.
 *  \return \p inLeftUChar.
 */
inline Beagle::UChar& operator-=(Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() -= inRightUChar.getWrappedValue();
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an `unsigned char` from a Beagle::UChar in place.
 *  \param inLeftUChar Wrapper from which \p inRightUChar is subtracted; changed in place.
 *  \param inRightUChar Right operand.
 *  \return \p inLeftUChar.
 */
inline Beagle::UChar& operator-=(Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() -= inRightUChar;
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies two Beagle::UChar.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value times the right wrapped value.
 */
inline Beagle::UChar operator*(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() * inRightUChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UChar by an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value times \p inRightUChar.
 */
inline Beagle::UChar operator*(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() * inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UChar by another Beagle::UChar in place.
 *  \param inLeftUChar Wrapper multiplied by \p inRightUChar; changed in place.
 *  \param inRightUChar Right operand.
 *  \return \p inLeftUChar.
 */
inline Beagle::UChar& operator*=(Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() *= inRightUChar.getWrappedValue();
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UChar by an `unsigned char` in place.
 *  \param inLeftUChar Wrapper multiplied by \p inRightUChar; changed in place.
 *  \param inRightUChar Right operand.
 *  \return \p inLeftUChar.
 */
inline Beagle::UChar& operator*=(Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() *= inRightUChar;
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UChar by another.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value divided by the right wrapped value.
 */
inline Beagle::UChar operator/(const Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() / inRightUChar.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UChar by an `unsigned char`.
 *  \param inLeftUChar Left operand.
 *  \param inRightUChar Right operand.
 *  \return A new Beagle::UChar holding the left wrapped value divided by \p inRightUChar.
 */
inline Beagle::UChar operator/(const Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	return inLeftUChar.getWrappedValue() / inRightUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UChar by another Beagle::UChar in place.
 *  \param inLeftUChar Wrapper divided by \p inRightUChar; changed in place.
 *  \param inRightUChar Right operand.
 *  \return \p inLeftUChar.
 */
inline Beagle::UChar& operator/=(Beagle::UChar& inLeftUChar, const Beagle::UChar& inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() /= inRightUChar.getWrappedValue();
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UChar by an `unsigned char` in place.
 *  \param inLeftUChar Wrapper divided by \p inRightUChar; changed in place.
 *  \param inRightUChar Right operand.
 *  \return Reference to \p inLeftUChar, after the change.
 */
inline Beagle::UChar& operator/=(Beagle::UChar& inLeftUChar, unsigned char inRightUChar)
{
	Beagle_StackTraceBeginM();
	inLeftUChar.getWrappedValue() /= inRightUChar;
	return inLeftUChar;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_UChar_hpp
