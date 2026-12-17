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
 *  \file   Beagle/Core/Long.hpp
 *  \brief  Definition of the type Long and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Long and Beagle::LongArray, the Beagle::Object wrappers of `long`
 *  and of a vector of `long`, with the comparison and arithmetic operators that let
 *  a Beagle::Long be used like the value it wraps. The operators work on the
 *  wrapped values with the usual `long` arithmetic: division truncates toward zero,
 *  and overflow and division by zero are undefined behaviour, as for `long`.
 */

#ifndef Beagle_Core_Long_hpp
#define Beagle_Core_Long_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of a `long`: a Beagle::Object holding one value.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::Long` (alias `Long`). Written in XML as the
 *  decimal value; see Beagle::WrapperT for reading, comparison and conversion.
 */
typedef WrapperT<long>
	Long;

/*!
 *  \brief Array of `long`: a Beagle::Object that is also a `std::vector<long>`.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::LongArray` (alias `LongArray`). Written in
 *  XML as the values separated by commas, for example `1,-2,3`; see
 *  Beagle::ArrayT.
 */
typedef ArrayT<long>
	LongArray;

/*!
 *  \brief Returns the absolute value of a Beagle::Long.
 *  \param inValue Wrapper whose value is taken.
 *  \return A new Beagle::Long holding std::abs() of the wrapped value. As for
 *    std::abs(), the result is undefined for the most negative `long`.
 *  \ingroup Adapt
 *
 *  Specialization of the template Beagle::absolute() of `Beagle/macros.hpp`.
 */
template <>
inline Long absolute(const Long& inValue)
{
	Beagle_StackTraceBeginM();
	return Long(std::abs(inValue.getWrappedValue()));
	Beagle_StackTraceEndM();
}

}


/*!
 *  \brief Tests whether a Beagle::Long is less than another.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the left wrapped value is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.isLess(inRightLong);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is less than or equal to another.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the left wrapped value is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return (inLeftLong.isLess(inRightLong) || inLeftLong.isEqual(inRightLong));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is greater than another.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the left wrapped value is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return inRightLong.isLess(inLeftLong);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is greater than or equal to another.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the left wrapped value is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return (inRightLong.isLess(inLeftLong) || inLeftLong.isEqual(inRightLong));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is equal to another.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the left wrapped value is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.isEqual(inRightLong);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is not equal to another.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the left wrapped value is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return (inLeftLong.isEqual(inRightLong) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is equal to a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the wrapped value is equal to \p inRightLong.
 */
inline bool operator==(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() == inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is not equal to a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the wrapped value is not equal to \p inRightLong.
 */
inline bool operator!=(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() != inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is less than a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the wrapped value is less than \p inRightLong.
 */
inline bool operator<(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() < inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is less than or equal to a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightLong.
 */
inline bool operator<=(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() <= inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is greater than a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the wrapped value is greater than \p inRightLong.
 */
inline bool operator>(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() > inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Long is greater than or equal to a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightLong.
 */
inline bool operator>=(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() >= inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::Long by one (prefix form).
 *  \param inLong Wrapper modified.
 *  \return Reference to \p inLong, after the change.
 */
inline Beagle::Long& operator++(Beagle::Long& inLong)
{
	Beagle_StackTraceBeginM();
	inLong.getWrappedValue()++;
	return inLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::Long by one (postfix form).
 *  \param inLong Wrapper modified.
 *  \return A copy of \p inLong taken before the change.
 */
inline Beagle::Long operator++(Beagle::Long& inLong, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Long lLong = inLong;
	inLong.getWrappedValue()++;
	return lLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::Long and a Beagle::Long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the sum of the wrapped values.
 */
inline Beagle::Long operator+(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() + inRightLong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::Long and a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the sum of the wrapped values.
 */
inline Beagle::Long operator+(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() + inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a Beagle::Long to a Beagle::Long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return Reference to \p inLeftLong, after the change.
 */
inline Beagle::Long& operator+=(Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() += inRightLong.getWrappedValue();
	return inLeftLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a long to a Beagle::Long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return Reference to \p inLeftLong, after the change.
 */
inline Beagle::Long& operator+=(Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() += inRightLong;
	return inLeftLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::Long by one (prefix form).
 *  \param inLong Wrapper modified.
 *  \return Reference to \p inLong, after the change.
 */
inline Beagle::Long& operator--(Beagle::Long& inLong)
{
	Beagle_StackTraceBeginM();
	inLong.getWrappedValue()--;
	return inLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::Long by one (postfix form).
 *  \param inLong Wrapper modified.
 *  \return A copy of \p inLong taken before the change.
 */
inline Beagle::Long operator--(Beagle::Long& inLong, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Long lLong = inLong;
	inLong.getWrappedValue()--;
	return lLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::Long from a Beagle::Long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the difference of the wrapped values.
 */
inline Beagle::Long operator-(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() - inRightLong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a long from a Beagle::Long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the difference of the wrapped values.
 */
inline Beagle::Long operator-(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() - inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::Long from a Beagle::Long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return Reference to \p inLeftLong, after the change.
 */
inline Beagle::Long& operator-=(Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() -= inRightLong.getWrappedValue();
	return inLeftLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a long from a Beagle::Long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return Reference to \p inLeftLong, after the change.
 */
inline Beagle::Long& operator-=(Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() -= inRightLong;
	return inLeftLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Long by a Beagle::Long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the product of the wrapped values.
 */
inline Beagle::Long operator*(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() * inRightLong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Long by a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the product of the wrapped values.
 */
inline Beagle::Long operator*(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() * inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Long by a Beagle::Long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return Reference to \p inLeftLong, after the change.
 */
inline Beagle::Long& operator*=(Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() *= inRightLong.getWrappedValue();
	return inLeftLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Long by a long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return Reference to \p inLeftLong, after the change.
 */
inline Beagle::Long& operator*=(Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() *= inRightLong;
	return inLeftLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Long by a Beagle::Long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the quotient of the wrapped values. Integer division, truncated toward zero.
 */
inline Beagle::Long operator/(const Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() / inRightLong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Long by a long.
 *  \param inLeftLong Left operand.
 *  \param inRightLong Right operand.
 *  \return A new Beagle::Long holding the quotient of the wrapped values. Integer division, truncated toward zero.
 */
inline Beagle::Long operator/(const Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	return inLeftLong.getWrappedValue() / inRightLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Long by a Beagle::Long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return Reference to \p inLeftLong, after the change.
 *
 *  Integer division, truncated toward zero.
 */
inline Beagle::Long& operator/=(Beagle::Long& inLeftLong, const Beagle::Long& inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() /= inRightLong.getWrappedValue();
	return inLeftLong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Long by a long, in place.
 *  \param inLeftLong Wrapper modified.
 *  \param inRightLong Right operand.
 *  \return A copy of \p inLeftLong after the change. Unlike the other compound
 *    assignments, this one returns a copy, not a reference.
 *
 *  Integer division, truncated toward zero.
 */
inline Beagle::Long operator/=(Beagle::Long& inLeftLong, long inRightLong)
{
	Beagle_StackTraceBeginM();
	inLeftLong.getWrappedValue() /= inRightLong;
	return inLeftLong;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Long_hpp
