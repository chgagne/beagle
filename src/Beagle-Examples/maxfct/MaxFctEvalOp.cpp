/*
 *  Function maximization (maxfct):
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
 *  \file   maxfct/MaxFctEvalOp.cpp
 *  \brief  Implementation of the class MaxFctEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "MaxFctEvalOp.hpp"
#include <cmath>

using namespace Beagle;

/*!
 *  \brief Constructs the operator, named "MaxFctEvalOp", and its five decoding keys.
 */
MaxFctEvalOp::MaxFctEvalOp() :
	EvaluationOp("MaxFctEvalOp")
{
	for(unsigned int i = 0; i < 5; i++) {
		BitStr::BitString::DecodingKey lKey(-200.0, 200.0, 25);
		mDecodingKeys.push_back(lKey);
	}
}


/*!
 *  \brief Decodes the individual's bit string and returns the value of f.
 *  \param inIndividual Individual to evaluate; it must hold exactly one
 *    Beagle::BitStr::BitString of 125 bits (both checked in Debug builds only).
 *  \param ioContext Evolutionary context; not used.
 *  \return New Beagle::EC::FitnessSimple holding \f$f(x_0, \ldots, x_4)\f$.
 *
 *  Decodes the Gray-coded string into \f$x_0, \ldots, x_4\f$ with
 *  Beagle::BitStr::BitString::decodeGray(), then accumulates the denominator,
 *  updating \f$u_k\f$ after each term; see the MaxFct group for the formula.
 */
Fitness::Handle MaxFctEvalOp::evaluate(Individual& inIndividual, Context& /*ioContext*/)
{
	Beagle_AssertM(inIndividual.size() == 1);
	BitStr::BitString::Handle lBitString = castHandleT<BitStr::BitString>(inIndividual[0]);
	Beagle::DoubleArray       lX;
	lBitString->decodeGray(mDecodingKeys, lX);
	double lU = 10.0;
	double lSum = 0.0;
	for(unsigned int i = 0; i < 5; i++) {
		lSum += ((lX[i]) * (lX[i])) + (lU * lU);
		lU += lX[i];
	}
	lSum += (lU * lU);
	double lF = 161.8 / lSum;
	return new EC::FitnessSimple(lF);
}
