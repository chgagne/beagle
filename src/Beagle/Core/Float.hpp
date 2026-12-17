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
 *  \file   Beagle/Core/Float.hpp
 *  \brief  Definition of the types Float and FloatArray, and their operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Float and Beagle::FloatArray, the Beagle::Object adapters of
 *  \c float, the specialization of Beagle::absolute() for Float, and the
 *  comparison and arithmetic operators between a Float and a Float or a \c float.
 */

#ifndef Beagle_Core_Float_hpp
#define Beagle_Core_Float_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Single-precision floating-point value as a Beagle::Object: Beagle::WrapperT of \c float.
 *  \ingroup Adapt
 *
 *  The value is reached with getWrappedValue(). It is written to XML as text with
 *  \c std::numeric_limits<float>::max_digits10 (9) significant digits, so that it
 *  reads back to the same value. Most of the library uses Beagle::Double.
 */
typedef WrapperT<float>
	Float;

/*!
 *  \brief Array of \c float as a Beagle::Object: Beagle::ArrayT of \c float, a \c std::vector<float>.
 *  \ingroup Adapt
 *
 *  Written as the values separated by commas, each with 9 significant digits;
 *  see Beagle::ArrayT for the accepted separators when reading.
 */
typedef ArrayT<float>
	FloatArray;

/*!
 *  \brief Returns the absolute value of a Beagle::Float.
 *  \param inValue Value whose absolute value is computed.
 *  \return New Float holding \c std::fabs of the wrapped value.
 *  \ingroup Adapt
 *
 *  Specialization of the template Beagle::absolute() of \c Beagle/macros.hpp.
 */
template <>
inline Float absolute(const Float& inValue)
{
	Beagle_StackTraceBeginM();
	return Float(std::fabs(inValue.getWrappedValue()));
	Beagle_StackTraceEndM();
}

}


/*!
 *  \brief Tests whether a Float is less than another.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the left value is less than the right one.
 *
 *  Computed as `inLeftFloat.isLess(inRightFloat)`:
 *  the wrapped values are compared by \c < and \c == (Beagle::WrapperT::isLess() and Beagle::WrapperT::isEqual()).
 */
inline bool operator<(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.isLess(inRightFloat);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float is less than or equal to another.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the left value is less than or equal to the right one.
 *
 *  Computed as `inLeftFloat.isLess(inRightFloat) || inLeftFloat.isEqual(inRightFloat)`:
 *  the wrapped values are compared by \c < and \c == (Beagle::WrapperT::isLess() and Beagle::WrapperT::isEqual()).
 */
inline bool operator<=(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return (inLeftFloat.isLess(inRightFloat) || inLeftFloat.isEqual(inRightFloat));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float is greater than another.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the left value is greater than the right one.
 *
 *  Computed as `inRightFloat.isLess(inLeftFloat)`:
 *  the wrapped values are compared by \c < and \c == (Beagle::WrapperT::isLess() and Beagle::WrapperT::isEqual()).
 */
inline bool operator>(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inRightFloat.isLess(inLeftFloat);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float is greater than or equal to another.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the left value is greater than or equal to the right one.
 *
 *  Computed as `inRightFloat.isLess(inLeftFloat) || inLeftFloat.isEqual(inRightFloat)`:
 *  the wrapped values are compared by \c < and \c == (Beagle::WrapperT::isLess() and Beagle::WrapperT::isEqual()).
 */
inline bool operator>=(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return (inRightFloat.isLess(inLeftFloat) || inLeftFloat.isEqual(inRightFloat));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two Float values are equal.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the two values are equal.
 *
 *  Computed as `inLeftFloat.isEqual(inRightFloat)`:
 *  the wrapped values are compared by \c < and \c == (Beagle::WrapperT::isLess() and Beagle::WrapperT::isEqual()).
 */
inline bool operator==(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.isEqual(inRightFloat);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two Float values differ.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the two values are not equal (also when either is NaN).
 *
 *  Computed as `!inLeftFloat.isEqual(inRightFloat)`:
 *  the wrapped values are compared by \c < and \c == (Beagle::WrapperT::isLess() and Beagle::WrapperT::isEqual()).
 */
inline bool operator!=(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return (inLeftFloat.isEqual(inRightFloat) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float equals a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the wrapped value of \p inLeftFloat is equal to \p inRightFloat.
 */
inline bool operator==(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() == inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float differs from a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the wrapped value of \p inLeftFloat is not equal to \p inRightFloat.
 */
inline bool operator!=(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() != inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float is less than a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the wrapped value of \p inLeftFloat is less than \p inRightFloat.
 */
inline bool operator<(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() < inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float is less than or equal to a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the wrapped value of \p inLeftFloat is less than or equal to \p inRightFloat.
 */
inline bool operator<=(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() <= inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float is greater than a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the wrapped value of \p inLeftFloat is greater than \p inRightFloat.
 */
inline bool operator>(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() > inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Float is greater than or equal to a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return True if the wrapped value of \p inLeftFloat is greater than or equal to \p inRightFloat.
 */
inline bool operator>=(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() >= inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two Float values.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the sum of the wrapped values (\p inLeftFloat + \p inRightFloat).
 */
inline Beagle::Float operator+(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() + inRightFloat.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a \c float to a Float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the sum \p inLeftFloat + \p inRightFloat.
 */
inline Beagle::Float operator+(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() + inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds two Float values in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat + \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator+=(Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() += inRightFloat.getWrappedValue();
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a \c float to a Float in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat + \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator+=(Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() += inRightFloat;
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Float from a Float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the difference of the wrapped values (\p inLeftFloat - \p inRightFloat).
 */
inline Beagle::Float operator-(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() - inRightFloat.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a \c float from a Float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the difference \p inLeftFloat - \p inRightFloat.
 */
inline Beagle::Float operator-(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() - inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Float from a Float in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat - \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator-=(Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() -= inRightFloat.getWrappedValue();
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a \c float from a Float in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat - \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator-=(Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() -= inRightFloat;
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies two Float values.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the product of the wrapped values (\p inLeftFloat * \p inRightFloat).
 */
inline Beagle::Float operator*(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() * inRightFloat.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Float by a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the product \p inLeftFloat * \p inRightFloat.
 */
inline Beagle::Float operator*(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() * inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies two Float values in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat * \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator*=(Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() *= inRightFloat.getWrappedValue();
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Float by a \c float in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat * \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator*=(Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() *= inRightFloat;
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Float by a Float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the quotient of the wrapped values (\p inLeftFloat / \p inRightFloat).
 */
inline Beagle::Float operator/(const Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() / inRightFloat.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Float by a \c float.
 *  \param inLeftFloat Left operand.
 *  \param inRightFloat Right operand.
 *  \return New Float holding the quotient \p inLeftFloat / \p inRightFloat.
 */
inline Beagle::Float operator/(const Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	return inLeftFloat.getWrappedValue() / inRightFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Float by a Float in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat / \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator/=(Beagle::Float& inLeftFloat, const Beagle::Float& inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() /= inRightFloat.getWrappedValue();
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Float by a \c float in place.
 *  \param inLeftFloat Value modified: its wrapped value becomes \p inLeftFloat / \p inRightFloat.
 *  \param inRightFloat Right operand.
 *  \return A copy of \p inLeftFloat after the operation (not a reference to it).
 */
inline Beagle::Float operator/=(Beagle::Float& inLeftFloat, float inRightFloat)
{
	Beagle_StackTraceBeginM();
	inLeftFloat.getWrappedValue() /= inRightFloat;
	return inLeftFloat;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Float_hpp
