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
 *  \file   Beagle/Core/ULong.hpp
 *  \brief  Definition of the type ULong and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::ULong and Beagle::ULongArray, the Beagle::Object wrappers of
 *  `unsigned long` and of a vector of `unsigned long`, with the comparison and
 *  arithmetic operators that let a Beagle::ULong be used like the value it wraps.
 *  The operators work on the wrapped values with the usual `unsigned long`
 *  arithmetic: division truncates, results wrap modulo \f$2^n\f$ (\f$n\f$ the width
 *  of `unsigned long`), so subtracting a larger value gives a large positive
 *  number, and division by zero is undefined behaviour.
 */

#ifndef Beagle_Core_ULong_hpp
#define Beagle_Core_ULong_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of an `unsigned long`: a Beagle::Object holding one value.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::ULong` (alias `ULong`). Written in XML as the
 *  decimal value; see Beagle::WrapperT for reading, comparison and conversion.
 */
typedef WrapperT<unsigned long>
	ULong;

/*!
 *  \brief Array of `unsigned long`: a Beagle::Object that is also a `std::vector<unsigned long>`.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::ULongArray` (alias `ULongArray`). Written in
 *  XML as the values separated by commas, for example `1,2,3`; see
 *  Beagle::ArrayT.
 */
typedef ArrayT<unsigned long>
	ULongArray;

}


/*!
 *  \brief Tests whether a Beagle::ULong is less than another.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the left wrapped value is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.isLess(inRightULong);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is less than or equal to another.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the left wrapped value is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return (inLeftULong.isLess(inRightULong) || inLeftULong.isEqual(inRightULong));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is greater than another.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the left wrapped value is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return inRightULong.isLess(inLeftULong);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is greater than or equal to another.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the left wrapped value is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return (inRightULong.isLess(inLeftULong) || inLeftULong.isEqual(inRightULong));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is equal to another.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the left wrapped value is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.isEqual(inRightULong);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is not equal to another.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the left wrapped value is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return (inLeftULong.isEqual(inRightULong) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is equal to an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the wrapped value is equal to \p inRightULong.
 */
inline bool operator==(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() == inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is not equal to an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the wrapped value is not equal to \p inRightULong.
 */
inline bool operator!=(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() != inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is less than an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the wrapped value is less than \p inRightULong.
 */
inline bool operator<(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() < inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is less than or equal to an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightULong.
 */
inline bool operator<=(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() <= inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is greater than an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the wrapped value is greater than \p inRightULong.
 */
inline bool operator>(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() > inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::ULong is greater than or equal to an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightULong.
 */
inline bool operator>=(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() >= inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::ULong by one (prefix form).
 *  \param inULong Wrapper modified.
 *  \return Reference to \p inULong, after the change.
 */
inline Beagle::ULong& operator++(Beagle::ULong& inULong)
{
	Beagle_StackTraceBeginM();
	inULong.getWrappedValue()++;
	return inULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::ULong by one (postfix form).
 *  \param inULong Wrapper modified.
 *  \return A copy of \p inULong taken before the change.
 */
inline Beagle::ULong operator++(Beagle::ULong& inULong, int)
{
	Beagle_StackTraceBeginM();
	Beagle::ULong lULong = inULong;
	inULong.getWrappedValue()++;
	return lULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::ULong and a Beagle::ULong.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the sum of the wrapped values.
 */
inline Beagle::ULong operator+(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() + inRightULong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::ULong and an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the sum of the wrapped values.
 */
inline Beagle::ULong operator+(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() + inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a Beagle::ULong to a Beagle::ULong, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return Reference to \p inLeftULong, after the change.
 */
inline Beagle::ULong& operator+=(Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() += inRightULong.getWrappedValue();
	return inLeftULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an unsigned long to a Beagle::ULong, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return Reference to \p inLeftULong, after the change.
 */
inline Beagle::ULong& operator+=(Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() += inRightULong;
	return inLeftULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::ULong by one (prefix form).
 *  \param inULong Wrapper modified.
 *  \return Reference to \p inULong, after the change.
 */
inline Beagle::ULong& operator--(Beagle::ULong& inULong)
{
	Beagle_StackTraceBeginM();
	inULong.getWrappedValue()--;
	return inULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::ULong by one (postfix form).
 *  \param inULong Wrapper modified.
 *  \return A copy of \p inULong taken before the change.
 */
inline Beagle::ULong operator--(Beagle::ULong& inULong, int)
{
	Beagle_StackTraceBeginM();
	Beagle::ULong lULong = inULong;
	inULong.getWrappedValue()--;
	return lULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::ULong from a Beagle::ULong.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the difference of the wrapped values.
 */
inline Beagle::ULong operator-(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() - inRightULong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an unsigned long from a Beagle::ULong.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the difference of the wrapped values.
 */
inline Beagle::ULong operator-(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() - inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::ULong from a Beagle::ULong, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return Reference to \p inLeftULong, after the change.
 */
inline Beagle::ULong& operator-=(Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() -= inRightULong.getWrappedValue();
	return inLeftULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an unsigned long from a Beagle::ULong, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return Reference to \p inLeftULong, after the change.
 */
inline Beagle::ULong& operator-=(Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() -= inRightULong;
	return inLeftULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::ULong by a Beagle::ULong.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the product of the wrapped values.
 */
inline Beagle::ULong operator*(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() * inRightULong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::ULong by an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the product of the wrapped values.
 */
inline Beagle::ULong operator*(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() * inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::ULong by a Beagle::ULong, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return Reference to \p inLeftULong, after the change.
 */
inline Beagle::ULong& operator*=(Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() *= inRightULong.getWrappedValue();
	return inLeftULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::ULong by an unsigned long, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return Reference to \p inLeftULong, after the change.
 */
inline Beagle::ULong& operator*=(Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() *= inRightULong;
	return inLeftULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::ULong by a Beagle::ULong.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the quotient of the wrapped values. Integer division, truncated.
 */
inline Beagle::ULong operator/(const Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() / inRightULong.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::ULong by an unsigned long.
 *  \param inLeftULong Left operand.
 *  \param inRightULong Right operand.
 *  \return A new Beagle::ULong holding the quotient of the wrapped values. Integer division, truncated.
 */
inline Beagle::ULong operator/(const Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	return inLeftULong.getWrappedValue() / inRightULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::ULong by a Beagle::ULong, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return Reference to \p inLeftULong, after the change.
 *
 *  Integer division, truncated.
 */
inline Beagle::ULong& operator/=(Beagle::ULong& inLeftULong, const Beagle::ULong& inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() /= inRightULong.getWrappedValue();
	return inLeftULong;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::ULong by an unsigned long, in place.
 *  \param inLeftULong Wrapper modified.
 *  \param inRightULong Right operand.
 *  \return A copy of \p inLeftULong after the change. Unlike the other compound
 *    assignments, this one returns a copy, not a reference.
 *
 *  Integer division, truncated.
 */
inline Beagle::ULong operator/=(Beagle::ULong& inLeftULong, unsigned long inRightULong)
{
	Beagle_StackTraceBeginM();
	inLeftULong.getWrappedValue() /= inRightULong;
	return inLeftULong;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_ULong_hpp
