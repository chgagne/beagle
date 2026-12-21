/*
 *  Boolean 11-multiplexer (multiplexer)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  \file   Beagle-Examples/multiplexer/MultiplexerEvalOp.cpp
 *  \brief  Implementation of the class MultiplexerEvalOp.
 *  \author Christian Gagne
 */

#include "Beagle/GP.hpp"
#include "MultiplexerEvalOp.hpp"

#include <cmath>

using namespace Beagle;
using namespace std;

/*!
 *  \brief Constructs the operator, named `MultiplexerEvalOp`, with tables of 2048
 *    empty cases; init() fills them.
 */
MultiplexerEvalOp::MultiplexerEvalOp() :
	GP::EvaluationOp("MultiplexerEvalOp"),
	mInputs(2048),
	mOutputs(2048)
{ }


/*!
 *  \brief Initializes the base operator, then builds the truth table of the
 *    11-multiplexer.
 *  \param ioSystem Evolutionary system; its logger receives an info message.
 *
 *  Fills `mInputs` and `mOutputs` as described in the class description: the
 *  inputs of case \e i are the bits of \e i, found by subtracting the powers of
 *  two from 1024 down to 1.
 */
void MultiplexerEvalOp::init(System& ioSystem)
{
	Beagle_LogInfoM(
		ioSystem.getLogger(),
		"Configuring the Boolean 11-multiplexer problem");
	GP::EvaluationOp::init(ioSystem);
	mInputs.resize(2048);
	mOutputs.resize(2048);
	for(unsigned int i = 0; i < 2048; ++i) {
		mInputs[i].resize(11);
		unsigned int lValue = i;
		unsigned int lDividor = 2048;
		for(unsigned int j = 0; j < 11; ++j) {
			lDividor /= 2;
			if(lValue >= lDividor) {
				mInputs[i][j] = true;
				lValue -= lDividor;
			} else
				mInputs[i][j] = false;
		}
		unsigned int lIndexOutput = 3;
		if(mInputs[i][0]) lIndexOutput += 1;
		if(mInputs[i][1]) lIndexOutput += 2;
		if(mInputs[i][2]) lIndexOutput += 4;
		mOutputs[i] = mInputs[i][lIndexOutput];
	}
}


/*!
 *  \brief Runs the individual on the 2048 fitness cases and returns the fraction
 *    of right outputs.
 *  \param inIndividual GP individual to evaluate; it is not modified.
 *  \param ioContext Evolutionary context of the evaluation; the input tokens'
 *    values for this thread are set through it.
 *  \return A new Beagle::EC::FitnessSimple holding the number of right outputs
 *    divided by 2048, between 0 and 1.
 *  \throw Beagle::RunTimeException If an input token (A0 to A2, D0 to D7) is not
 *    in the primitive sets (from bindInput()).
 */
Fitness::Handle MultiplexerEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	static const char* const lNames[11] = {"A0", "A1", "A2", "D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7"};
	GP::InputSlot            lSlots[11];
	for(unsigned int j = 0; j < 11; ++j) lSlots[j] = bindInput(lNames[j], ioContext);
	unsigned int lNbGood = 0;
	for(unsigned int i = 0; i < 2048; ++i) {
		for(unsigned int j = 0; j < 11; ++j) setValue(lSlots[j], mInputs[i][j], ioContext);
		Bool lResult;
		inIndividual.run(lResult, ioContext);
		if(lResult.getWrappedValue() == mOutputs[i].getWrappedValue()) ++lNbGood;
	}
	double lFitness = double(lNbGood) / 2048.;
	return new EC::FitnessSimple(lFitness);
}
