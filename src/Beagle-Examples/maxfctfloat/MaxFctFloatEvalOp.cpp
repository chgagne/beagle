/*
 *  Function maximization with real-valued GA (MaxFctFloat):
 *  A simple real-valued GA example with Open BEAGLE
 *
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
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
 *  \file   Beagle-Examples/maxfctfloat/MaxFctFloatEvalOp.cpp
 *  \brief  Implementation of the class MaxFctFloatEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"
#include "MaxFctFloatEvalOp.hpp"

#include <cmath>

using namespace Beagle;

/*!
 *  \brief Constructs the operator, named `MaxFctFloatEvalOp`.
 */
MaxFctFloatEvalOp::MaxFctFloatEvalOp() :
	EvaluationOp("MaxFctFloatEvalOp")
{ }


/*!
 *  \brief Computes the function value of an individual.
 *  \param inIndividual Individual to evaluate: one Beagle::FltVec::FloatVector of
 *    five values; it is not modified.
 *  \param ioContext Evolutionary context (not used).
 *  \return A new Beagle::EC::FitnessSimple holding \f$f(x)\f$, between 0 and
 *    about 1.0000139.
 *
 *  Values outside \f$[-200,200]\f$ are clamped for the computation only (see the
 *  class description). The individual's size (one genotype) and the vector's size
 *  (five) are checked by assertions, which only Debug builds compile.
 */
Fitness::Handle MaxFctFloatEvalOp::evaluate(Individual& inIndividual, Context& /*ioContext*/)
{
	Beagle_AssertM(inIndividual.size() == 1);
	FltVec::FloatVector::Handle lFloatVector = castHandleT<FltVec::FloatVector>(inIndividual[0]);
	Beagle_AssertM(lFloatVector->size() == 5);
	double lU = 10.0;
	double lSum = 0.0;
	for(unsigned int i = 0; i < 5; ++i) {
		double lXi = (*lFloatVector)[i];
		if(lXi > 200.0) lXi = 200.0;
		if(lXi < -200.0) lXi = -200.0;
		lSum += (lXi * lXi) + (lU * lU);
		lU += lXi;
	}
	lSum += (lU * lU);
	double lF = 161.8 / lSum;
	return new EC::FitnessSimple(lF);
}
