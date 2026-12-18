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
 *  https://christiangagne.net
 *  christian.gagne@gel.ulaval.ca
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
