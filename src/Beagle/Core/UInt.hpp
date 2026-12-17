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
 *  \file   Beagle/Core/UInt.hpp
 *  \brief  Definition of the type UInt and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::UInt and Beagle::UIntArray, the Beagle::Object wrappers of
 *  `unsigned int` and of a vector of `unsigned int`, with the comparison and
 *  arithmetic operators that let a Beagle::UInt be used like the value it wraps.
 *  The operators use unsigned arithmetic: results wrap modulo \f$2^{32}\f$ (for
 *  the usual 32-bit `unsigned int`), so subtracting a larger value or decrementing
 *  0 gives a large value; division truncates, and division by zero is undefined
 *  behaviour.
 */

#ifndef Beagle_Core_UInt_hpp
#define Beagle_Core_UInt_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of an `unsigned int`: a Beagle::Object holding one value.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::UInt` (alias `UInt`); the most common
 *  type of register entries (sizes, counts, levels). Written in XML as the decimal
 *  value; reading refuses a negative or fractional value and one out of range
 *  (see Beagle::WrapperT for reading, comparison and conversion).
 */
typedef WrapperT<unsigned int>
	UInt;

/*!
 *  \brief Array of `unsigned int`: a Beagle::Object that is also a `std::vector<unsigned int>`.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::UIntArray` (alias `UIntArray`). Written
 *  in XML as the values separated by commas, for example `100,100,50`; see
 *  Beagle::ArrayT.
 */
typedef ArrayT<unsigned int>
	UIntArray;

}


/*!
 *  \brief Tests whether a Beagle::UInt is less than another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the left wrapped value is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.isLess(inRightUInt);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is less than or equal to another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the left wrapped value is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return (inLeftUInt.isLess(inRightUInt) || inLeftUInt.isEqual(inRightUInt));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is greater than another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the left wrapped value is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inRightUInt.isLess(inLeftUInt);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is greater than or equal to another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the left wrapped value is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return (inRightUInt.isLess(inLeftUInt) || inLeftUInt.isEqual(inRightUInt));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is equal to another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the left wrapped value is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.isEqual(inRightUInt);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is not equal to another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the left wrapped value is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return (inLeftUInt.isEqual(inRightUInt) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is equal to an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the wrapped value is equal to \p inRightUInt.
 */
inline bool operator==(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() == inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is not equal to an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the wrapped value is not equal to \p inRightUInt.
 */
inline bool operator!=(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() != inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is less than an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the wrapped value is less than \p inRightUInt.
 */
inline bool operator<(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() < inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is less than or equal to an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightUInt.
 */
inline bool operator<=(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() <= inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is greater than an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the wrapped value is greater than \p inRightUInt.
 */
inline bool operator>(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() > inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UInt is greater than or equal to an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightUInt.
 */
inline bool operator>=(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() >= inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::UInt (prefix version).
 *  \param inUInt Wrapper changed in place.
 *  \return \p inUInt, after the increment.
 */
inline Beagle::UInt& operator++(Beagle::UInt& inUInt)
{
	Beagle_StackTraceBeginM();
	inUInt.getWrappedValue()++;
	return inUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::UInt (postfix version).
 *  \param inUInt Wrapper changed in place.
 *  \return A copy of \p inUInt taken before the increment.
 */
inline Beagle::UInt operator++(Beagle::UInt& inUInt, int)
{
	Beagle_StackTraceBeginM();
	Beagle::UInt lUInt = inUInt;
	inUInt.getWrappedValue()++;
	return lUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two Beagle::UInt.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value plus the right wrapped value.
 */
inline Beagle::UInt operator+(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() + inRightUInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an `unsigned int` to a Beagle::UInt.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value plus \p inRightUInt.
 */
inline Beagle::UInt operator+(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() + inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds another Beagle::UInt to a Beagle::UInt in place.
 *  \param inLeftUInt Wrapper to which \p inRightUInt is added; changed in place.
 *  \param inRightUInt Right operand.
 *  \return \p inLeftUInt.
 */
inline Beagle::UInt& operator+=(Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() += inRightUInt.getWrappedValue();
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an `unsigned int` to a Beagle::UInt in place.
 *  \param inLeftUInt Wrapper to which \p inRightUInt is added; changed in place.
 *  \param inRightUInt Right operand.
 *  \return \p inLeftUInt.
 */
inline Beagle::UInt& operator+=(Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() += inRightUInt;
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::UInt (prefix version).
 *  \param inUInt Wrapper changed in place.
 *  \return \p inUInt, after the decrement.
 */
inline Beagle::UInt& operator--(Beagle::UInt& inUInt)
{
	Beagle_StackTraceBeginM();
	inUInt.getWrappedValue()--;
	return inUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::UInt (postfix version).
 *  \param inUInt Wrapper changed in place.
 *  \return A copy of \p inUInt taken before the decrement.
 */
inline Beagle::UInt operator--(Beagle::UInt& inUInt, int)
{
	Beagle_StackTraceBeginM();
	Beagle::UInt lUInt = inUInt;
	inUInt.getWrappedValue()--;
	return lUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::UInt from another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value minus the right wrapped value.
 */
inline Beagle::UInt operator-(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() - inRightUInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an `unsigned int` from a Beagle::UInt.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value minus \p inRightUInt.
 */
inline Beagle::UInt operator-(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() - inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts another Beagle::UInt from a Beagle::UInt in place.
 *  \param inLeftUInt Wrapper from which \p inRightUInt is subtracted; changed in place.
 *  \param inRightUInt Right operand.
 *  \return \p inLeftUInt.
 */
inline Beagle::UInt& operator-=(Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() -= inRightUInt.getWrappedValue();
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an `unsigned int` from a Beagle::UInt in place.
 *  \param inLeftUInt Wrapper from which \p inRightUInt is subtracted; changed in place.
 *  \param inRightUInt Right operand.
 *  \return \p inLeftUInt.
 */
inline Beagle::UInt& operator-=(Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() -= inRightUInt;
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies two Beagle::UInt.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value times the right wrapped value.
 */
inline Beagle::UInt operator*(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() * inRightUInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UInt by an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value times \p inRightUInt.
 */
inline Beagle::UInt operator*(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() * inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UInt by another Beagle::UInt in place.
 *  \param inLeftUInt Wrapper multiplied by \p inRightUInt; changed in place.
 *  \param inRightUInt Right operand.
 *  \return \p inLeftUInt.
 */
inline Beagle::UInt& operator*=(Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() *= inRightUInt.getWrappedValue();
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UInt by an `unsigned int` in place.
 *  \param inLeftUInt Wrapper multiplied by \p inRightUInt; changed in place.
 *  \param inRightUInt Right operand.
 *  \return \p inLeftUInt.
 */
inline Beagle::UInt& operator*=(Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() *= inRightUInt;
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UInt by another.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value divided by the right wrapped value.
 */
inline Beagle::UInt operator/(const Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() / inRightUInt.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UInt by an `unsigned int`.
 *  \param inLeftUInt Left operand.
 *  \param inRightUInt Right operand.
 *  \return A new Beagle::UInt holding the left wrapped value divided by \p inRightUInt.
 */
inline Beagle::UInt operator/(const Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	return inLeftUInt.getWrappedValue() / inRightUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UInt by another Beagle::UInt in place.
 *  \param inLeftUInt Wrapper divided by \p inRightUInt; changed in place.
 *  \param inRightUInt Right operand.
 *  \return \p inLeftUInt.
 */
inline Beagle::UInt& operator/=(Beagle::UInt& inLeftUInt, const Beagle::UInt& inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() /= inRightUInt.getWrappedValue();
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UInt by an `unsigned int` in place.
 *  \param inLeftUInt Wrapper divided by \p inRightUInt; changed in place.
 *  \param inRightUInt Right operand.
 *  \return A copy of \p inLeftUInt after the division, not \p inLeftUInt itself as the
 *    other compound assignments return.
 */
inline Beagle::UInt operator/=(Beagle::UInt& inLeftUInt, unsigned int inRightUInt)
{
	Beagle_StackTraceBeginM();
	inLeftUInt.getWrappedValue() /= inRightUInt;
	return inLeftUInt;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_UInt_hpp
