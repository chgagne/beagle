/*
 *  Function maximization with Evolution Strategy (maxfctes):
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
 *  \file   maxfctes/MaxFctESEvalOp.cpp
 *  \brief  Implementation of the class MaxFctESEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/SAES.hpp"
#include "MaxFctESEvalOp.hpp"

#include <cmath>

using namespace Beagle;

/*!
 *  \brief Constructs the operator, named "MaxFctESEvalOp".
 */
MaxFctESEvalOp::MaxFctESEvalOp() :
	EvaluationOp("MaxFctESEvalOp")
{ }


/*!
 *  \brief Computes f on the values of the individual's pair vector, clamped to [-200, 200].
 *  \param inIndividual Individual to evaluate; it must hold exactly one
 *    Beagle::SAES::PairVector of 5 pairs (both checked in Debug builds only).
 *  \param ioContext Evolutionary context; not used.
 *  \return New Beagle::EC::FitnessSimple holding \f$f(x_0, \ldots, x_4)\f$.
 *
 *  Each value is clamped to [-200, 200] in a local copy; the genotype is not
 *  changed. The denominator is accumulated term by term, updating \f$u_k\f$ after
 *  each one; see the MaxFctES group for the formula.
 */
Fitness::Handle MaxFctESEvalOp::evaluate(Individual& inIndividual, Context& /*ioContext*/)
{
	Beagle_AssertM(inIndividual.size() == 1);
	SAES::PairVector::Handle lESVector = castHandleT<SAES::PairVector>(inIndividual[0]);
	Beagle_AssertM(lESVector->size() == 5);
	double lU = 10.0;
	double lSum = 0.0;
	for(unsigned int i = 0; i < 5; ++i) {
		double lXi = (*lESVector)[i].mValue;
		if(lXi > 200.0) lXi = 200.0;
		if(lXi < -200.0) lXi = -200.0;
		lSum += (lXi * lXi) + (lU * lU);
		lU += lXi;
	}
	lSum += (lU * lU);
	double lF = 161.8 / lSum;
	return new EC::FitnessSimple(lF);
}
