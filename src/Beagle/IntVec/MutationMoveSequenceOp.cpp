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
 *  \file   Beagle/IntVec/MutationMoveSequenceOp.cpp
 *  \brief  Source code of class IntVec::MutationMoveSequenceOp.
 *  \author Francois-Michel De Rainville
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a move sequence mutation operator.
 *  \param inMutationPbName Register key of the individual mutation probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::MutationMoveSequenceOp::MutationMoveSequenceOp(std::string inMutationPbName,
                                                       std::string inName) :
	EC::MutationOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Moves a random section of each genotype of the individual to a random place.
 *  \param ioIndividual Individual to mutate; its genotypes must implement
 *    getSize() and swap(); empty genotypes are skipped.
 *  \param ioContext Evolutionary context; its system's randomizer and logger
 *    are used.
 *  \return True if a section moved in at least one genotype.
 *
 *  See the class description for the algorithm.
 */
bool IntVec::MutationMoveSequenceOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	bool lMutated = false;

	for(unsigned int i = 0; i < ioIndividual.size(); i++) {
		if(ioIndividual[i]->getSize() == 0) continue;
		bool lGenotypeMutated = false;
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Moving a section of the " << uint2ordinal(i + 1) << " individual's genotype");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"The individual's genotype before IntVec move sequence mutation: " << *ioIndividual[i]);

		unsigned int a = ioContext.getSystem().getRandomizer().rollInteger(0, ioIndividual[i]->getSize() - 1);
		unsigned int b = ioContext.getSystem().getRandomizer().rollInteger(0, ioIndividual[i]->getSize() - 1);
		if(a > b) std::swap(a, b);
		unsigned int c = ioContext.getSystem().getRandomizer().rollInteger(0, ioIndividual[i]->getSize() - (b - a) - 1);
		//If c > a then rotate X X X A Y Y Y B Z Z C X X X --> X X X Z Z C A Y Y Y B X X X
		//ElseIf c < a then rotate X X X C Y Y Y A Z Z B X X X --> X X X A Z Z B C Y Y Y X X X
		//Else c == a then no mutation occurs since A Z Z B rotate wth itself
		if(c > a) {
			lGenotypeMutated = true;
			unsigned int lFirst = a, lMiddle = b + 1, lLast = b - a + c + 1, lNext = lMiddle;
			while(lFirst != lNext) {
				ioIndividual[i]->swap(lFirst++, lNext++);
				if(lNext == lLast)
					lNext = lMiddle;
				else if(lFirst == lMiddle)
					lMiddle = lNext;
			}
		} else if(c < a) {
			lGenotypeMutated = true;
			unsigned int lFirst = c, lMiddle = a, lLast = b + 1, lNext = lMiddle;
			while(lFirst != lNext) {
				ioIndividual[i]->swap(lFirst++, lNext++);
				if(lNext == lLast)
					lNext = lMiddle;
				else if(lFirst == lMiddle)
					lMiddle = lNext;
			}
		}

		lMutated = lMutated || lGenotypeMutated;
		if(lGenotypeMutated) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"A section of the individual's genotype has been moved");
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"The individual's genotype after IntVec move sequence mutation: " << *ioIndividual[i]);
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
void IntVec::MutationMoveSequenceOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual move sequence mutation prob.",
			"Double",
			"0.1",
			"Move sequence mutation probability for each IntVec individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.1), lDescription));
	}
	EC::MutationOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}
