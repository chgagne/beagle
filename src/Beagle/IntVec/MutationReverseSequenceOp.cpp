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
 *  \file   Beagle/IntVec/MutationReverseSequenceOp.cpp
 *  \brief  Source code of class IntVec::MutationReverseSequenceOp.
 *  \author Francois-Michel De Rainville
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a reverse sequence mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::MutationReverseSequenceOp::MutationReverseSequenceOp(std::string inMutationPbName, std::string inName) :
	EC::MutationOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Reverses a random section of each genotype of the individual.
 *  \param ioIndividual Individual to mutate; its genotypes must implement
 *    getSize() and swap(); empty genotypes are skipped.
 *  \param ioContext Evolutionary context; its system's randomizer and logger
 *    are used.
 *  \return True if a section of at least two elements was reversed in at least
 *    one genotype.
 */
bool IntVec::MutationReverseSequenceOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	bool        lMutated = false;
	Randomizer& lRandom = ioContext.getSystem().getRandomizer();
	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		if(ioIndividual[i]->getSize() == 0) continue;
		bool lGenotypeMutated = false;

		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Reversing a sequence of the " << uint2ordinal(i + 1) << " individual's genotype");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"The individual's genotype before reverse sequence mutation: " << *ioIndividual[i]);

		unsigned int a = lRandom.rollInteger(0, ioIndividual[i]->getSize() - 1);
		unsigned int b = lRandom.rollInteger(0, ioIndividual[i]->getSize() - 1);
		if(a > b) std::swap(a, b);
		if(a != b) lGenotypeMutated = true;
		while(a < b)
			ioIndividual[i]->swap(a++, b--);

		lMutated = lMutated || lGenotypeMutated;
		if(lGenotypeMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"A part of the individual's genotype has been reversed");
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"The individual's genotype after IntVec reverse sequence mutation: " << *ioIndividual[i]);
		} else {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The individual's genotype has not been mutated");
		}
	}
	return lMutated;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the individual mutation probability with the default 0.1.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Registers the key given to the constructor (Double, default 0.1), or takes
 *  the existing entry, then calls Beagle::EC::MutationOp::registerParams().
 */
void IntVec::MutationReverseSequenceOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual reverse sequence mutation prob.",
			"Double",
			"0.1",
			"Reverse sequence mutation probability for each IntVec individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.1), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}
