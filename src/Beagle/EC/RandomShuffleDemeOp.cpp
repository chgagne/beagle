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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/RandomShuffleDemeOp.cpp
 *  \brief  Source code of class RandomShuffleDemeOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <algorithm>
#include <fstream>

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a deme shuffling operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
RandomShuffleDemeOp::RandomShuffleDemeOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Shuffles the individuals of the deme.
 *  \param ioDeme Deme whose order is shuffled in place.
 *  \param ioContext Context of the evolution; its system's randomizer is used.
 */
void RandomShuffleDemeOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle::randomShuffle(ioDeme.begin(), ioDeme.end(),
	                      ioContext.getSystem().getRandomizer());
	Beagle_StackTraceEndM();
}
