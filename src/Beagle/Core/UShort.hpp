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
 *  \file   Beagle/Core/UShort.hpp
 *  \brief  Definition of the type UShort and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::UShort and Beagle::UShortArray, the Beagle::Object wrappers of
 *  `unsigned short` and of a vector of `unsigned short`, with the comparison and
 *  arithmetic operators that let a Beagle::UShort be used like the value it wraps.
 *  The binary operators compute in `int` (the operands are promoted) and convert
 *  the result back to `unsigned short`, so results wrap modulo \f$2^{16}\f$ on the
 *  usual platforms: subtracting a larger value gives a large positive number.
 *  Division truncates, and division by zero is undefined behaviour.
 */

#ifndef Beagle_Core_UShort_hpp
#define Beagle_Core_UShort_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Wrapper of an `unsigned short`: a Beagle::Object holding one value.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::UShort` (alias `UShort`). Written in XML as the
 *  decimal value; see Beagle::WrapperT for reading, comparison and conversion.
 */
typedef WrapperT<unsigned short>
	UShort;

/*!
 *  \brief Array of `unsigned short`: a Beagle::Object that is also a `std::vector<unsigned short>`.
 *  \ingroup Adapt
 *
 *  Registered in the factory as `Beagle::UShortArray` (alias `UShortArray`). Written in
 *  XML as the values separated by commas, for example `1,2,3`; see
 *  Beagle::ArrayT.
 */
typedef ArrayT<unsigned short>
	UShortArray;

}


/*!
 *  \brief Tests whether a Beagle::UShort is less than another.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the left wrapped value is less than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess().
 */
inline bool operator<(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.isLess(inRightUShort);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is less than or equal to another.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the left wrapped value is less than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() or isEqual().
 */
inline bool operator<=(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return (inLeftUShort.isLess(inRightUShort) || inLeftUShort.isEqual(inRightUShort));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is greater than another.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the left wrapped value is greater than the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped.
 */
inline bool operator>(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inRightUShort.isLess(inLeftUShort);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is greater than or equal to another.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the left wrapped value is greater than or equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isLess() with the operands swapped, or isEqual().
 */
inline bool operator>=(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return (inRightUShort.isLess(inLeftUShort) || inLeftUShort.isEqual(inRightUShort));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is equal to another.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the left wrapped value is equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual().
 */
inline bool operator==(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.isEqual(inRightUShort);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is not equal to another.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the left wrapped value is not equal to the right one.
 *
 *  Computed with Beagle::WrapperT::isEqual(), negated.
 */
inline bool operator!=(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return (inLeftUShort.isEqual(inRightUShort) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is equal to an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the wrapped value is equal to \p inRightUShort.
 */
inline bool operator==(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() == inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is not equal to an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the wrapped value is not equal to \p inRightUShort.
 */
inline bool operator!=(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() != inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is less than an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the wrapped value is less than \p inRightUShort.
 */
inline bool operator<(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() < inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is less than or equal to an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightUShort.
 */
inline bool operator<=(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() <= inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is greater than an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the wrapped value is greater than \p inRightUShort.
 */
inline bool operator>(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() > inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Beagle::UShort is greater than or equal to an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightUShort.
 */
inline bool operator>=(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() >= inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::UShort by one (prefix form).
 *  \param inUShort Wrapper modified.
 *  \return Reference to \p inUShort, after the change.
 */
inline Beagle::UShort& operator++(Beagle::UShort& inUShort)
{
	Beagle_StackTraceBeginM();
	inUShort.getWrappedValue()++;
	return inUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Increments a Beagle::UShort by one (postfix form).
 *  \param inUShort Wrapper modified.
 *  \return A copy of \p inUShort taken before the change.
 */
inline Beagle::UShort operator++(Beagle::UShort& inUShort, int)
{
	Beagle_StackTraceBeginM();
	Beagle::UShort lUShort = inUShort;
	inUShort.getWrappedValue()++;
	return lUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::UShort and a Beagle::UShort.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the sum of the wrapped values.
 */
inline Beagle::UShort operator+(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() + inRightUShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two values: a Beagle::UShort and an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the sum of the wrapped values.
 */
inline Beagle::UShort operator+(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() + inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a Beagle::UShort to a Beagle::UShort, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return Reference to \p inLeftUShort, after the change.
 */
inline Beagle::UShort& operator+=(Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() += inRightUShort.getWrappedValue();
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an unsigned short to a Beagle::UShort, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return Reference to \p inLeftUShort, after the change.
 */
inline Beagle::UShort& operator+=(Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() += inRightUShort;
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::UShort by one (prefix form).
 *  \param inUShort Wrapper modified.
 *  \return Reference to \p inUShort, after the change.
 */
inline Beagle::UShort& operator--(Beagle::UShort& inUShort)
{
	Beagle_StackTraceBeginM();
	inUShort.getWrappedValue()--;
	return inUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decrements a Beagle::UShort by one (postfix form).
 *  \param inUShort Wrapper modified.
 *  \return A copy of \p inUShort taken before the change.
 */
inline Beagle::UShort operator--(Beagle::UShort& inUShort, int)
{
	Beagle_StackTraceBeginM();
	Beagle::UShort lUShort = inUShort;
	inUShort.getWrappedValue()--;
	return lUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::UShort from a Beagle::UShort.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the difference of the wrapped values.
 */
inline Beagle::UShort operator-(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() - inRightUShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an unsigned short from a Beagle::UShort.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the difference of the wrapped values.
 */
inline Beagle::UShort operator-(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() - inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Beagle::UShort from a Beagle::UShort, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return Reference to \p inLeftUShort, after the change.
 */
inline Beagle::UShort& operator-=(Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() -= inRightUShort.getWrappedValue();
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts an unsigned short from a Beagle::UShort, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return Reference to \p inLeftUShort, after the change.
 */
inline Beagle::UShort& operator-=(Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() -= inRightUShort;
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UShort by a Beagle::UShort.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the product of the wrapped values.
 */
inline Beagle::UShort operator*(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() * inRightUShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UShort by an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the product of the wrapped values.
 */
inline Beagle::UShort operator*(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() * inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UShort by a Beagle::UShort, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return Reference to \p inLeftUShort, after the change.
 */
inline Beagle::UShort& operator*=(Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() *= inRightUShort.getWrappedValue();
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Beagle::UShort by an unsigned short, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return Reference to \p inLeftUShort, after the change.
 */
inline Beagle::UShort& operator*=(Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() *= inRightUShort;
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UShort by a Beagle::UShort.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the quotient of the wrapped values. Integer division, truncated.
 */
inline Beagle::UShort operator/(const Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() / inRightUShort.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UShort by an unsigned short.
 *  \param inLeftUShort Left operand.
 *  \param inRightUShort Right operand.
 *  \return A new Beagle::UShort holding the quotient of the wrapped values. Integer division, truncated.
 */
inline Beagle::UShort operator/(const Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	return inLeftUShort.getWrappedValue() / inRightUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UShort by a Beagle::UShort, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return Reference to \p inLeftUShort, after the change.
 *
 *  Integer division, truncated.
 */
inline Beagle::UShort& operator/=(Beagle::UShort& inLeftUShort, const Beagle::UShort& inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() /= inRightUShort.getWrappedValue();
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Beagle::UShort by an unsigned short, in place.
 *  \param inLeftUShort Wrapper modified.
 *  \param inRightUShort Right operand.
 *  \return A copy of \p inLeftUShort after the change. Unlike the other compound
 *    assignments, this one returns a copy, not a reference.
 *
 *  Integer division, truncated.
 */
inline Beagle::UShort operator/=(Beagle::UShort& inLeftUShort, unsigned short inRightUShort)
{
	Beagle_StackTraceBeginM();
	inLeftUShort.getWrappedValue() /= inRightUShort;
	return inLeftUShort;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_UShort_hpp
