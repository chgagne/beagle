/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/ExecutionException.cpp
 *  \brief  Implementation of class GP::ExecutionException.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an execution exception.
 *  \param inMessage Message describing the exception.
 */
GP::ExecutionException::ExecutionException(std::string inMessage) :
	Exception(inMessage)
{ }


/*!
 *  \brief  Returns the name of the exception class.
 *  \return "Beagle::GP::ExecutionException".
 */
const char* GP::ExecutionException::getExceptionName() const throw()
{
	return "Beagle::GP::ExecutionException";
}
