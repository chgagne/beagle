/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/Short.hpp
 *  \brief  Definition of the type Short and related operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:48 $
 */

#ifndef Beagle_Short_hpp
#define Beagle_Short_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/WrapperT.hpp"


namespace Beagle {

/*!
 *  \brief Beagle wrapper of the atomic short type.
 *  \ingroup Adapt
 */
typedef WrapperT< short >
        Short;

}


/*!
 *  \brief  Test whether an short is less than another.
 *  \param  inLeftShort  Left short compared.
 *  \param  inRightShort Right short compared.
 *  \return True if left short is less than the right one, false if not.
 *  \par Note:
 *    The operator is defined relatively to the function isLess of Beagle::Short.
 */
inline bool operator<(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return inLeftShort.isLess(inRightShort);
}


/*!
 *  \brief  Test whether an short is less than, or equal to another.
 *  \param  inLeftShort  Left short compared.
 *  \param  inRightShort Right short compared.
 *  \return True if left short is less than, or equal to the right one, false if not.
 *  \par Note:
 *    The operator is defined relatively to the functions isLess and isEqual of Beagle::Short.
 */
inline bool operator<=(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return ( inLeftShort.isLess(inRightShort) || inLeftShort.isEqual(inRightShort) );
}


/*!
 *  \brief  Test whether an short is more than another.
 *  \param  inLeftShort  Left short compared.
 *  \param  inRightShort Right short compared.
 *  \return True if left short is more than the right one, false if not.
 *  \par Note:
 *    The operator is defined relatively to the function isLess of Beagle::Short.
 */
inline bool operator>(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return inRightShort.isLess(inLeftShort);
}


/*!
 *  \brief  Test whether an short is more than, or equal to another.
 *  \param  inLeftShort  Left short compared.
 *  \param  inRightShort Right short compared.
 *  \return True if left short is more than, or equal to the right one, false if not.
 *  \par Note:
 *    The operator is defined relatively to the functions isLess and isEqual of Beagle::Short.
 */
inline bool operator>=(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return ( inRightShort.isLess(inLeftShort) || inLeftShort.isEqual(inRightShort) );
}


/*!
 *  \brief  Test whether an short is equal to another.
 *  \param  inLeftShort  Left short compared.
 *  \param  inRightShort Right short compared.
 *  \return True if left short is equal to the right one, false if not.
 *  \par Note:
 *    The operator is defined relatively to the function isEqual of Beagle::Short.
 */
inline bool operator==(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return inLeftShort.isEqual(inRightShort);
}


/*!
 *  \brief  Test whether an short is not equal to another.
 *  \param  inLeftShort  Left short compared.
 *  \param  inRightShort Right short compared.
 *  \return True if left short is not equal to the right one, false if it is.
 *  \par Note:
 *    The operator is defined relatively to the function isEqual of Beagle::Short.
 */
inline bool operator!=(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return ( inLeftShort.isEqual(inRightShort) == false);
}


/*!
 *  \brief Compare equality of a Short with a short.
 *  \param inLeftShort Left value to compare.
 *  \param inRightShort Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator==(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() == inRightShort;
}


/*!
 *  \brief Compare inequality of a Short with a short.
 *  \param inLeftShort Left value to compare.
 *  \param inRightShort Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator!=(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() != inRightShort;
}


/*!
 *  \brief Test if a Short is < than a short.
 *  \param inLeftShort Left value to compare.
 *  \param inRightShort Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator<(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() < inRightShort;
}


/*!
 *  \brief Test if a Short is <= than a short.
 *  \param inLeftShort Left value to compare.
 *  \param inRightShort Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator<=(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() <= inRightShort;
}


/*!
 *  \brief Test if a Short is > than a short.
 *  \param inLeftShort Left value to compare.
 *  \param inRightShort Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator>(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() > inRightShort;
}


/*!
 *  \brief Test if a Short is >= than a short.
 *  \param inLeftShort Left value to compare.
 *  \param inRightShort Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator>=(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() >= inRightShort;
}


/*!
 *  \brief Increment a Short (prefix version).
 *  \param inShort Short to increment.
 *  \return Short incremented.
 */
inline
Beagle::Short& operator++(Beagle::Short& inShort)
{
  inShort.getWrappedValue()++;
  return inShort;
}


/*!
 *  \brief Increment a Short (postfix version).
 *  \param inShort Short to increment.
 *  \return Short before being incremented.
 */
inline
Beagle::Short operator++(Beagle::Short& inShort, int)
{
  Beagle::Short lShort = inShort;
  inShort.getWrappedValue()++;
  return lShort;
}


/*!
 *  \brief Add two Short.
 *  \param inLeftShort Left value to add.
 *  \param inRightShort Right value to add.
 *  \return Result of the addition.
 */
inline
Beagle::Short operator+(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return inLeftShort.getWrappedValue() + inRightShort.getWrappedValue();
}


/*!
 *  \brief Add a Short with a short.
 *  \param inLeftShort Left value to add.
 *  \param inRightShort Right value to add.
 *  \return Result of the addition.
 */
inline
Beagle::Short operator+(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() + inRightShort;
}


/*!
 *  \brief Add a Short to a Short.
 *  \param inLeftShort Left value to which the right one is added.
 *  \param inRightShort Value to add.
 *  \return Result of the addition.
 */
inline
Beagle::Short& operator+=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  inLeftShort.getWrappedValue() += inRightShort.getWrappedValue();
  return inLeftShort;
}


/*!
 *  \brief Add a short to a Short.
 *  \param inLeftShort Left value to which the right one is added.
 *  \param inRightShort Value to add.
 *  \return Result of the addition.
 */
inline
Beagle::Short& operator+=(Beagle::Short& inLeftShort, short inRightShort)
{
  inLeftShort.getWrappedValue() += inRightShort;
  return inLeftShort;
}


/*!
 *  \brief Decrement a Short (prefix version).
 *  \param inShort Short to decrement.
 *  \return Short decremented.
 */
inline
Beagle::Short& operator--(Beagle::Short& inShort)
{
  inShort.getWrappedValue()--;
  return inShort;
}


/*!
 *  \brief Decrement a Short (postfix version).
 *  \param inShort Short to decrement.
 *  \return Short before being decremented.
 */
inline
Beagle::Short operator--(Beagle::Short& inShort, int)
{
  Beagle::Short lShort = inShort;
  inShort.getWrappedValue()--;
  return lShort;
}



/*!
 *  \brief Subtract two Short.
 *  \param inLeftShort Left value to subtract.
 *  \param inRightShort Right value to subtract.
 *  \return Result of the subtract.
 */
inline
Beagle::Short operator-(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return inLeftShort.getWrappedValue() - inRightShort.getWrappedValue();
}


/*!
 *  \brief Subtract a short from a Short.
 *  \param inLeftShort Left value to subtract.
 *  \param inRightShort Right value to subtract.
 *  \return Result of the subtract.
 */
inline
Beagle::Short operator-(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() - inRightShort;
}


/*!
 *  \brief Subtract a Short from a Short.
 *  \param inLeftShort Left value from which the right short is subtracted.
 *  \param inRightShort Value to subtract.
 *  \return Result of the subtraction.
 */
inline
Beagle::Short& operator-=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  inLeftShort.getWrappedValue() -= inRightShort.getWrappedValue();
  return inLeftShort;
}


/*!
 *  \brief Subtract a short from a Short.
 *  \param inLeftShort Left value from which the right short is subtracted.
 *  \param inRightShort Value to subtract.
 *  \return Result of the subtraction.
 */
inline
Beagle::Short& operator-=(Beagle::Short& inLeftShort, short inRightShort)
{
  inLeftShort.getWrappedValue() -= inRightShort;
  return inLeftShort;
}


/*!
 *  \brief Multiply two Short.
 *  \param inLeftShort Left value to multiply.
 *  \param inRightShort Right value to multiply.
 *  \return Result of the multiply.
 */
inline
Beagle::Short operator*(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return inLeftShort.getWrappedValue() * inRightShort.getWrappedValue();
}


/*!
 *  \brief Multiply a Short with a short.
 *  \param inLeftShort Left value to multiply.
 *  \param inRightShort Right value to multiply.
 *  \return Result of the multiply.
 */
inline
Beagle::Short operator*(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() * inRightShort;
}


/*!
 *  \brief Multiply a Short with a Short.
 *  \param inLeftShort Left value to which the right short is multiplied.
 *  \param inRightShort Right value to multiply.
 *  \return Result of the multiplication.
 */
inline
Beagle::Short& operator*=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  inLeftShort.getWrappedValue() *= inRightShort.getWrappedValue();
  return inLeftShort;
}


/*!
 *  \brief Multiply a Short with a short.
 *  \param inLeftShort Left value from which the right short is multiplied.
 *  \param inRightShort Right value to multiply.
 *  \return Result of the multiplication.
 */
inline
Beagle::Short& operator*=(Beagle::Short& inLeftShort, short inRightShort)
{
  inLeftShort.getWrappedValue() *= inRightShort;
  return inLeftShort;
}


/*!
 *  \brief Divide two Short.
 *  \param inLeftShort Left value to divide.
 *  \param inRightShort Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::Short operator/(const Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  return inLeftShort.getWrappedValue() / inRightShort.getWrappedValue();
}


/*!
 *  \brief Divide a Short with a short.
 *  \param inLeftShort Left value to divide.
 *  \param inRightShort Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::Short operator/(const Beagle::Short& inLeftShort, short inRightShort)
{
  return inLeftShort.getWrappedValue() / inRightShort;
}


/*!
 *  \brief Divide a Short with a Short.
 *  \param inLeftShort Left value to which the right short is divided.
 *  \param inRightShort Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::Short& operator/=(Beagle::Short& inLeftShort, const Beagle::Short& inRightShort)
{
  inLeftShort.getWrappedValue() /= inRightShort.getWrappedValue();
  return inLeftShort;
}


/*!
 *  \brief Divide a Short with a short.
 *  \param inLeftShort Left value from which the right short is divided.
 *  \param inRightShort Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::Short operator/=(Beagle::Short& inLeftShort, short inRightShort)
{
  inLeftShort.getWrappedValue() /= inRightShort;
  return inLeftShort;
}


#endif // Beagle_Short_hpp



