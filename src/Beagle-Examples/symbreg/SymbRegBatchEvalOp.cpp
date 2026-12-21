/*
 *  Symbolic regression (symbreg):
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
 *  \file   Beagle-Examples/symbreg/SymbRegBatchEvalOp.cpp
 *  \brief  Implementation of the class SymbRegBatchEvalOp.
 *  \author Christian Gagne
 */

#include "Beagle/GP.hpp"
#include "SymbRegBatchEvalOp.hpp"

#include <cmath>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs the operator, named `SymbRegEvalOp` (the name the
 *    configuration files use).
 */
SymbRegBatchEvalOp::SymbRegBatchEvalOp() :
	mTargets(0)
{ }


/*!
 *  \brief Runs the individual once per chunk of samples and returns
 *    \f$1/(1+\mathrm{RMSE})\f$.
 *  \param inIndividual GP individual to evaluate; its tree 0 returns a
 *    Beagle::GP::BatchDouble.
 *  \param ioContext Evolutionary context of the evaluation.
 *  \return A new Beagle::EC::FitnessSimple holding \f$1/(1+\mathrm{RMSE})\f$.
 *  \throw Beagle::RunTimeException If the token X is not in the primitive sets.
 *
 *  See the class description.
 */
Fitness::Handle SymbRegBatchEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	double lSquareError = 0.;
	runChunks(inIndividual, ioContext, mData,
	          [&](const GP::BatchDouble& inResult, unsigned int inChunk, unsigned int inCount) {
				  lSquareError += GP::sumSquaredErrors(inResult, mData.getChunk(mTargets, inChunk), inCount);
			  });
	const double lMSE = lSquareError / mData.getNumberCases();
	const double lRMSE = sqrt(lMSE);
	const double lFitness = 1. / (1. + lRMSE);
	return new EC::FitnessSimple(lFitness);
}


/*!
 *  \brief Finds or fills the data set as SymbRegEvalOp does, then cuts it into chunks.
 *  \param ioSystem Evolutionary system holding the `DataSetRegression` component.
 *  \throw Beagle::RunTimeException As SymbRegEvalOp::init().
 *
 *  Each sample must have one input value, which an assertion checks in Debug builds.
 */
void SymbRegBatchEvalOp::init(System& ioSystem)
{
	SymbRegEvalOp::init(ioSystem);
	std::vector<double> lX(mDataSet->size());
	std::vector<double> lY(mDataSet->size());
	for(unsigned int i = 0; i < mDataSet->size(); ++i) {
		Beagle_AssertM((*mDataSet)[i].second.eigen().size() == 1);
		lX[i] = (*mDataSet)[i].second.eigen()[0];
		lY[i] = (*mDataSet)[i].first;
	}
	mData.clear();
	mData.addColumn(lX, "X");
	mTargets = mData.addColumn(lY);
}
