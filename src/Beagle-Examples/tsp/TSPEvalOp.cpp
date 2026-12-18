/*
 *  Traveling Salesman Problem (tsp):
 *  Indices integer vector GA example
 *
 *  Copyright (C) 2005-2026 by Christian Gagne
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
 *  \file   Beagle-Examples/tsp/TSPEvalOp.cpp
 *  \brief  Implementation of the class TSPEvalOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "Beagle/IntVec.hpp"
#include "TSPEvalOp.hpp"

#include <cmath>


using namespace Beagle;

/*!
 *  \brief Constructs the operator, named `TSPEvalOp`.
 */
TSPEvalOp::TSPEvalOp() :
	EvaluationOp("TSPEvalOp")
{ }


/*!
 *  \brief Computes the length of the closed tour of an individual.
 *  \param inIndividual Individual to evaluate: one Beagle::IntVec::IntegerVector,
 *    a permutation of the town indices but the last; it is not modified.
 *  \param ioContext Evolutionary context (not used).
 *  \return A new Beagle::EC::FitnessSimpleMin holding the tour length, rounded to
 *    a float.
 *
 *  The formula is given in the class description. The individual's size (one
 *  genotype) and the town indices (through TSPDistanceMap::getDistance()) are
 *  checked by assertions, which only Debug builds compile.
 */
Fitness::Handle TSPEvalOp::evaluate(Individual& inIndividual, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inIndividual.size() == 1);
	IntVec::IntegerVector::Handle lPath = castHandleT<IntVec::IntegerVector>(inIndividual[0]);
	const unsigned int            lRootIndex = (mDistanceMap->getNumberOfTowns() - 1);
	double                        lTripDistance = mDistanceMap->getDistance(lRootIndex, (*lPath)[0]);
	for(unsigned int i = 1; i < lPath->size(); ++i) {
		lTripDistance += mDistanceMap->getDistance((*lPath)[i - 1], (*lPath)[i]);
	}
	lTripDistance += mDistanceMap->getDistance((*lPath)[lPath->size() - 1], lRootIndex);
	return new EC::FitnessSimpleMin(float(lTripDistance));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the base operator and `intvec.init.vectorsize`.
 *  \param ioSystem Evolutionary system whose register receives the key.
 *
 *  See the class description for the key and its interaction with init().
 */
void TSPEvalOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EvaluationOp::registerParams(ioSystem);
	Register::Description lDescription(
		"Initial integer vectors sizes",
		"UInt",
		"0",
		"Integer vector size of initialized individuals.");
	mIntVectorSize = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("intvec.init.vectorsize", new UInt(0), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the base operator, finds the distance map and sets the vector
 *    size to the number of towns minus one.
 *  \param ioSystem Evolutionary system holding the `TSPDistanceMap` component.
 *  \throw Beagle::RunTimeException If the system has no component named
 *    `TSPDistanceMap` (thrown by Beagle::System::getComponent()), or if that
 *    component is not a TSPDistanceMap.
 */
void TSPEvalOp::init(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EvaluationOp::init(ioSystem);
	// Get reference to TSP distance map component
	// getComponent() throws if the system has no component of that name.
	Beagle::Component::Handle lComponent = ioSystem.getComponent("TSPDistanceMap");
	mDistanceMap = dynamic_cast<TSPDistanceMap*>(lComponent.getPointer());
	if(mDistanceMap == NULL) {
		throw Beagle_RunTimeExceptionM("The component 'TSPDistanceMap' of the system is not a TSPDistanceMap!");
	}
	// Overwrite value of the "intvec.init.vectorsize" parameter to fit distance map
	mIntVectorSize->getWrappedValue() = mDistanceMap->getNumberOfTowns() - 1;
	Beagle_StackTraceEndM();
}
