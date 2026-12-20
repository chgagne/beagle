/*
 *  Even-4 parity (parity):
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
 *  \file   Beagle-Examples/parity/ParityEvalOp.cpp
 *  \brief  Implementation of the class ParityEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"
#include "ParityEvalOp.hpp"

#include <cmath>


using namespace Beagle;
using namespace std;

/*!
 *  \brief Constructs the operator, named `ParityEvalOp`, with tables of
 *    ParitySizeM empty cases; init() fills them.
 */
ParityEvalOp::ParityEvalOp() :
	GP::EvaluationOp("ParityEvalOp"),
	mInputs(ParitySizeM),
	mOutputs(ParitySizeM)
{ }


/*!
 *  \brief Initializes the base operator, then builds the truth table of the
 *    even parity and the names of the input tokens.
 *  \param ioSystem Evolutionary system; its logger receives an info message
 *    with the problem size.
 *
 *  Fills `mInputs` and `mOutputs` as described in the class description: the
 *  inputs of case \e i are the bits of \e i, most significant first, and the
 *  output starts true and is inverted for each true input.
 */
void ParityEvalOp::init(System& ioSystem)
{
	Beagle_LogInfoM(
		ioSystem.getLogger(),
		string("Configured for the even-") + uint2str(ParityFanInM) + " parity problem" +
			" (with " + uint2str(ParitySizeM) + " rows in the truth-table)");

	EvaluationOp::init(ioSystem);
	mInputs.resize(ParitySizeM);
	mOutputs.resize(ParitySizeM);
	mInputNames.resize(ParityFanInM);
	for(unsigned int j = 0; j < ParityFanInM; j++) mInputNames[j] = "IN" + uint2str(j);
	for(unsigned int i = 0; i < ParitySizeM; i++) {
		mInputs[i].resize(ParityFanInM);
		unsigned int lValue = i;
		unsigned int lDividor = ParitySizeM;
		bool         lParity = true;
		for(unsigned int j = 0; j < ParityFanInM; j++) {
			lDividor /= 2;
			if(lValue >= lDividor) {
				mInputs[i][j] = true;
				lParity = !lParity;
				lValue -= lDividor;
			} else
				mInputs[i][j] = false;
		}
		mOutputs[i] = lParity;
	}
}


/*!
 *  \brief Runs the individual on the ParitySizeM fitness cases and returns the
 *    fraction of right outputs.
 *  \param inIndividual GP individual to evaluate; it is not modified.
 *  \param ioContext Evolutionary context of the evaluation; the input tokens'
 *    values for this thread are set through it.
 *  \return A new Beagle::EC::FitnessSimple holding the number of right outputs
 *    divided by ParitySizeM, between 0 and 1.
 *  \throw Beagle::RunTimeException If an input token IN0 to IN3 is not in the
 *    primitive sets (from bindInput()), for example when a configuration file
 *    leaves it out of every set.
 */
Fitness::Handle ParityEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	GP::InputSlot lSlots[ParityFanInM];
	for(unsigned int j = 0; j < ParityFanInM; j++) lSlots[j] = bindInput(mInputNames[j], ioContext);
	unsigned int lGood = 0;
	for(unsigned int i = 0; i < ParitySizeM; i++) {
		for(unsigned int j = 0; j < ParityFanInM; j++) setValue(lSlots[j], mInputs[i][j], ioContext);
		Bool lResult;
		inIndividual.run(lResult, ioContext);
		if(lResult.getWrappedValue() == mOutputs[i].getWrappedValue()) lGood++;
	}
	double lFitness = double(lGood) / ParitySizeM;
	return new EC::FitnessSimple(lFitness);
}
