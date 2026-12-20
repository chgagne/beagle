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
 *  \file   Beagle-Examples/parity/ParityFastEvalOp.cpp
 *  \brief  Implementation of the class ParityFastEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 */

#include "Beagle/GP.hpp"
#include "ParityFastEvalOp.hpp"

#include <cmath>


using namespace Beagle;
using namespace std;

/*!
 *  \brief Constructs the operator, named `ParityEvalOp`; init() builds its
 *    tables.
 */
ParityFastEvalOp::ParityFastEvalOp() :
	GP::EvaluationOp("ParityEvalOp") // Use this name to ensure .conf files can be read by either parity or parity_fast
{ }


/*!
 *  \brief Initializes the base operator, then builds the packed input and output
 *    words.
 *  \param ioSystem Evolutionary system; its logger receives the problem size
 *    (info level) and the number of words (trace level).
 *
 *  Computes `mParityRows` and `mNumInts`, then fills `mInputs` and `mOutputs`
 *  with the bit patterns given in the class description.
 */
void ParityFastEvalOp::init(System& ioSystem)
{
	mParityRows = 1;
	for(unsigned int i = 0; i < ParitySizeM; ++i) {
		mParityRows *= 2;
	}

	Beagle_LogInfoM(
		ioSystem.getLogger(),
		string("Compiled for the even-") + uint2str(ParitySizeM) + "-parity problem" +
			" (with " + uint2str(mParityRows) + " rows in the truth-table)");

	GP::EvaluationOp::init(ioSystem);

	// Number of 32-bit words per input: ceil(rows / 32)
	mNumInts = mParityRows / 32 + ((mParityRows % 32) > 0);
	Beagle_LogTraceM(
		ioSystem.getLogger(),
		string("Using ") + uint2str(mNumInts) + " int(s) to store inputs");

	// Allocate space for inputs and outputs
	mInputs.resize(ParitySizeM);
	for(unsigned int i = 0; i < ParitySizeM; ++i) {
		mInputs[i].resize(mNumInts);
	}
	mOutputs.resize(mNumInts);

	// Set inputs
	for(unsigned int i = 0; i < ParitySizeM; ++i) {
		for(unsigned int j = 0; j < mNumInts; ++j) {
			switch(i + 1) {
				case 1:
					mInputs[i][j] = 0x55555555;
					break;
				case 2:
					mInputs[i][j] = 0x33333333;
					break;
				case 3:
					mInputs[i][j] = 0x0F0F0F0F;
					break;
				case 4:
					mInputs[i][j] = 0x00FF00FF;
					break;
				case 5:
					mInputs[i][j] = 0x0000FFFF;
					break;
				default: // i.e. six and above
					unsigned int lNumSet = 1;
					for(unsigned int k = 0; k < i - 4; ++k) {
						lNumSet *= 2;
					}
					if(j % lNumSet < lNumSet / 2)
						mInputs[i][j] = 0x00000000;
					else
						mInputs[i][j] = 0xFFFFFFFF;
			}
		}
	}

	// Display inputs
	/*
	std::cerr.setf(std::ios::showbase);
	std::cerr << "\n";
	for (unsigned int i=0; i<ParitySizeM; ++i) {
	  std::string lName = "IN";
	  lName += uint2str(i);
	  std::cerr << lName << std::endl;
	  for (unsigned int j=0; j<mNumInts; ++j) {
	    std::cerr << dec << j << ": " << std::hex << mInputs[i][j] << std::endl;
	  }
	}
	*/

	// Set outputs
	for(unsigned int j = 0; j < mNumInts; ++j) {
		unsigned int lOutput = mInputs[0][j];
		for(unsigned int i = 1; i < ParitySizeM; ++i) {
			lOutput = lOutput ^ mInputs[i][j];
		}
		lOutput = ~lOutput;
		mOutputs[j] = lOutput;
	}

	// Display outputs
	/*
	std::cerr << "OUT\n";
	for (unsigned int j=0; j<mNumInts; ++j) {
	  std::cerr << dec << j << ": " << std::hex << mOutputs[j] << std::endl;
	}
	*/
}


/*!
 *  \brief Runs the individual once per word of fitness cases and returns the
 *    fraction of right outputs.
 *  \param inIndividual GP individual to evaluate; its trees must return
 *    Beagle::Int. It is not modified.
 *  \param ioContext Evolutionary context of the evaluation; the input tokens'
 *    values for this thread are set through it.
 *  \return A new Beagle::EC::FitnessSimple holding the number of right outputs
 *    divided by the number of cases, between 0 and 1.
 *  \throw Beagle::RunTimeException If an input token IN0 to IN3 is not in the
 *    primitive sets (from bindInput()).
 *
 *  The algorithm is given in the class description.
 */
Fitness::Handle ParityFastEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	// Inputs bound once per evaluation (GP::InputSlot), then set by slot.
	GP::InputSlot lSlots[ParitySizeM];
	for(unsigned int i = 0; i < ParitySizeM; i++) lSlots[i] = bindInput(std::string("IN") + uint2str(i), ioContext);
	unsigned int lGood = 0;
	for(unsigned int j = 0; j < mNumInts; ++j) {
		// Set inputs
		for(unsigned int i = 0; i < ParitySizeM; i++) setValue(lSlots[i], mInputs[i][j], ioContext);

		// Evaluate individual
		Int lResult;
		inIndividual.run(lResult, ioContext);
		//std::cerr << "\n\nRESULT " << dec << j << ": " << hex << lResult.getWrappedValue() << "\n";

		// Count the right outputs among the valid bits of this word
		unsigned int lTermK;
		if((mParityRows - 32 * j) >= 32)
			lTermK = 32;
		else
			lTermK = mParityRows % 32;

		unsigned int lMask = 1;
		for(unsigned int k = 0; k < lTermK; ++k) {
			lGood += ((~(lResult ^ mOutputs[j])) & lMask) > 0;
			lMask = lMask << 1;
		}
	}
	double lFitness = double(lGood) / mParityRows;
	return new EC::FitnessSimple(lFitness);
	Beagle_StackTraceEndM();
}
