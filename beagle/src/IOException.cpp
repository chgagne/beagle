/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    IOException.cpp
 *  \brief   Implementation of class IOException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 03, 2001
 *
 *  $Id: IOException.cpp,v 1.4 2002/02/27 22:24:53 cgagne Exp cgagne $
 */

#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Construct the IOException using given values.
 *  \param inInputStream Reference to the input stream related to the exception.
 *  \param inMessage     Message explaining the exception.
 *  \param inFileName    Name of the file where the error state had been detected.
 *  \param inLineNumber  Line number in the filename.
 */
IOException::IOException(const InputStream& inInputStream,
                         std::string  inMessage,
                         std::string  inFileName,
                         unsigned int inLineNumber) :
  ObjectException(inInputStream,inMessage,inFileName,inLineNumber)
{ }


/*!
 *  \brief Construct the IOException using given values.
 *  \param inOutputStream Reference to the output stream related to the exception.
 *  \param inMessage      Message explaining the exception.
 *  \param inFileName     Name of the file where the error state had been detected.
 *  \param inLineNumber   Line number in the filename.
 */
IOException::IOException(const OutputStream& inOutputStream,
                         std::string  inMessage,
                         std::string  inFileName,
                         unsigned int inLineNumber) :
  ObjectException(inOutputStream,inMessage,inFileName,inLineNumber)
{ }


/*!
 *  \brief Explain the exception throwed in the stream given.
 *  \param ioES Output C++ stream where the explanation about the exception is inserted.
 */
void IOException::explain(std::ostream& ioES) throw()
{
  TargetedException::explain(ioES);
  ioES << "Beagle Stream RTTI name: " << getObjectTypeName() << std::endl;
  ioES << "Beagle Stream reference counter value: " << getObjectRefCounter() << std::endl;
  ioES << "Serialized Stream State: " << std::endl << getSerializedObject() << std::endl << std::flush;
}


/*!
 *  \brief  Get the name of the exception.
 *  \return Name of the exception.
 */
const char* IOException::getExceptionName() const throw()
{
  return "Beagle::IOException";
}

