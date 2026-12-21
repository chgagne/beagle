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
 *  \file   Beagle-Examples/multiplexer/MultiplexerBatchEvalOp.cpp
 *  \brief  Implementation of the class MultiplexerBatchEvalOp.
 *  \author Christian Gagne
 */

#include "Beagle/GP.hpp"
#include "MultiplexerBatchEvalOp.hpp"

#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs the operator, named `MultiplexerEvalOp` (the name
 *    `beagle.conf` uses).
 */
MultiplexerBatchEvalOp::MultiplexerBatchEvalOp() :
	GP::EvaluationOp("MultiplexerEvalOp"),
	mOutputs(0)
{ }


/*!
 *  \brief Builds the truth table of the 11-multiplexer as batch columns.
 *  \param ioSystem Evolutionary system.
 *
 *  See the class description for the layout.
 */
void MultiplexerBatchEvalOp::init(System& ioSystem)
{
	Beagle_LogInfoM(
		ioSystem.getLogger(),
		"Configuring the Boolean 11-multiplexer problem (batch evaluation)");
	GP::EvaluationOp::init(ioSystem);
	static const char* const       lNames[11] = {"A0", "A1", "A2", "D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7"};
	std::vector<std::vector<bool>> lInputs(11, std::vector<bool>(2048));
	std::vector<bool>              lOutputs(2048);
	for(unsigned int i = 0; i < 2048; ++i) {
		for(unsigned int j = 0; j < 11; ++j) lInputs[j][i] = ((i >> (10 - j)) & 1u) != 0;
		unsigned int lIndexOutput = 3;
		if(lInputs[0][i]) lIndexOutput += 1;
		if(lInputs[1][i]) lIndexOutput += 2;
		if(lInputs[2][i]) lIndexOutput += 4;
		lOutputs[i] = lInputs[lIndexOutput][i];
	}
	mData.clear();
	for(unsigned int j = 0; j < 11; ++j) mData.addColumn(lInputs[j], lNames[j]);
	mOutputs = mData.addColumn(lOutputs);
}


/*!
 *  \brief Runs the program once on the 2048 cases and returns the fraction of right
 *    outputs.
 *  \param inIndividual Individual to evaluate; its tree 0 returns a Beagle::GP::BitBatch.
 *  \param ioContext Evolutionary context.
 *  \return A new Beagle::EC::FitnessSimple holding the fraction of the 2048 cases
 *    for which the program's output is right.
 */
Fitness::Handle MultiplexerBatchEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	unsigned int lNbGood = 0;
	runChunks(inIndividual, ioContext, mData,
	          [&](const GP::BitBatch& inResult, unsigned int inChunk, unsigned int inCount) {
				  lNbGood += GP::countEqual(inResult, mData.getChunk(mOutputs, inChunk), inCount);
			  });
	double lFitness = double(lNbGood) / 2048.;
	return new EC::FitnessSimple(lFitness);
}
