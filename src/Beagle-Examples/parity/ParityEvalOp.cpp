/*
 *  Even-4 parity (parity):
 *  A GP example using ADFs with Open BEAGLE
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
 *  \file   Beagle-Examples/parity/ParityEvalOp.cpp
 *  \brief  Implementation of the class ParityEvalOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Marc Parizeau <parizeau@gel.ulaval.ca>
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
 *    even parity.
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
 *    primitive sets (from setValue()), for example when a configuration file
 *    leaves it out of every set.
 */
Fitness::Handle ParityEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	unsigned int lGood = 0;
	for(unsigned int i = 0; i < ParitySizeM; i++) {
		for(unsigned int j = 0; j < ParityFanInM; j++) {
			std::string lName = "IN";
			lName += uint2str(j);
			setValue(lName, mInputs[i][j], ioContext);
		}
		Bool lResult;
		inIndividual.run(lResult, ioContext);
		if(lResult.getWrappedValue() == mOutputs[i].getWrappedValue()) lGood++;
	}
	double lFitness = double(lGood) / ParitySizeM;
	return new EC::FitnessSimple(lFitness);
}
