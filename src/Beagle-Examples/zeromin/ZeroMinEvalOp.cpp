/*
 *  ZeroMin (zeromin):
 *  Copyright (C) 2003-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle-Examples/zeromin/ZeroMinEvalOp.cpp
 *  \brief  Implementation of the class ZeroMinEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "ZeroMinEvalOp.hpp"

#include <cmath>

using namespace Beagle;

/*!
 *  \brief Constructs the operator, named `ZeroMinEvalOp`.
 */
ZeroMinEvalOp::ZeroMinEvalOp() :
	EvaluationOp("ZeroMinEvalOp")
{ }


/*!
 *  \brief Counts the ones of an individual's bit string.
 *  \param inIndividual Individual to evaluate: one Beagle::BitStr::BitString; it
 *    is not modified.
 *  \param ioContext Evolutionary context (not used).
 *  \return A new Beagle::EC::FitnessSimpleMin holding the number of ones, from 0
 *    (the optimum) to the string length.
 *
 *  The individual's size (one genotype) is checked by an assertion, which only
 *  Debug builds compile.
 */
Fitness::Handle ZeroMinEvalOp::evaluate(Individual& inIndividual, Context& /*ioContext*/)
{
	Beagle_AssertM(inIndividual.size() == 1);
	BitStr::BitString::Handle lBitString = castHandleT<BitStr::BitString>(inIndividual[0]);
	unsigned int              lCount = 0;
	for(unsigned int i = 0; i < lBitString->size(); ++i) {
		if((*lBitString)[i] == true) ++lCount;
	}
	return new EC::FitnessSimpleMin(float(lCount));
}
