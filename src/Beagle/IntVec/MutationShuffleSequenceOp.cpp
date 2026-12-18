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
 *  \file   Beagle/IntVec/MutationShuffleSequenceOp.cpp
 *  \brief  Source code of class IntVec::MutationShuffleSequenceOp.
 *  \author Francois-Michel De Rainville
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <string>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs a shuffle sequence mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::MutationShuffleSequenceOp::MutationShuffleSequenceOp(std::string inMutationPbName,
                                                             std::string inName) :
	EC::MutationOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Registers the individual mutation probability with the default 0.1.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Registers the key given to the constructor (Double, default 0.1), or takes
 *  the existing entry, then calls Beagle::EC::MutationOp::registerParams().
 */
void IntVec::MutationShuffleSequenceOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual shuffle sequence mutation prob.",
			"Double",
			"0.1",
			"Shuffle sequence mutation probability for each IntVec individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.1), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Shuffles a random section of each integer vector of the individual.
 *  \param ioIndividual Individual to mutate; every genotype must be a
 *    Beagle::IntVec::IntegerVector; empty ones are skipped.
 *  \param ioContext Evolutionary context; its system's randomizer and logger
 *    are used.
 *  \return True if the section of at least one genotype changed.
 *
 *  See the class description for the algorithm.
 */
bool IntVec::MutationShuffleSequenceOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	bool lMutated = false;

	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		if(ioIndividual[i]->getSize() == 0) continue;
		bool lGenotypeMutated = false;
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Shuffling a section of the " << uint2ordinal(i + 1) << " individual's genotype");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"The individual's genotype before IntVec shuffle sequence mutation: " << *ioIndividual[i]);

		unsigned int a = ioContext.getSystem().getRandomizer().rollInteger(0, ioIndividual[i]->getSize() - 1);
		unsigned int b = ioContext.getSystem().getRandomizer().rollInteger(0, ioIndividual[i]->getSize() - 1);
		if(a > b) std::swap(a, b);
		IntVec::IntegerVector& lVector = castObjectT<IntVec::IntegerVector&>(*ioIndividual[i]);
		const std::vector<int> lBefore(lVector.begin() + a, lVector.begin() + b + 1);
		for(unsigned int j = a; j <= b; ++j) {
			unsigned int lRndIndex = ioContext.getSystem().getRandomizer().rollInteger(a, b);
			ioIndividual[i]->swap(j, lRndIndex);
		}
		if(!std::equal(lBefore.begin(), lBefore.end(), lVector.begin() + a)) lGenotypeMutated = true;

		lMutated = lMutated || lGenotypeMutated;
		if(lGenotypeMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The individual's genotype has been shuffle mutated");
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"The individual's genotype after IntVec shuffle sequence mutation: " << *ioIndividual[i]);
		} else {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The individual's genotype has not been mutated");
		}
	}
	return lMutated;
	Beagle_StackTraceEndM();
}
