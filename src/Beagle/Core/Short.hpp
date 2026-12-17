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
 *  \file   Beagle/Core/Short.hpp
 *  \brief  Definition of the type Short and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Short and Beagle::ShortArray, the Beagle::Object wrappers of
 *  `short` and of a vector of `short`, with the comparison and arithmetic
 *  operators that let a Beagle::Short be used like the value it wraps. The
 *  operators compute in `int` (the operands are promoted) and convert the result
 *  back to `short`: a result outside [-32768, 32767] wraps modulo \f$2^{16}\f$
 *  (with gcc and clang; before C++20 the conversion is implementation-defined), as
 *  do ++ and -- at the limits. Division truncates toward zero, and division by
 *  zero is undefined behaviour.
 */

#ifndef Beagle_Core_Short_hpp
#define Beagle_Core_Short_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of a `short`: a Beagle::Object holding one value.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::Short` (alias `Short`). Written in XML as
 *  the decimal value; see Beagle::WrapperT for reading, comparison and conversion.
 */
typedef WrapperT<short>
	Short;

/*!
 *  \brief Array of `short`: a Beagle::Object that is also a `std::vector<short>`.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::ShortArray` (alias `ShortArray`). Written
 *  in XML as the values separated by commas, for example `1,-2,3`; see
 *  Beagle::ArrayT.
 */
typedef ArrayT<short>
	ShortArray;

/*!
 *  \brief Returns the absolute value of a Beagle::Short.
 *  \param inValue Wrapper whose value is taken.
 *  \return A new Beagle::Short holding std::abs() of the wrapped value. The absolute
 *    value of -32768 does not fit in a `short` and converts back to -32768.
 *  \ingroup Adapt
 *
 *  Specialization of the template Beagle::absolute() of `Beagle/macros.hpp`.
 */
template <>
inline Short absolute(const Short& inValue)
{
	Beagle_StackTraceBeginM();
	return Short(std::abs(inValue.getWrappedValue()));
	Beagle_StackTraceEndM();
}

}


/*!
 *  \brief Tests whether a Beagle::Short is less than another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the left wrapped value is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.isLess(inRightShort);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is less than or equal to another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the left wrapped value is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return (inLeftShort.isLess(inRightShort) || inLeftShort.isEqual(inRightShort));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is greater than another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the left wrapped value is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return inRightShort.isLess(inLeftShort);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is greater than or equal to another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the left wrapped value is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return (inRightShort.isLess(inLeftShort) || inLeftShort.isEqual(inRightShort));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is equal to another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the left wrapped value is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.isEqual(inRightShort);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is not equal to another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the left wrapped value is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return (inLeftShort.isEqual(inRightShort) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is equal to a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the wrapped value is equal to \p inRightShort.
 */
inline bool operator==(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() == inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is not equal to a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the wrapped value is not equal to \p inRightShort.
 */
inline bool operator!=(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() != inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is less than a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the wrapped value is less than \p inRightShort.
 */
inline bool operator<(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() < inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is less than or equal to a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightShort.
 */
inline bool operator<=(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() <= inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is greater than a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the wrapped value is greater than \p inRightShort.
 */
inline bool operator>(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() > inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::Short is greater than or equal to a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightShort.
 */
inline bool operator>=(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() >= inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::Short (prefix version).
 *  \param inShort Wrapper changed in place.
 *  \return \p inShort, after the increment.
 */
inline Beagle::Short& operator++(Beagle::Short& inShort)
{
	Beagle_StackTraceBeginM();
	inShort.getWrappedValue()++;
	return inShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::Short (postfix version).
 *  \param inShort Wrapper changed in place.
 *  \return A copy of \p inShort taken before the increment.
 */
inline Beagle::Short operator++(Beagle::Short& inShort, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Short lShort = inShort;
	inShort.getWrappedValue()++;
	return lShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two Beagle::Short.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value plus the right wrapped value.
 */
inline Beagle::Short operator+(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() + inRightShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a `short` to a Beagle::Short.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value plus \p inRightShort.
 */
inline Beagle::Short operator+(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() + inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds another Beagle::Short to a Beagle::Short in place.
 *  \param inLeftShort Wrapper to which \p inRightShort is added; changed in place.
 *  \param inRightShort Right operand.
 *  \return \p inLeftShort.
 */
inline Beagle::Short& operator+=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() += inRightShort.getWrappedValue();
	return inLeftShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a `short` to a Beagle::Short in place.
 *  \param inLeftShort Wrapper to which \p inRightShort is added; changed in place.
 *  \param inRightShort Right operand.
 *  \return \p inLeftShort.
 */
inline Beagle::Short& operator+=(Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() += inRightShort;
	return inLeftShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::Short (prefix version).
 *  \param inShort Wrapper changed in place.
 *  \return \p inShort, after the decrement.
 */
inline Beagle::Short& operator--(Beagle::Short& inShort)
{
	Beagle_StackTraceBeginM();
	inShort.getWrappedValue()--;
	return inShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::Short (postfix version).
 *  \param inShort Wrapper changed in place.
 *  \return A copy of \p inShort taken before the decrement.
 */
inline Beagle::Short operator--(Beagle::Short& inShort, int)
{
	Beagle_StackTraceBeginM();
	Beagle::Short lShort = inShort;
	inShort.getWrappedValue()--;
	return lShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::Short from another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value minus the right wrapped value.
 */
inline Beagle::Short operator-(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() - inRightShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a `short` from a Beagle::Short.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value minus \p inRightShort.
 */
inline Beagle::Short operator-(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() - inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts another Beagle::Short from a Beagle::Short in place.
 *  \param inLeftShort Wrapper from which \p inRightShort is subtracted; changed in place.
 *  \param inRightShort Right operand.
 *  \return \p inLeftShort.
 */
inline Beagle::Short& operator-=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() -= inRightShort.getWrappedValue();
	return inLeftShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a `short` from a Beagle::Short in place.
 *  \param inLeftShort Wrapper from which \p inRightShort is subtracted; changed in place.
 *  \param inRightShort Right operand.
 *  \return \p inLeftShort.
 */
inline Beagle::Short& operator-=(Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() -= inRightShort;
	return inLeftShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies two Beagle::Short.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value times the right wrapped value.
 */
inline Beagle::Short operator*(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() * inRightShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Short by a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value times \p inRightShort.
 */
inline Beagle::Short operator*(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() * inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Short by another Beagle::Short in place.
 *  \param inLeftShort Wrapper multiplied by \p inRightShort; changed in place.
 *  \param inRightShort Right operand.
 *  \return \p inLeftShort.
 */
inline Beagle::Short& operator*=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() *= inRightShort.getWrappedValue();
	return inLeftShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::Short by a `short` in place.
 *  \param inLeftShort Wrapper multiplied by \p inRightShort; changed in place.
 *  \param inRightShort Right operand.
 *  \return \p inLeftShort.
 */
inline Beagle::Short& operator*=(Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() *= inRightShort;
	return inLeftShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Short by another.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value divided by the right wrapped value.
 */
inline Beagle::Short operator/(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() / inRightShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Short by a `short`.
 *  \param inLeftShort Left operand.
 *  \param inRightShort Right operand.
 *  \return A new Beagle::Short holding the left wrapped value divided by \p inRightShort.
 */
inline Beagle::Short operator/(const Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	return inLeftShort.getWrappedValue() / inRightShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Short by another Beagle::Short in place.
 *  \param inLeftShort Wrapper divided by \p inRightShort; changed in place.
 *  \param inRightShort Right operand.
 *  \return \p inLeftShort.
 */
inline Beagle::Short& operator/=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() /= inRightShort.getWrappedValue();
	return inLeftShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::Short by a `short` in place.
 *  \param inLeftShort Wrapper divided by \p inRightShort; changed in place.
 *  \param inRightShort Right operand.
 *  \return A copy of \p inLeftShort after the division, not \p inLeftShort itself as the
 *    other compound assignments return.
 */
inline Beagle::Short operator/=(Beagle::Short& inLeftShort, short inRightShort)
{
	Beagle_StackTraceBeginM();
	inLeftShort.getWrappedValue() /= inRightShort;
	return inLeftShort;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Short_hpp
