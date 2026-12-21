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
 *  \file   Beagle-Examples/symbreg/SymbRegEvalOp.cpp
 *  \brief  Implementation of the class SymbRegEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"
#include "SymbRegEvalOp.hpp"

#include <cmath>

using namespace Beagle;

/*!
 *  \brief Constructs the operator, named `SymbRegEvalOp`.
 */
SymbRegEvalOp::SymbRegEvalOp() :
	GP::EvaluationOp("SymbRegEvalOp")
{ }


/*!
 *  \brief Runs the individual on every sample and returns \f$1/(1+\mathrm{RMSE})\f$.
 *  \param inIndividual GP individual to evaluate; it is not modified.
 *  \param ioContext Evolutionary context of the evaluation; the value of X for
 *    this thread is set through it.
 *  \return A new Beagle::EC::FitnessSimple holding \f$1/(1+\mathrm{RMSE})\f$.
 *  \throw Beagle::RunTimeException If the token X is not in the primitive sets
 *    (from bindInput()).
 *
 *  The formula is given in the class description. Each sample must have one input
 *  value, which an assertion checks in Debug builds.
 */
Fitness::Handle SymbRegEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	const GP::InputSlot lSlotX = bindInput("X", ioContext);
	double              lSquareError = 0.;
	for(unsigned int i = 0; i < mDataSet->size(); i++) {
		Beagle_AssertM((*mDataSet)[i].second.eigen().size() == 1);
		const Double lX((*mDataSet)[i].second.eigen()[0]);
		setValue(lSlotX, lX, ioContext);
		const Double lY((*mDataSet)[i].first);
		Double       lResult;
		inIndividual.run(lResult, ioContext);
		const double lError = lY - lResult;
		lSquareError += (lError * lError);
	}
	const double lMSE = lSquareError / mDataSet->size();
	const double lRMSE = sqrt(lMSE);
	const double lFitness = 1. / (1. + lRMSE);
	return new EC::FitnessSimple(lFitness);
}


/*!
 *  \brief Initializes the base operator, finds the data set and, if it is empty,
 *    fills it with 20 samples of the quartic polynomial.
 *  \param ioSystem Evolutionary system: it holds the `DataSetRegression`
 *    component, and its randomizer draws the samples.
 *  \throw Beagle::RunTimeException If the system has no component named
 *    `DataSetRegression` (thrown by Beagle::System::getComponent()), or if that
 *    component is not a Beagle::DataSetRegression.
 *
 *  Each sample draws \f$x\f$ uniformly in \f$[-1,1)\f$ and stores the target
 *  \f$y = x^4 + x^3 + x^2 + x\f$, computed in Horner form, with the input vector
 *  \f$(x)\f$. A data set that already holds samples (read from a configuration
 *  file or a milestone) is kept as it is.
 */
void SymbRegEvalOp::init(System& ioSystem)
{
	GP::EvaluationOp::init(ioSystem);

	// Get reference to data set component
	// getComponent() throws if there is none; castHandleT() would not check the
	// type in a Release build.
	mDataSet = dynamic_cast<Beagle::DataSetRegression*>(ioSystem.getComponent("DataSetRegression").getPointer());
	if(mDataSet == NULL) {
		throw Beagle_RunTimeExceptionM("The component named 'DataSetRegression' is not a Beagle::DataSetRegression!");
	}

	// If data set is empty, initialize it with random samples of quartic polynomial
	if(mDataSet->size() == 0) {
		mDataSet->resize(20);
		for(unsigned int i = 0; i < mDataSet->size(); i++) {
			const double lX = ioSystem.getRandomizer().rollUniform(-1., 1.);
			const double lY = lX * (lX * (lX * (lX + 1.) + 1.) + 1.);
			(*mDataSet)[i].first = lY;
			(*mDataSet)[i].second.eigen().resize(1);
			(*mDataSet)[i].second.eigen()[0] = lX;
		}
	}
}
