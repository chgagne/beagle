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
 *  \file    beagle/String.hpp
 *  \brief   Definition of the type String and related operators.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2002/06/12 16:48:03 $
 */

#ifndef Beagle_String_hpp
#define Beagle_String_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/StreamerT.hpp"


namespace Beagle {

//! Beagle wrapper of the STL std::string type.
typedef WrapperT< std::string, BasicStreamerT<std::string> >
        String;

}


/*!
 *  \brief Compare equality of a String with a std::string.
 *  \param inLeftString Left value to compare.
 *  \param inRightString Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator==(const Beagle::String& inLeftString, std::string inRightString)
{
  return inLeftString.getWrappedValue() == inRightString;
}


/*!
 *  \brief Compare inequality of a String with a std::string.
 *  \param inLeftString Left value to compare.
 *  \param inRightString Right value to compare.
 *  \return Result of the comparison.
 */
inline
bool operator!=(const Beagle::String& inLeftString, std::string inRightString)
{
  return inLeftString.getWrappedValue() != inRightString;
}


/*!
 *  \brief Add two String.
 *  \param inLeftString Left value to add.
 *  \param inRightString Right value to add.
 *  \return Result of the addition.
 */
inline
Beagle::String operator+(const Beagle::String& inLeftString, const Beagle::String& inRightString)
{
  return inLeftString.getWrappedValue() + inRightString.getWrappedValue();
}


/*!
 *  \brief Add a String with a std::string.
 *  \param inLeftString Left value to add.
 *  \param inRightString Right value to add.
 *  \return Result of the addition.
 */
inline
Beagle::String operator+(const Beagle::String& inLeftString, std::string inRightString)
{
  return inLeftString.getWrappedValue() + inRightString;
}


/*!
 *  \brief Add a String to a String.
 *  \param inLeftString Left value to which the right one is added.
 *  \param inRightString Value to add.
 *  \return Result of the addition.
 */
inline
Beagle::String& operator+=(Beagle::String& inLeftString, const Beagle::String& inRightString)
{
  inLeftString.getWrappedValue() += inRightString.getWrappedValue();
  return inLeftString;
}


/*!
 *  \brief Add a std::string to a String.
 *  \param inLeftString Left value to which the right one is added.
 *  \param inRightString Value to add.
 *  \return Result of the addition.
 */
inline
Beagle::String& operator+=(Beagle::String& inLeftString, std::string inRightString)
{
  inLeftString.getWrappedValue() += inRightString;
  return inLeftString;
}


#endif // Beagle_String_hpp



