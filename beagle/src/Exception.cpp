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
 *  \file    Exception.cpp
 *  \brief   Implementation of class Exception.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 20, 2001
 *
 *  $Id: Exception.cpp,v 1.4 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include "beagle/Exception.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a Beagle::Exception with the message given.
 *  \param inMessage Message describing the exception.
 */
Exception::Exception(std::string inMessage) :
  mMessage(inMessage)
{ }


/*!
 *  \brief Explain the exception throwed in the stream given.
 *  \param ioES Output C++ stream where the explanation about the exception is inserted.
 */
void Exception::explain(std::ostream& ioES) throw()
{
  std::string lMessage(mMessage);
  wrapString(lMessage);
  ioES << "\"" << lMessage << "\"" << std::endl << std::flush;
}


/*!
 *  \brief Terminate execution of actual program by displaying exception message et aborting.
 *  \param inES C++ output stream to display the error.
 */
void Exception::terminate(std::ostream& ioES) throw()
{
  ioES << getExceptionName() << ":" << std::endl << std::flush;
  explain(ioES);
  ioES << std::endl << std::flush;
  std::terminate();
}

/*!
 *  \brief  Return a copy of the error message.
 *  \return Error message.
 */
const char* Exception::what() const throw()
{
  return mMessage.c_str();
}


