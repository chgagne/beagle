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
 *  \file   coev_symbreg/CoSymEvalOp.cpp
 *  \brief  Implementation of the class CoSymEvalOp.
 *  \author Jiachuan Wang
 *  \author Christian Gagne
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
 *  \brief Constructs the operator.
 *  \param inName Name of the operator, "SymGPEvalOp" or "TrainSetEvalOp" for the derived classes.
 */
CoSymEvalOp::CoSymEvalOp(std::string inName) :
	Coev::GPEvaluationOp(inName)
{ }


/*!
 *  \brief Computes the RMS error of an expression on a training set.
 *  \param inTrainSet Training set: the points \f$x_i\f$, each clamped to [-1, 1]
 *    in a local copy.
 *  \param inExpression GP expression, run on its first tree.
 *  \param ioContext Context of the GP population; its individual and current
 *    tree are set for the run, and its individual is restored afterwards.
 *  \return \f$\sqrt{\frac{1}{n}\sum_i (y(x_i) - g(x_i))^2}\f$ with
 *    \f$y(x) = x^4 + x^3 + x^2 + x\f$ and \e n the size of \p inTrainSet.
 *
 *  For each point, sets the GP variable `X` with setValue() (bound once with
 *  bindInput()) and runs the expression with Beagle::GP::Individual::run().
 */
double CoSymEvalOp::evaluateRMS(FltVec::FloatVector& inTrainSet,
                                GP::Individual&      inExpression,
                                GP::Context&         ioContext) const
{
	inExpression[0]->setContextToNode(0, ioContext);
	GP::Individual::Handle lOldIndivHandle = ioContext.getIndividualHandle();
	ioContext.setIndividualHandle(&inExpression);

	const GP::InputSlot lSlotX = bindInput("X", ioContext);
	double              lSquareError = 0.0;
	for(unsigned int i = 0; i < inTrainSet.size(); ++i) {
		Double lX = inTrainSet[i];
		if(lX > 1.0) lX = 1.0;
		if(lX < -1.0) lX = -1.0;
		Double lY = (lX * (lX * (lX * (lX + 1.0) + 1.0) + 1.0));
		setValue(lSlotX, lX, ioContext);

		Double lResult;
		inExpression.run(lResult, ioContext);
		// (*lSymGpIndiv[0])[0].mPrimitive->execute(lResult, lContext);

		double lError = std::fabs(lY - lResult);
		lSquareError += (lError * lError);
	}
	ioContext.setIndividualHandle(lOldIndivHandle);
	double lMSE = lSquareError / inTrainSet.size();
	return std::sqrt(lMSE);
}


/*!
 *  \brief Evaluates one round: the expressions on the best training set, the training sets against the best expression.
 *  \param ioSets The four sets of the round, with IDs 0 to 3 (see the CoSym
 *    group); the fitness of their individuals is set.
 *  \throw Beagle::RunTimeException If a set has an ID other than 0 to 3.
 *
 *  Finds each set by its ID, then gives each expression of set 0 a
 *  Beagle::EC::FitnessSimpleMin holding its RMS error on the training set of
 *  set 3, and each training set of set 2 a Beagle::EC::FitnessSimple holding
 *  the RMS error of the expression of set 1 on it. Each of the two loops is
 *  evaluateSetParallel() (since 4.1.0): under OpenMP the individuals are
 *  evaluated in parallel, each thread running the expressions with its own copy
 *  of the GP population's context; the results are those of the serial loop.
 *  The fitnesses are set with assignFitness(), which also counts the
 *  evaluations in each population's context. Debug builds check that there are four sets, that sets 1 and 3
 *  hold one individual, and that the training sets have 20 values.
 */
void CoSymEvalOp::evaluateSets(Beagle::Coev::GPEvaluationOp::EvalSetVector& ioSets)
{
	Beagle_AssertM(ioSets.size() == 4);

	// mID: GPSet(0), lBestGPSet(1), TrainSet(2), BestTrainSet(3)
	unsigned int lGPSet = 0;            // Index for GP set in ioSets
	unsigned int lTrainSet = 0;         // Index for training set in ioSets
	unsigned int lBestTrainSet = 0;     // Index for best training set in ioSets
	unsigned int lBestGPSet = 0;        // Index for best GP set in ioSets
	switch(ioSets[0].mID) {
		case 0: lGPSet = 0; break;
		case 1: lBestGPSet = 0; break;
		case 2: lTrainSet = 0; break;
		case 3: lBestTrainSet = 0; break;
		default: throw Beagle_RunTimeExceptionM("Undefined eval set ID!");
	}
	switch(ioSets[1].mID) {
		case 0: lGPSet = 1; break;
		case 1: lBestGPSet = 1; break;
		case 2: lTrainSet = 1; break;
		case 3: lBestTrainSet = 1; break;
		default: throw Beagle_RunTimeExceptionM("Undefined eval set ID!");
	}
	switch(ioSets[2].mID) {
		case 0: lGPSet = 2; break;
		case 1: lBestGPSet = 2; break;
		case 2: lTrainSet = 2; break;
		case 3: lBestTrainSet = 2; break;
		default: throw Beagle_RunTimeExceptionM("Undefined eval set ID!");
	}
	switch(ioSets[3].mID) {
		case 0: lGPSet = 3; break;
		case 1: lBestGPSet = 3; break;
		case 2: lTrainSet = 3; break;
		case 3: lBestTrainSet = 3; break;
		default: throw Beagle_RunTimeExceptionM("Undefined eval set ID!");
	}

	Beagle_AssertM(ioSets[lGPSet].mIndividuals.size() > 0);
	Beagle_AssertM(ioSets[lTrainSet].mIndividuals.size() > 0);
	Beagle_AssertM(ioSets[lBestTrainSet].mIndividuals.size() == 1);
	Beagle_AssertM(ioSets[lBestGPSet].mIndividuals.size() == 1);

	// Match GP equations set with best training set
	Individual& lBestTrainIndiv = *ioSets[lBestTrainSet].mIndividuals[0];
	Beagle_AssertM(lBestTrainIndiv.size() == 1);
	FltVec::FloatVector::Handle lFVBestTrain = castHandleT<FltVec::FloatVector>(lBestTrainIndiv[0]);
	Beagle_AssertM(lFVBestTrain->size() == 20);

	// Each GP individual is evaluated in parallel under OpenMP, with a copy of
	// the GP context per thread (see Coev::EvaluationOp::evaluateSetParallel).
	evaluateSetParallel(ioSets[lGPSet], [&](Individual& ioIndividual, Context& ioContext) -> Fitness::Handle {
		GP::Individual& lGPIndividual = castObjectT<GP::Individual&>(ioIndividual);
		double          lRMS = evaluateRMS(*lFVBestTrain, lGPIndividual, castObjectT<GP::Context&>(ioContext));
		return new EC::FitnessSimpleMin(lRMS);
	});

	// Match training set with best symbolic regression function
	GP::Individual& lBestGPIndiv =
		castObjectT<GP::Individual&>(*ioSets[lBestGPSet].mIndividuals[0]);
	GP::Context& lGPContext2 = castObjectT<GP::Context&>(*ioSets[lBestGPSet].mContext);

	// Each training set is evaluated in parallel under OpenMP; the threads run
	// the best tree with their own copy of the GP context (lGPContext2).
	evaluateSetParallel(ioSets[lTrainSet], lGPContext2, [&](Individual& ioTrainIndiv, Context& ioContext) -> Fitness::Handle {
		Beagle_AssertM(ioTrainIndiv.size() == 1);
		FltVec::FloatVector::Handle lFVTrain = castHandleT<FltVec::FloatVector>(ioTrainIndiv[0]);
		Beagle_AssertM(lFVTrain->size() == 20);
		double lRMS = evaluateRMS(*lFVTrain, lBestGPIndiv, castObjectT<GP::Context&>(ioContext));
		return new EC::FitnessSimple(lRMS);
	});
}
