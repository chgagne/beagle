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
 *  \file   Beagle/GP/MaxNodesExecutionException.cpp
 *  \brief  Implementation of class GP::MaxNodesExecutionException.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the exception with the count and the limit.
 *  \param inMessage Message describing the exception.
 *  \param inNodesExecuted Number of nodes executed when the limit was exceeded.
 *  \param inMaxNodesAllowed Maximum number of executed nodes allowed.
 */
GP::MaxNodesExecutionException::MaxNodesExecutionException(std::string  inMessage,
                                                           unsigned int inNodesExecuted,
                                                           unsigned int inMaxNodesAllowed) :
	GP::ResourcesExceededExecutionException(inMessage),
	mNodesExecuted(inNodesExecuted),
	mMaxNodesAllowed(inMaxNodesAllowed)
{ }


/*!
 *  \brief  Returns the name of the exception class.
 *  \return "Beagle::GP::MaxNodesExecutionException".
 */
const char* GP::MaxNodesExecutionException::getExceptionName() const throw()
{
	return "Beagle::GP::MaxNodesExecutionException";
}
