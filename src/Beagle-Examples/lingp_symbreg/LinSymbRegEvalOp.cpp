/*
 *  Linear GP symbolic regression (lingp_symbreg):
 *  Copyright (C) 2026 by Christian Gagne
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
 *  \file   lingp_symbreg/LinSymbRegEvalOp.cpp
 *  \brief  Implementation of the class LinSymbRegEvalOp.
 *  \author Christian Gagne
 */

#include "LinSymbRegEvalOp.hpp"
#include "RegisterInstruction.hpp"

#include <cmath>

using namespace Beagle;


/*!
 *  \brief Constructs the operator, named `LinSymbRegEvalOp`.
 */
LinSymbRegEvalOp::LinSymbRegEvalOp() :
	LinGP::EvaluationOp("LinSymbRegEvalOp")
{ }


/*!
 *  \brief Runs the program on every sample and returns \f$1/(1+\mathrm{RMSE})\f$.
 *  \param inIndividual Individual to evaluate: one Beagle::LinGP::Program; it is
 *    not modified.
 *  \param ioContext LinGP context of the evaluation; its first shared memory
 *    holds the registers (created here if the context has none), and its
 *    individual is set to \p inIndividual during the evaluation.
 *  \return A new Beagle::EC::FitnessSimple holding \f$1/(1+\mathrm{RMSE})\f$, or 0
 *    if the RMSE is not finite.
 *  \throw Beagle::ObjectException If the program is empty (from
 *    Beagle::LinGP::Program::interpret()).
 *
 *  The formula is given in the class description.
 */
Fitness::Handle LinSymbRegEvalOp::evaluate(Individual& inIndividual, LinGP::Context& ioContext)
{
	Beagle_AssertM(inIndividual.size() == 1);
	if(ioContext.getSharedMemories().empty()) {
		LinGP::Memory::Handle lRegisters = new LinGP::Memory;
		for(unsigned int i = 0; i < LINGP_SYMBREG_REGISTERS; ++i) lRegisters->push_back(new Double);
		// Copies of the context (one per OpenMP thread) clone the registers.
		lRegisters->setCellAllocator(new Double::Alloc);
		ioContext.getSharedMemories().push_back(lRegisters);
	}
	LinGP::Memory& lRegisters = *ioContext.getSharedMemories()[0];

	// Program::interpret() requires the program to belong to the context's individual.
	Individual::Handle lOldIndividual = ioContext.getIndividualHandle();
	ioContext.setIndividualHandle(&inIndividual);
	LinGP::Program& lProgram = castObjectT<LinGP::Program&>(*inIndividual[0]);
	double          lSquareError = 0.;
	for(unsigned int i = 0; i < mDataSet->size(); i++) {
		Beagle_AssertM((*mDataSet)[i].second.eigen().size() == 1);
		const double lX = (*mDataSet)[i].second.eigen()[0];
		castObjectT<Double&>(*lRegisters[0]).getWrappedValue() = lX;
		castObjectT<Double&>(*lRegisters[1]).getWrappedValue() = lX;
		castObjectT<Double&>(*lRegisters[2]).getWrappedValue() = 1.;
		lProgram.interpret(ioContext);
		const double lError = (*mDataSet)[i].first - castObjectT<Double&>(*lRegisters[0]).getWrappedValue();
		lSquareError += (lError * lError);
	}
	ioContext.setIndividualHandle(lOldIndividual);
	const double lRMSE = std::sqrt(lSquareError / mDataSet->size());
	if(std::isfinite(lRMSE) == false) return new EC::FitnessSimple(0.);
	return new EC::FitnessSimple(1. / (1. + lRMSE));
}


/*!
 *  \brief Initializes the base operator, finds the data set and, if it is empty,
 *    fills it with 20 samples of the quartic polynomial.
 *  \param ioSystem Evolutionary system: it holds the `DataSetRegression`
 *    component, and its randomizer draws the samples.
 *  \throw Beagle::RunTimeException If the system has no component named
 *    `DataSetRegression` (thrown by Beagle::System::getComponent()).
 *
 *  Each sample draws \f$x\f$ uniformly in \f$[-1,1)\f$ and stores the target
 *  \f$y = x^4 + x^3 + x^2 + x\f$, computed in Horner form, with the input vector
 *  \f$(x)\f$. A data set that already holds samples (read from a milestone) is
 *  kept as it is.
 */
void LinSymbRegEvalOp::init(System& ioSystem)
{
	LinGP::EvaluationOp::init(ioSystem);
	mDataSet = castHandleT<DataSetRegression>(ioSystem.getComponent("DataSetRegression"));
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
