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
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/GP/Context.cpp
 *  \brief  Implementation of the class GP::Context.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */


#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a GP context with an empty call stack and no execution limit
 *    (allowed time 0, allowed nodes UINT_MAX).
 */
GP::Context::Context() :
	mAllowedExecutionTime(0.0),
	mNodesExecutionCount(0),
	mAllowedNodesExecution(UINT_MAX)
{ }
