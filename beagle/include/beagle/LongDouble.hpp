/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 */

/*!
 *  \file    beagle/LongDouble.hpp
 *  \brief   Definition of the type LongDouble and related operators.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2002/06/12 16:48:00 $
 */

#ifndef Beagle_LongDouble_hpp
#define Beagle_LongDouble_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/StreamerT.hpp"


namespace Beagle {

//! Beagle wrapper of the atomic long double type.
typedef WrapperT< long double, BasicStreamerT<long double> >
        LongDouble;

}


/*!
 *  \brief Compare equality of a LongDouble with a long double.
 *  \param inLeftLongDouble Left value to compare.
 *  \param inRightLongDouble Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator==(const Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() == inRightLongDouble;
}


/*!
 *  \brief Compare inequality of a LongDouble with a long double.
 *  \param inLeftLongDouble Left value to compare.
 *  \param inRightLongDouble Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator!=(const Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() != inRightLongDouble;
}


/*!
 *  \brief Test if a LongDouble is < than a long double.
 *  \param inLeftLongDouble Left value to compare.
 *  \param inRightLongDouble Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator<(const Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() < inRightLongDouble;
}


/*!
 *  \brief Test if a LongDouble is <= than a long double.
 *  \param inLeftLongDouble Left value to compare.
 *  \param inRightLongDouble Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator<=(const Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() <= inRightLongDouble;
}


/*!
 *  \brief Test if a LongDouble is > than a long double.
 *  \param inLeftLongDouble Left value to compare.
 *  \param inRightLongDouble Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator>(const Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() > inRightLongDouble;
}


/*!
 *  \brief Test if a LongDouble is >= than a long double.
 *  \param inLeftLongDouble Left value to compare.
 *  \param inRightLongDouble Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator>=(const Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() >= inRightLongDouble;
}


/*!
 *  \brief Add two LongDouble.
 *  \param inLeftLongDouble Left value to add.
 *  \param inRightLongDouble Right value to add.
 *  \return Result of the addition.
 */
inline
Beagle::LongDouble operator+(const Beagle::LongDouble& inLeftLongDouble,
                             const Beagle::LongDouble& inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() + inRightLongDouble.getWrappedValue();
}


/*!
 *  \brief Add a LongDouble with a long double.
 *  \param inLeftLongDouble Left value to add.
 *  \param inRightLongDouble Right value to add.
 *  \return Result of the addition.
 */
inline
Beagle::LongDouble operator+(const Beagle::LongDouble& inLeftLongDouble,
                             long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() + inRightLongDouble;
}


/*!
 *  \brief Add a LongDouble to a LongDouble.
 *  \param inLeftLongDouble Left value to which the right one is added.
 *  \param inRightLongDouble Value to add.
 *  \return Result of the addition.
 */
inline
Beagle::LongDouble operator+=(Beagle::LongDouble& inLeftLongDouble,
                              const Beagle::LongDouble& inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() += inRightLongDouble.getWrappedValue();
  return inLeftLongDouble;
}


/*!
 *  \brief Add a long double to a LongDouble.
 *  \param inLeftLongDouble Left value to which the right one is added.
 *  \param inRightLongDouble Value to add.
 *  \return Result of the addition.
 */
inline
Beagle::LongDouble operator+=(Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() += inRightLongDouble;
  return inLeftLongDouble;
}


/*!
 *  \brief Subtract two LongDouble.
 *  \param inLeftLongDouble Left value to subtract.
 *  \param inRightLongDouble Right value to subtract.
 *  \return Result of the subtract.
 */
inline
Beagle::LongDouble operator-(const Beagle::LongDouble& inLeftLongDouble,
                             const Beagle::LongDouble& inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() - inRightLongDouble.getWrappedValue();
}


/*!
 *  \brief Subtract a long double from a LongDouble.
 *  \param inLeftLongDouble Left value to subtract.
 *  \param inRightLongDouble Right value to subtract.
 *  \return Result of the subtract.
 */
inline
Beagle::LongDouble operator-(const Beagle::LongDouble& inLeftLongDouble,
                             long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() - inRightLongDouble;
}


/*!
 *  \brief Subtract a LongDouble from a LongDouble.
 *  \param inLeftLongDouble Left value from which the right long double is subtracted.
 *  \param inRightLongDouble Value to subtract.
 *  \return Result of the subtraction.
 */
inline
Beagle::LongDouble operator-=(Beagle::LongDouble& inLeftLongDouble,
                              const Beagle::LongDouble& inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() -= inRightLongDouble.getWrappedValue();
  return inLeftLongDouble;
}


/*!
 *  \brief Subtract a long double from a LongDouble.
 *  \param inLeftLongDouble Left value from which the right long double is subtracted.
 *  \param inRightLongDouble Value to subtract.
 *  \return Result of the subtraction.
 */
inline
Beagle::LongDouble operator-=(Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() -= inRightLongDouble;
  return inLeftLongDouble;
}


/*!
 *  \brief Multiply two LongDouble.
 *  \param inLeftLongDouble Left value to multiply.
 *  \param inRightLongDouble Right value to multiply.
 *  \return Result of the multiply.
 */
inline
Beagle::LongDouble operator*(const Beagle::LongDouble& inLeftLongDouble,
                             const Beagle::LongDouble& inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() * inRightLongDouble.getWrappedValue();
}


/*!
 *  \brief Multiply a LongDouble with a long double.
 *  \param inLeftLongDouble Left value to multiply.
 *  \param inRightLongDouble Right value to multiply.
 *  \return Result of the multiply.
 */
inline
Beagle::LongDouble operator*(const Beagle::LongDouble& inLeftLongDouble,
                             long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() * inRightLongDouble;
}


/*!
 *  \brief Multiply a LongDouble with a LongDouble.
 *  \param inLeftLongDouble Left value to which the right long double is multiplied.
 *  \param inRightLongDouble Right value to multiply.
 *  \return Result of the multiplication.
 */
inline
Beagle::LongDouble operator*=(Beagle::LongDouble& inLeftLongDouble,
                              const Beagle::LongDouble& inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() *= inRightLongDouble.getWrappedValue();
  return inLeftLongDouble;
}


/*!
 *  \brief Multiply a LongDouble with a long double.
 *  \param inLeftLongDouble Left value from which the right long double is multiplied.
 *  \param inRightLongDouble Right value to multiply.
 *  \return Result of the multiplication.
 */
inline
Beagle::LongDouble operator*=(Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() *= inRightLongDouble;
  return inLeftLongDouble;
}


/*!
 *  \brief Divide two LongDouble.
 *  \param inLeftLongDouble Left value to divide.
 *  \param inRightLongDouble Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::LongDouble operator/(const Beagle::LongDouble& inLeftLongDouble,
                             const Beagle::LongDouble& inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() / inRightLongDouble.getWrappedValue();
}


/*!
 *  \brief Divide a LongDouble with a long double.
 *  \param inLeftLongDouble Left value to divide.
 *  \param inRightLongDouble Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::LongDouble operator/(const Beagle::LongDouble& inLeftLongDouble,
                             long double inRightLongDouble)
{
  return inLeftLongDouble.getWrappedValue() / inRightLongDouble;
}


/*!
 *  \brief Divide a LongDouble with a LongDouble.
 *  \param inLeftLongDouble Left value to which the right long double is divided.
 *  \param inRightLongDouble Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::LongDouble operator/=(Beagle::LongDouble& inLeftLongDouble,
                              const Beagle::LongDouble& inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() /= inRightLongDouble.getWrappedValue();
  return inLeftLongDouble;
}


/*!
 *  \brief Divide a LongDouble with a long double.
 *  \param inLeftLongDouble Left value from which the right long double is divided.
 *  \param inRightLongDouble Right value to divide.
 *  \return Result of the division.
 */
inline
Beagle::LongDouble operator/=(Beagle::LongDouble& inLeftLongDouble, long double inRightLongDouble)
{
  inLeftLongDouble.getWrappedValue() /= inRightLongDouble;
  return inLeftLongDouble;
}


#endif // Beagle_LongDouble_hpp



