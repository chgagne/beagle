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
 *  \file   Beagle/Core/Int.hpp
 *  \brief  Definition of the type Int and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Int and Beagle::IntArray, the Beagle::Object wrappers of `int`
 *  and of a vector of `int`, with the comparison and arithmetic operators that let
 *  a Beagle::Int be used like the value it wraps. The operators work on the
 *  wrapped values with the usual `int` arithmetic: division truncates toward zero,
 *  and overflow and division by zero are undefined behaviour, as for `int`.
 */

#ifndef Beagle_Core_Int_hpp
#define Beagle_Core_Int_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of an `int`: a Beagle::Object holding one value.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::Int` (alias `Int`). Written in XML as the
 *  decimal value; see Beagle::WrapperT for reading, comparison and conversion.
 */
typedef WrapperT<int>
	Int;

/*!
 *  \brief Array of `int`: a Beagle::Object that is also a `std::vector<int>`.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::IntArray` (alias `IntArray`). Written in
 *  XML as the values separated by commas, for example `1,-2,3`; see
 *  Beagle::ArrayT.
 */
typedef ArrayT<int>
	IntArray;

/*!
 *  \brief Returns the absolute value of a Beagle::Int.
 *  \param inValue Wrapper whose value is taken.
 *  \return A new Beagle::Int holding std::abs() of the wrapped value. As for
 *    std::abs(), the result is undefined for the most negative `int`.
 *  \ingroup Adapt
 *
 *  Specialization of the template Beagle::absolute() of `Beagle/macros.hpp`.
 */
template <>
inline Int absolute(const Int& inValue)
{
	Beagle_StackTraceBeginM();
	return Int(std::abs(inValue.getWrappedValue()));
	Beagle_StackTraceEndM();
}

}


/*!
 *  \brief Tests whether a Beagle::Int is less than another.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the left wrapped value is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.isLess(inRightInt);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is less than or equal to another.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the left wrapped value is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return (inLeftInt.isLess(inRightInt) || inLeftInt.isEqual(inRightInt));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is greater than another.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the left wrapped value is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return inRightInt.isLess(inLeftInt);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is greater than or equal to another.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the left wrapped value is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return (inRightInt.isLess(inLeftInt) || inLeftInt.isEqual(inRightInt));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is equal to another.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the left wrapped value is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.isEqual(inRightInt);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is not equal to another.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the left wrapped value is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return (inLeftInt.isEqual(inRightInt) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is equal to an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the wrapped value is equal to \p inRightInt.
 */
inline bool operator==(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() == inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is not equal to an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the wrapped value is not equal to \p inRightInt.
 */
inline bool operator!=(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() != inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is less than an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the wrapped value is less than \p inRightInt.
 */
inline bool operator<(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() < inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is less than or equal to an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightInt.
 */
inline bool operator<=(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() <= inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is greater than an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the wrapped value is greater than \p inRightInt.
 */
inline bool operator>(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() > inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Int is greater than or equal to an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightInt.
 */
inline bool operator>=(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() >= inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::Int by one (prefix form).
 *  \param inInt Wrapper modified.
 *  \return Reference to \p inInt, after the change.
 */
inline Beagle::Int& operator++(Beagle::Int& inInt)
{
	Beagle_StackTraceBeginM();
	inInt.getWrappedValue()++;
	return inInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::Int by one (postfix form).
 *  \param inInt Wrapper modified.
 *  \return A copy of \p inInt taken before the change.
 */
inline Beagle::Int operator++(Beagle::Int& inInt, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Int lInt = inInt;
	inInt.getWrappedValue()++;
	return lInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::Int and a Beagle::Int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the sum of the wrapped values.
 */
inline Beagle::Int operator+(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() + inRightInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::Int and an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the sum of the wrapped values.
 */
inline Beagle::Int operator+(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() + inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a Beagle::Int to a Beagle::Int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return Reference to \p inLeftInt, after the change.
 */
inline Beagle::Int& operator+=(Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() += inRightInt.getWrappedValue();
	return inLeftInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an int to a Beagle::Int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return Reference to \p inLeftInt, after the change.
 */
inline Beagle::Int& operator+=(Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() += inRightInt;
	return inLeftInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::Int by one (prefix form).
 *  \param inInt Wrapper modified.
 *  \return Reference to \p inInt, after the change.
 */
inline Beagle::Int& operator--(Beagle::Int& inInt)
{
	Beagle_StackTraceBeginM();
	inInt.getWrappedValue()--;
	return inInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::Int by one (postfix form).
 *  \param inInt Wrapper modified.
 *  \return A copy of \p inInt taken before the change.
 */
inline Beagle::Int operator--(Beagle::Int& inInt, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Int lInt = inInt;
	inInt.getWrappedValue()--;
	return lInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::Int from a Beagle::Int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the difference of the wrapped values.
 */
inline Beagle::Int operator-(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() - inRightInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an int from a Beagle::Int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the difference of the wrapped values.
 */
inline Beagle::Int operator-(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() - inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::Int from a Beagle::Int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return Reference to \p inLeftInt, after the change.
 */
inline Beagle::Int& operator-=(Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() -= inRightInt.getWrappedValue();
	return inLeftInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an int from a Beagle::Int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return Reference to \p inLeftInt, after the change.
 */
inline Beagle::Int& operator-=(Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() -= inRightInt;
	return inLeftInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Int by a Beagle::Int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the product of the wrapped values.
 */
inline Beagle::Int operator*(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() * inRightInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Int by an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the product of the wrapped values.
 */
inline Beagle::Int operator*(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() * inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Int by a Beagle::Int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return Reference to \p inLeftInt, after the change.
 */
inline Beagle::Int& operator*=(Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() *= inRightInt.getWrappedValue();
	return inLeftInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Int by an int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return Reference to \p inLeftInt, after the change.
 */
inline Beagle::Int& operator*=(Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() *= inRightInt;
	return inLeftInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Int by a Beagle::Int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the quotient of the wrapped values. Integer division, truncated toward zero.
 */
inline Beagle::Int operator/(const Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() / inRightInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Int by an int.
 *  \param inLeftInt Left operand.
 *  \param inRightInt Right operand.
 *  \return A new Beagle::Int holding the quotient of the wrapped values. Integer division, truncated toward zero.
 */
inline Beagle::Int operator/(const Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	return inLeftInt.getWrappedValue() / inRightInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Int by a Beagle::Int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return Reference to \p inLeftInt, after the change.
 *
 *  Integer division, truncated toward zero.
 */
inline Beagle::Int& operator/=(Beagle::Int& inLeftInt, const Beagle::Int& inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() /= inRightInt.getWrappedValue();
	return inLeftInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Int by an int, in place.
 *  \param inLeftInt Wrapper modified.
 *  \param inRightInt Right operand.
 *  \return A copy of \p inLeftInt after the change. Unlike the other compound
 *    assignments, this one returns a copy, not a reference.
 *
 *  Integer division, truncated toward zero.
 */
inline Beagle::Int operator/=(Beagle::Int& inLeftInt, int inRightInt)
{
	Beagle_StackTraceBeginM();
	inLeftInt.getWrappedValue() /= inRightInt;
	return inLeftInt;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Int_hpp
