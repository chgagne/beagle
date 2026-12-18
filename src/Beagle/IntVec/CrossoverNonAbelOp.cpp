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
 *  \file   Beagle/IntVec/CrossoverNonAbelOp.cpp
 *  \brief  Source code of class IntVec::CrossoverNonAbelOp.
 *  \author Francois-Michel De Rainville
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <sstream>
#include <string>


/*!
 *  \brief Constructs a non-Abelian crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
Beagle::IntVec::CrossoverNonAbelOp::CrossoverNonAbelOp(std::string inMatingPbName,
                                                       std::string inName) :
	EC::CrossoverOp(inMatingPbName, inName)
{ }


/*!
 *  \brief Registers the mating probability with the default 0.3.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Registers the key given to the constructor (Double, default 0.3), or takes
 *  the existing entry, then calls Beagle::EC::CrossoverOp::registerParams().
 */
void Beagle::IntVec::CrossoverNonAbelOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual non-Abel group crossover pb.",
			"Double",
			"0.3",
			"IntVec non-Abel group crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	EC::CrossoverOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Replaces two permutations by the offspring of the non-Abelian crossover.
 *  \param ioIndiv1 First parent, replaced by the first offspring.
 *  \param ioContext1 Context of the first individual; its logger is used.
 *  \param ioIndiv2 Second parent, replaced by the second offspring.
 *  \param ioContext2 Context of the second individual; not used.
 *  \return False if one individual has no genotype; true otherwise.
 *  \throw Beagle::RunTimeException If a value of a genotype is not a valid
 *    index into the other genotype of the pair (checked before any change).
 *
 *  Crosses each pair of genotypes present in both individuals, as described in
 *  the class description.
 */
bool Beagle::IntVec::CrossoverNonAbelOp::mate(Beagle::Individual&               ioIndiv1,
                                              [[maybe_unused]] Beagle::Context& ioContext1,
                                              Beagle::Individual&               ioIndiv2,
                                              Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (before integer vector non-Abel group crossover): " << ioIndiv1 << "," << ioIndiv2);

	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		IntVec::IntegerVector::Handle lIndividual1 = castHandleT<IntegerVector>(ioIndiv1[i]);
		IntVec::IntegerVector::Handle lIndividual2 = castHandleT<IntegerVector>(ioIndiv2[i]);

		std::vector<int> lInd1Copy(*lIndividual1);
		std::vector<int> lInd2Copy(*lIndividual2);
		unsigned int     lSize = minOf<unsigned int>(lIndividual1->size(), lIndividual2->size());
		for(unsigned int j = 0; j < lSize; ++j) {
			const int lValue1 = (*lIndividual1)[j];
			const int lValue2 = (*lIndividual2)[j];
			if((lValue1 < 0) || ((unsigned int)lValue1 >= lInd2Copy.size()) || (lValue2 < 0) || ((unsigned int)lValue2 >= lInd1Copy.size())) {
				std::ostringstream lOSS;
				lOSS << "IntVec::CrossoverNonAbelOp: the values of each integer vector are used as ";
				lOSS << "indices into the other one, but value " << ((lValue1 < 0) || ((unsigned int)lValue1 >= lInd2Copy.size()) ? lValue1 : lValue2);
				lOSS << " is out of range";
				throw Beagle_RunTimeExceptionM(lOSS.str());
			}
		}
		for(unsigned int j = 0; j < lSize; ++j) {
			(*lIndividual1)[j] = lInd2Copy[(*lIndividual1)[j]];
			(*lIndividual2)[j] = lInd1Copy[(*lIndividual2)[j]];
		}
	}

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (after IntVec non-Abel group crossover): " << ioIndiv1 << "," << ioIndiv2);

	return true;
	Beagle_StackTraceEndM();
}
