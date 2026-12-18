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
 *  \file   Beagle/IntVec/CrossoverIndicesOp.cpp
 *  \brief  Source code of class IntVec::CrossoverIndicesOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <sstream>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs an indices crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
Beagle::IntVec::CrossoverIndicesOp::CrossoverIndicesOp(std::string inMatingPbName,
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
void Beagle::IntVec::CrossoverIndicesOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Indices int. crossover prob.",
			"Double",
			"0.3",
			"Indices integer vector crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	EC::CrossoverOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces two permutations by the offspring of the indices crossover.
 *  \param ioIndiv1 First parent, replaced by the first offspring.
 *  \param ioContext1 Context of the first individual; its randomizer and logger
 *    are used.
 *  \param ioIndiv2 Second parent, replaced by the second offspring.
 *  \param ioContext2 Context of the second individual; not used.
 *  \return False if one individual has no genotype; true otherwise.
 *  \throw Beagle::RunTimeException If an index fits in neither genotype, or is
 *    already placed in both; the genotypes may then be partly changed.
 *
 *  Crosses each pair of genotypes present in both individuals, as described in
 *  the class description; the genotypes must be permutations of indices.
 */
bool Beagle::IntVec::CrossoverIndicesOp::mate(Beagle::Individual& ioIndiv1,
                                              Beagle::Context&    ioContext1,
                                              Beagle::Individual& ioIndiv2,
                                              Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (before indices integer vector crossover): " << ioIndiv1 << ", " << ioIndiv2);

	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		IntVec::IntegerVector::Handle lIntVector1 = castHandleT<IntegerVector>(ioIndiv1[i]);
		std::deque<int>               lIntVecCopy1(lIntVector1->begin(), lIntVector1->end());
		std::vector<bool>             lSelected1(lIntVecCopy1.size(), false);
		IntVec::IntegerVector::Handle lIntVector2 = castHandleT<IntegerVector>(ioIndiv2[i]);
		std::deque<int>               lIntVecCopy2(lIntVector2->begin(), lIntVector2->end());
		std::vector<bool>             lSelected2(lIntVecCopy2.size(), false);
		const unsigned int            lSumSize = lIntVector1->size() + lIntVector2->size();
		unsigned int                  lCount1 = 0;
		unsigned int                  lCount2 = 0;
		while((lIntVecCopy1.empty() == false) || (lIntVecCopy2.empty() == false)) {
			// Get next selected index.
			unsigned int lSelectedIndex = 0;
			if(lIntVecCopy1.empty()) {
				lSelectedIndex = lIntVecCopy2.front();
				lIntVecCopy2.pop_front();
			} else if(lIntVecCopy2.empty()) {
				lSelectedIndex = lIntVecCopy1.front();
				lIntVecCopy1.pop_front();
			} else {
				if(ioContext1.getSystem().getRandomizer().rollInteger(0, lSumSize - 1) >= lIntVector1->size()) {
					lSelectedIndex = lIntVecCopy2.front();
					lIntVecCopy2.pop_front();
				} else {
					lSelectedIndex = lIntVecCopy1.front();
					lIntVecCopy1.pop_front();
				}
			}
			// Insert selected index in appropriate integer vector.
			if((lSelectedIndex >= lIntVector1->size()) || lSelected1[lSelectedIndex]) {
				if((lSelectedIndex >= lIntVector2->size()) || lSelected2[lSelectedIndex]) {
					std::ostringstream lOSS;
					lOSS << "IntVec::CrossoverIndicesOp: index " << int(lSelectedIndex);
					lOSS << " is out of range for both integer vectors, or appears more than twice";
					throw Beagle_RunTimeExceptionM(lOSS.str());
				}
				Beagle_AssertM(lCount2 < lIntVector2->size());
				(*lIntVector2)[lCount2++] = lSelectedIndex;
				lSelected2[lSelectedIndex] = true;
			} else if((lSelectedIndex >= lIntVector2->size()) || lSelected2[lSelectedIndex]) {
				Beagle_AssertM(lCount1 < lIntVector1->size());
				(*lIntVector1)[lCount1++] = lSelectedIndex;
				lSelected1[lSelectedIndex] = true;
			} else if(ioContext1.getSystem().getRandomizer().rollUniform(0.0, 1.0) >= 0.5) {
				Beagle_AssertM(lCount1 < lIntVector1->size());
				(*lIntVector1)[lCount1++] = lSelectedIndex;
				lSelected1[lSelectedIndex] = true;
			} else {
				Beagle_AssertM(lCount2 < lIntVector2->size());
				(*lIntVector2)[lCount2++] = lSelectedIndex;
				lSelected2[lSelectedIndex] = true;
			}
		}
	}

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (after indices integer vector crossover): " << ioIndiv1 << ", " << ioIndiv2);

	return true;
	Beagle_StackTraceEndM();
}
