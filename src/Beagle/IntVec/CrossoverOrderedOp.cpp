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
 *  \file   Beagle/IntVec/CrossoverOrderedOp.cpp
 *  \brief  Source code of class IntVec::CrossoverOrderedOp.
 *  \author Francois-Michel De Rainville
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace
{

/*!
 *  \brief Throws unless the first \p inSize values of \p inVector are a permutation of 0 to \p inSize - 1.
 *  \param inVector Integer vector to check.
 *  \param inSize Number of values checked, at most the size of \p inVector.
 *  \param inOpName Name of the crossover, for the message.
 *  \throw Beagle::RunTimeException If a value is outside [0, \p inSize) or
 *    appears twice: the crossover uses the values as indices.
 */
void checkPermutation(const Beagle::IntVec::IntegerVector& inVector, unsigned int inSize, const std::string& inOpName)
{
	std::vector<bool> lSeen(inSize, false);
	for(unsigned int j = 0; j < inSize; ++j) {
		const int lValue = inVector[j];
		if((lValue < 0) || ((unsigned int)lValue >= inSize) || lSeen[lValue]) {
			std::ostringstream lOSS;
			lOSS << inOpName << ": the integer vectors must be permutations of 0 to " << inSize;
			lOSS << " - 1, but value " << lValue << " is out of range or repeated";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		lSeen[lValue] = true;
	}
}

} // namespace


/*!
 *  \brief Constructs an order crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
Beagle::IntVec::CrossoverOrderedOp::CrossoverOrderedOp(std::string inMatingPbName, std::string inName) :
	EC::CrossoverOp(inMatingPbName, inName)
{ }


/*!
 *  \brief Replaces two permutations by the offspring of the order crossover.
 *  \param ioIndiv1 First parent, replaced by the first offspring.
 *  \param ioContext1 Context of the first individual; its randomizer and logger
 *    are used.
 *  \param ioIndiv2 Second parent, replaced by the second offspring.
 *  \param ioContext2 Context of the second individual; not used.
 *  \return False if one individual has no genotype; true otherwise.
 *  \throw Beagle::RunTimeException If the first \e n values of a genotype, \e n
 *    the smaller size of the pair, are not a permutation of 0 to \e n - 1.
 *
 *  Crosses each pair of genotypes present in both individuals, as described in
 *  the class description. Pairs of empty genotypes are left unchanged.
 */
bool Beagle::IntVec::CrossoverOrderedOp::mate(Beagle::Individual& ioIndiv1,
                                              Beagle::Context&    ioContext1,
                                              Beagle::Individual& ioIndiv2,
                                              Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (before IntVec ordered crossover): " << ioIndiv1 << ", " << ioIndiv2);

	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		IntVec::IntegerVector::Handle lIndividual1 = castHandleT<IntegerVector>(ioIndiv1[i]);
		IntVec::IntegerVector::Handle lIndividual2 = castHandleT<IntegerVector>(ioIndiv2[i]);

		unsigned int lSize = minOf<unsigned int>(lIndividual1->size(), lIndividual2->size());
		if(lSize == 0) continue;
		checkPermutation(*lIndividual1, lSize, "IntVec::CrossoverOrderedOp");
		checkPermutation(*lIndividual2, lSize, "IntVec::CrossoverOrderedOp");
		unsigned int a = ioContext1.getSystem().getRandomizer().rollInteger(0, lSize - 1);
		unsigned int b = ioContext1.getSystem().getRandomizer().rollInteger(0, lSize - 1);

		if(a > b) { std::swap(a, b); }
		bool* lHoleSet1 = new bool[lSize];
		bool* lHoleSet2 = new bool[lSize];
		for(unsigned int j = 0; j < lSize; ++j) {
			if(j < a || j > b) {
				lHoleSet1[(*lIndividual2)[j]] = false;
				lHoleSet2[(*lIndividual1)[j]] = false;
			} else {
				lHoleSet1[(*lIndividual2)[j]] = true;
				lHoleSet2[(*lIndividual1)[j]] = true;
			}
		}
		std::vector<unsigned int> lChild1(lSize);
		std::vector<unsigned int> lChild2(lSize);
		unsigned int              k1 = b + 1, k2 = b + 1;
		for(unsigned int j = 0; j < lSize; ++j) {
			if(!lHoleSet1[(*lIndividual1)[(j + b + 1) % lSize]]) {
				lChild1[k1 % lSize] = (*lIndividual1)[(j + b + 1) % lSize];
				++k1;
			}

			if(!lHoleSet2[(*lIndividual2)[(j + b + 1) % lSize]]) {
				lChild2[k2 % lSize] = (*lIndividual2)[(j + b + 1) % lSize];
				++k2;
			}
		}
		// Transfer the child in the ouput individuals
		for(unsigned int j = 0; j < lSize; ++j) {
			if(j < a || j > b) {
				(*lIndividual1)[j] = lChild1[j];
				(*lIndividual2)[j] = lChild2[j];
			} else {
				std::swap((*lIndividual1)[j], (*lIndividual2)[j]);
			}
		}

		delete[] lHoleSet1;
		delete[] lHoleSet2;
	}

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (after IntVec ordered crossover): " << ioIndiv1 << ", " << ioIndiv2);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the mating probability with the default 0.3.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Registers the key given to the constructor (Double, default 0.3), or takes
 *  the existing entry, then calls Beagle::EC::CrossoverOp::registerParams().
 */
void Beagle::IntVec::CrossoverOrderedOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription("Individual ordered crossover pb.",
		                                   "Double",
		                                   "0.3",
		                                   "IntVec ordered crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	CrossoverOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}
