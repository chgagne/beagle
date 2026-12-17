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
 *  \file   Beagle/Core/Bool.hpp
 *  \brief  Definition of type Bool and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares the typedefs Beagle::Bool and Beagle::BoolArray, and the comparison
 *  and logical operators between Bool and bool.
 */

#ifndef Beagle_Core_Bool_hpp
#define Beagle_Core_Bool_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"


namespace Beagle
{

/*!
 *  \brief A bool as a Beagle::Object (Beagle::WrapperT<bool>).
 *  \ingroup Adapt
 *
 *  Written as 1 or 0; read from 1, 0, true or false, an empty value reading as
 *  false (anything else throws Beagle::IOException).
 */
typedef WrapperT<bool>
	Bool;

/*!
 *  \brief An array of bool as a Beagle::Object (Beagle::ArrayT<bool>).
 *  \ingroup Adapt
 *
 *  Written as comma-separated 1 and 0, such as `1,0,1`.
 */
typedef ArrayT<bool>
	BoolArray;

}


/*!
 *  \brief     Tests whether two Bool are equal, with Beagle::WrapperT::isEqual.
 *  \param     inLeftBool  Left operand.
 *  \param     inRightBool Right operand.
 *  \return    True if both hold the same value.
 */
inline bool operator==(const Beagle::Bool& inLeftBool, const Beagle::Bool& inRightBool)
{
	Beagle_StackTraceBeginM();
	return inLeftBool.isEqual(inRightBool);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief     Tests whether two Bool differ, with Beagle::WrapperT::isEqual.
 *  \param     inLeftBool  Left operand.
 *  \param     inRightBool Right operand.
 *  \return    True if they hold different values.
 */
inline bool operator!=(const Beagle::Bool& inLeftBool, const Beagle::Bool& inRightBool)
{
	Beagle_StackTraceBeginM();
	return (inLeftBool.isEqual(inRightBool) == false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the logical negation of a Bool.
 *  \param   inBool Operand.
 *  \return  A new Bool holding the negated value.
 */
inline Beagle::Bool operator!(const Beagle::Bool& inBool)
{
	Beagle_StackTraceBeginM();
	return !(inBool.getWrappedValue());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether a Bool holds a given bool value.
 *  \param   inLeftBool Left operand.
 *  \param   inRightBool Right operand.
 *  \return  True if the wrapped value equals \p inRightBool.
 */
inline bool operator==(const Beagle::Bool& inLeftBool, bool inRightBool)
{
	Beagle_StackTraceBeginM();
	return inLeftBool.getWrappedValue() == inRightBool;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Tests whether a Bool differs from a given bool value.
 *  \param   inLeftBool Left operand.
 *  \param   inRightBool Right operand.
 *  \return  True if the wrapped value differs from \p inRightBool.
 */
inline bool operator!=(const Beagle::Bool& inLeftBool, bool inRightBool)
{
	Beagle_StackTraceBeginM();
	return inLeftBool.getWrappedValue() != inRightBool;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the logical AND of two Bool.
 *  \param   inLeftBool Left operand.
 *  \param   inRightBool Right operand.
 *  \return  A new Bool holding the result.
 *
 *  As for every overloaded `&&`, both operands are evaluated: there is no
 *  short-circuit.
 */
inline Beagle::Bool operator&&(const Beagle::Bool& inLeftBool,
                               const Beagle::Bool& inRightBool)
{
	Beagle_StackTraceBeginM();
	return inLeftBool.getWrappedValue() && inRightBool.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the logical AND of a Bool and a bool; both operands are evaluated.
 *  \param   inLeftBool Left operand.
 *  \param   inRightBool Right operand.
 *  \return  A new Bool holding the result.
 */
inline Beagle::Bool operator&&(const Beagle::Bool& inLeftBool, bool inRightBool)
{
	Beagle_StackTraceBeginM();
	return inLeftBool.getWrappedValue() && inRightBool;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the logical OR of two Bool.
 *  \param   inLeftBool Left operand.
 *  \param   inRightBool Right operand.
 *  \return  A new Bool holding the result.
 *
 *  As for every overloaded `||`, both operands are evaluated: there is no
 *  short-circuit.
 */
inline Beagle::Bool operator||(const Beagle::Bool& inLeftBool,
                               const Beagle::Bool& inRightBool)
{
	Beagle_StackTraceBeginM();
	return inLeftBool.getWrappedValue() || inRightBool.getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Returns the logical OR of a Bool and a bool; both operands are evaluated.
 *  \param   inLeftBool Left operand.
 *  \param   inRightBool Right operand.
 *  \return  A new Bool holding the result.
 */
inline Beagle::Bool operator||(const Beagle::Bool& inLeftBool, bool inRightBool)
{
	Beagle_StackTraceBeginM();
	return inLeftBool.getWrappedValue() || inRightBool;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Bool_hpp
