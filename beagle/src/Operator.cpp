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
 */

/*!
 *  \file   beagle/src/Operator.cpp
 *  \brief  Source code of class Operator.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.9 $
 *  $Date: 2003/03/19 21:21:54 $
 */

#include <string>

#include "beagle/Operator.hpp"
#include "beagle/Deme.hpp"
#include "beagle/Context.hpp"
#include "beagle/System.hpp"
#include "beagle/IOException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new operator.
 *  \param inName Name of the operator.
 */
Operator::Operator(std::string inName) :
  mName(inName)
{ }


/*!
 *  \brief Read an operator from an input stream.
 *  \param ioIS Input stream from which the operator is read.
 *  \throw IOException If a reading error occurs.
 */
void Operator::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Operator");
  std::string lReadName;
  bool lNamePresent = ioIS.extractAttribute("name", lReadName);
  if(lNamePresent == false)
    throw Beagle_IOExceptionM(ioIS,"Attribute name of the operator not present!");
  if(lReadName != mName) {
    std::string lMessage = "Name of the operator read (\"";
    lMessage += lReadName;
    lMessage += "\") is different from the operator one (\"";
    lMessage += mName;
    lMessage += "\").";
    throw Beagle_IOExceptionM(ioIS,lMessage);
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Write an operator into an output stream.
 *  \param ioOS Output stream in which the operator is written.
 *  \throw IOException If a writing error occurs.
 */
void Operator::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Operator");
  ioOS.insertAttribute("name", mName);
  ioOS.insertEndTag();
}

