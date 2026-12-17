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
 *  \file   Beagle/Core/Double.hpp
 *  \brief  Definition of the type Double and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Double and Beagle::DoubleArray, the Object wrappers of
 *  \c double and of a vector of doubles, with the comparison and arithmetic
 *  operators between them and plain doubles.
 */

#ifndef Beagle_Core_Double_hpp
#define Beagle_Core_Double_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief Object wrapper of a \c double, used among others for register values.
 *  \ingroup Adapt
 *
 *  A Beagle::WrapperT<double>: it can be held by a handle, stored in the
 *  register and read and written as XML text. Comparisons use the wrapped value
 *  (isLess() is \c <, isEqual() is \c ==). It is written with 17 significant
 *  digits, so that a milestone gives back the same value; reading is strict
 *  (one number and blanks only), and the empty string reads as 0. A non-finite
 *  value is written as `inf`, `-inf` or `nan`, text that read() refuses.
 */
typedef WrapperT<double>
	Double;

/*!
 *  \brief Object holding a std::vector of \c double, used for array-valued
 *    register entries.
 *  \ingroup Adapt
 *
 *  A Beagle::ArrayT<double>: its XML text is the values separated by commas,
 *  each written with 17 significant digits and read strictly, as for
 *  Beagle::Double. On reading, any single non-numeric character (such as `/`
 *  on the command line) or blanks separate the values.
 */
typedef ArrayT<double>
	DoubleArray;

/*!
 *  \brief Returns the absolute value of a Beagle::Double.
 *  \param inValue Value whose absolute value is taken.
 *  \return A new Double holding \c std::fabs of the wrapped value.
 *  \ingroup Adapt
 */
template <>
inline Double absolute(const Double& inValue)
{
	Beagle_StackTraceBeginM();
	return Double(std::fabs(inValue.getWrappedValue()));
	Beagle_StackTraceEndM();
}

}


/*!
 *  \brief  Tests whether a Double is less than another Double.
 *  \param  inLeftDouble  Left operand.
 *  \param  inRightDouble Right operand.
 *  \return True if the left value is less than the right one.
 *
 *  Uses Beagle::Double::isLess(), that is the built-in comparison of the
 *  wrapped values.
 */
inline bool operator<(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.isLess(inRightDouble);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Tests whether a Double is less than or equal to another Double.
 *  \param  inLeftDouble  Left operand.
 *  \param  inRightDouble Right operand.
 *  \return True if the left value is less than or equal to the right one.
 *
 *  Uses Beagle::Double::isLess() or isEqual(), that is the built-in comparison of the
 *  wrapped values.
 */
inline bool operator<=(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return (inLeftDouble.isLess(inRightDouble) || inLeftDouble.isEqual(inRightDouble));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Tests whether a Double is greater than another Double.
 *  \param  inLeftDouble  Left operand.
 *  \param  inRightDouble Right operand.
 *  \return True if the left value is greater than the right one.
 *
 *  Uses Beagle::Double::isLess() with the operands swapped, that is the built-in comparison of the
 *  wrapped values.
 */
inline bool operator>(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inRightDouble.isLess(inLeftDouble);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Tests whether a Double is greater than or equal to another Double.
 *  \param  inLeftDouble  Left operand.
 *  \param  inRightDouble Right operand.
 *  \return True if the left value is greater than or equal to the right one.
 *
 *  Uses Beagle::Double::isLess() with the operands swapped, or isEqual(), that is the built-in comparison of the
 *  wrapped values.
 */
inline bool operator>=(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return (inRightDouble.isLess(inLeftDouble) || inLeftDouble.isEqual(inRightDouble));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Tests whether a Double is equal to another Double.
 *  \param  inLeftDouble  Left operand.
 *  \param  inRightDouble Right operand.
 *  \return True if the left value is equal to the right one.
 *
 *  Uses Beagle::Double::isEqual(), that is the built-in comparison of the
 *  wrapped values.
 */
inline bool operator==(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.isEqual(inRightDouble);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Tests whether a Double is not equal to another Double.
 *  \param  inLeftDouble  Left operand.
 *  \param  inRightDouble Right operand.
 *  \return True if the left value is not equal to the right one.
 *
 *  Uses the negation of Beagle::Double::isEqual(), that is the built-in
 *  comparison of the wrapped values.
 */
inline bool operator!=(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return (inLeftDouble.isEqual(inRightDouble) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Double is equal to a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return True if the wrapped value is equal to \p inRightDouble.
 */
inline bool operator==(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() == inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Double is not equal to a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return True if the wrapped value is not equal to \p inRightDouble.
 */
inline bool operator!=(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() != inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Double is less than a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return True if the wrapped value is less than \p inRightDouble.
 */
inline bool operator<(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() < inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Double is less than or equal to a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return True if the wrapped value is less than or equal to \p inRightDouble.
 */
inline bool operator<=(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() <= inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Double is greater than a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return True if the wrapped value is greater than \p inRightDouble.
 */
inline bool operator>(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() > inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether a Double is greater than or equal to a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return True if the wrapped value is greater than or equal to \p inRightDouble.
 */
inline bool operator>=(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() >= inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a Double to a Double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the sum of the values.
 */
inline Beagle::Double operator+(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() + inRightDouble.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a plain double to a Double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the sum of the values.
 */
inline Beagle::Double operator+(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() + inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a Double to a Double, in place.
 *  \param inLeftDouble Double modified, receives the sum.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator+=(Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() += inRightDouble.getWrappedValue();
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a plain double to a Double, in place.
 *  \param inLeftDouble Double modified, receives the sum.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator+=(Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() += inRightDouble;
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Double from a Double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the difference of the values.
 */
inline Beagle::Double operator-(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() - inRightDouble.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a plain double from a Double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the difference of the values.
 */
inline Beagle::Double operator-(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() - inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a Double from a Double, in place.
 *  \param inLeftDouble Double modified, receives the difference.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator-=(Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() -= inRightDouble.getWrappedValue();
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Subtracts a plain double from a Double, in place.
 *  \param inLeftDouble Double modified, receives the difference.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator-=(Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() -= inRightDouble;
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Double by a Double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the product of the values.
 */
inline Beagle::Double operator*(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() * inRightDouble.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Double by a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the product of the values.
 */
inline Beagle::Double operator*(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() * inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Double by a Double, in place.
 *  \param inLeftDouble Double modified, receives the product.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator*=(Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() *= inRightDouble.getWrappedValue();
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Multiplies a Double by a plain double, in place.
 *  \param inLeftDouble Double modified, receives the product.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator*=(Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() *= inRightDouble;
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Double by a Double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the quotient of the values.
 */
inline Beagle::Double operator/(const Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() / inRightDouble.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Double by a plain double.
 *  \param inLeftDouble Left operand.
 *  \param inRightDouble Right operand.
 *  \return A new Double holding the quotient of the values.
 */
inline Beagle::Double operator/(const Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	return inLeftDouble.getWrappedValue() / inRightDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Double by a Double, in place.
 *  \param inLeftDouble Double modified, receives the quotient.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator/=(Beagle::Double& inLeftDouble, const Beagle::Double& inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() /= inRightDouble.getWrappedValue();
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Divides a Double by a plain double, in place.
 *  \param inLeftDouble Double modified, receives the quotient.
 *  \param inRightDouble Right operand.
 *  \return A copy of \p inLeftDouble after the operation (returned by value,
 *    not by reference).
 */
inline Beagle::Double operator/=(Beagle::Double& inLeftDouble, double inRightDouble)
{
	Beagle_StackTraceBeginM();
	inLeftDouble.getWrappedValue() /= inRightDouble;
	return inLeftDouble;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Double_hpp
