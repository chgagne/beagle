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
 *  \file   coev_symbreg/TrainSetEvalOp.cpp
 *  \brief  Implementation of the class TrainSetEvalOp.
 *  \author Jiachuan Wang <jiacwang@ecs.umass.edu>
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/Coev.hpp"
#include "CoSymEvalOp.hpp"
#include "TrainSetEvalOp.hpp"
#include "SymGPEvalOp.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

using namespace Beagle;

/*!
 *  \brief Constructs the operator, named "TrainSetEvalOp".
 */
TrainSetEvalOp::TrainSetEvalOp() :
	CoSymEvalOp("TrainSetEvalOp")
{ }


/*!
 *  \brief Adds the last best training set and the training sets to the exchange, then keeps the new best.
 *  \param ioIndivBag Training sets to evaluate: the whole deme when called by
 *    operate(), one offspring when the operator is a breeder.
 *  \param ioContext Context of the training set population.
 *
 *  The steps:
 *  -# before the first round, copies a random individual of the deme as the
 *     last best training set;
 *  -# adds the last best training set as set 3, without waiting;
 *  -# adds \p ioIndivBag as set 2 and waits until the round is evaluated (by
 *     this thread or by the GP population's);
 *  -# copies the individual of the deme with the highest fitness value as the
 *     best training set for the next round.
 */
void TrainSetEvalOp::makeSets(Individual::Bag& ioIndivBag, Context::Handle ioContext)
{
	// If last generation best individual is NULL handle, choose a random individual.
	if(mLastGenBestIndividual == NULL) {
		unsigned int lRandomIndex =
			ioContext->getSystem().getRandomizer().rollInteger(0, ioContext->getDeme().size() - 1);
		Individual::Handle        lIndivToCopy = ioContext->getDeme()[lRandomIndex];
		Individual::Alloc::Handle lIndivAlloc = castHandleT<Individual::Alloc>(
			ioContext->getSystem().getFactory().getConceptAllocator("Individual"));
		mLastGenBestIndividual =
			castHandleT<Individual>(lIndivAlloc->clone(*lIndivToCopy));
	}

	// Eval set for best training set
	Individual::Bag lBestTrainSetIndiv;
	lBestTrainSetIndiv.push_back(mLastGenBestIndividual);
	EvalSet lBestTrainEvalSet(lBestTrainSetIndiv, ioContext, 3);
	addSet(lBestTrainEvalSet, false);

	// Eval set for training sets
	EvalSet lTrainEvalSet(ioIndivBag, ioContext, 2);
	addSet(lTrainEvalSet, true);

	// Get a copy of the best individual for next generation
	unsigned int lBestIndivIndex = 0;
	float        lBestIndivIndexFits =
		castHandleT<EC::FitnessSimple>(ioContext->getDeme()[0]->getFitness())->getValue();
	for(unsigned int i = 1; i < ioContext->getDeme().size(); ++i) {
		float lFitness =
			castHandleT<EC::FitnessSimple>(ioContext->getDeme()[i]->getFitness())->getValue();
		if(lFitness > lBestIndivIndexFits) {
			lBestIndivIndexFits = lFitness;
			lBestIndivIndex = i;
		}
	}
	Individual::Handle        lIndivToCopy = ioContext->getDeme()[lBestIndivIndex];
	Individual::Alloc::Handle lIndivAlloc = castHandleT<Individual::Alloc>(
		ioContext->getSystem().getFactory().getConceptAllocator("Individual"));
	mLastGenBestIndividual =
		castHandleT<Individual>(lIndivAlloc->clone(*lIndivToCopy));
}
