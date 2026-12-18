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
 *  \file   Beagle/IntVec/CrossoverPMXOp.cpp
 *  \brief  Source code of class IntVec::CrossoverPMXOp.
 *  \author Francois-Michel De Rainville
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <string>
#include <vector>

/*!
 *  \brief Constructs a partially matched crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
Beagle::IntVec::CrossoverPMXOp::CrossoverPMXOp(std::string inMatingPbName,
                                               std::string inName) :
	EC::CrossoverOp(inMatingPbName, inName)
{ }


/*!
 *  \brief Replaces two permutations by the offspring of the partially matched crossover.
 *  \param ioIndiv1 First parent, replaced by the first offspring.
 *  \param ioContext1 Context of the first individual; its randomizer and logger
 *    are used.
 *  \param ioIndiv2 Second parent, replaced by the second offspring.
 *  \param ioContext2 Context of the second individual; not used.
 *  \return False if one individual has no genotype; true otherwise.
 *
 *  Crosses each pair of genotypes present in both individuals, as described in
 *  the class description.
 */
bool Beagle::IntVec::CrossoverPMXOp::mate(Beagle::Individual& ioIndiv1,
                                          Beagle::Context&    ioContext1,
                                          Beagle::Individual& ioIndiv2,
                                          Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (before integer vector partially matched crossover): " << ioIndiv1 << ", " << ioIndiv2);

	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		IntVec::IntegerVector::Handle lIndividual1 = castHandleT<IntegerVector>(ioIndiv1[i]);
		IntVec::IntegerVector::Handle lIndividual2 = castHandleT<IntegerVector>(ioIndiv2[i]);

		const std::vector<int> lParent1(lIndividual1->begin(), lIndividual1->end());
		const std::vector<int> lParent2(lIndividual2->begin(), lIndividual2->end());

		unsigned int lSize = minOf<unsigned int>(lIndividual1->size(), lIndividual2->size());
		if(lSize == 0) continue;
		unsigned int a = ioContext1.getSystem().getRandomizer().rollInteger(0, lSize - 1);
		unsigned int b = ioContext1.getSystem().getRandomizer().rollInteger(0, lSize - 1);
		if(a > b) { std::swap(a, b); }

		// Goldberg and Lingle's PMX: each child takes the section [a, b] of the other
		// parent at the same positions. Outside the section, a child keeps its own
		// parent's value, unless that value is already in the copied section; then
		// the mapping section value -> own parent's value at the same position is
		// followed until the value is not in the section. On permutations the chain
		// is at most b-a+1 steps long; the bound only guards other vectors.
		for(unsigned int j = a; j <= b; ++j) {
			(*lIndividual1)[j] = lParent2[j];
			(*lIndividual2)[j] = lParent1[j];
		}
		for(unsigned int k = 0; k < lSize; ++k) {
			if((k >= a) && (k <= b)) continue;
			int lValue1 = lParent1[k];
			int lValue2 = lParent2[k];
			for(unsigned int lStep = 0; lStep <= (b - a); ++lStep) {
				bool lFound = false;
				for(unsigned int j = a; j <= b; ++j) {
					if(lParent2[j] == lValue1) {
						lValue1 = lParent1[j];
						lFound = true;
						break;
					}
				}
				if(!lFound) break;
			}
			for(unsigned int lStep = 0; lStep <= (b - a); ++lStep) {
				bool lFound = false;
				for(unsigned int j = a; j <= b; ++j) {
					if(lParent1[j] == lValue2) {
						lValue2 = lParent2[j];
						lFound = true;
						break;
					}
				}
				if(!lFound) break;
			}
			(*lIndividual1)[k] = lValue1;
			(*lIndividual2)[k] = lValue2;
		}
	}

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (after integer vector partially matched crossover): " << ioIndiv1 << ", " << ioIndiv2);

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
void Beagle::IntVec::CrossoverPMXOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription("Individual partially matched crossover pb.",
		                                   "Double",
		                                   "0.3",
		                                   "Integer vector partially matched crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	EC::CrossoverOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}
