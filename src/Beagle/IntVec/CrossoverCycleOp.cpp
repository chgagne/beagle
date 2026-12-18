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
 *  \file   Beagle/IntVec/CrossoverCycleOp.cpp
 *  \brief  Source code of class IntVec::CrossoverCycleOp.
 *  \author Francois-Michel De Rainville
 */

#include "Beagle/IntVec.hpp"

#include <algorithm>
#include <sstream>
#include <string>

/*!
 *  \typedef CCXMap
 *  \brief Hash map (or `std::map`) from a value to its position, used by the cycle crossover.
 */
#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP) // std::tr1::unordered_map
#include <tr1/unordered_map>
typedef std::tr1::unordered_map<int, int> CCXMap;
#elif defined(BEAGLE_HAVE_UNORDERED_MAP)  // std::unordered_map
#include <unordered_map>
typedef std::unordered_map<int, int> CCXMap;
#elif defined(BEAGLE_HAVE_STD_HASHMAP)   // std::hash_map
#include <hash_map>
typedef std::hash_map<int, int> CCXMap;
#elif defined(BEAGLE_HAVE_STDEXT_HASHMAP)  // stdext::hash_map
#include <hash_map>
typedef stdext::hash_map<int, int> CCXMap;
#elif defined(BEAGLE_HAVE_GNUCXX_HASHMAP)  // __gnu_cxx::hash_map
#include <ext/hash_map>
typedef __gnu_cxx::hash_map<int, int> CCXMap;
#else           // std::map
#include <map>
typedef std::map<int, int> CCXMap;
#endif


/*!
 *  \brief Constructs a cycle crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
Beagle::IntVec::CrossoverCycleOp::CrossoverCycleOp(std::string inMatingPbName,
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
void Beagle::IntVec::CrossoverCycleOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual cycle crossover pb.",
			"Double",
			"0.3",
			"IntVec cycle crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	CrossoverOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces two permutations by the offspring of the cycle crossover.
 *  \param ioIndiv1 First parent, replaced by the first offspring.
 *  \param ioContext1 Context of the first individual; its logger is used.
 *  \param ioIndiv2 Second parent, replaced by the second offspring.
 *  \param ioContext2 Context of the second individual; not used.
 *  \return False if one individual has no genotype; true otherwise, even when
 *    the offspring equal their parents.
 *  \throw Beagle::RunTimeException If, while a cycle is followed, a value of the
 *    second genotype is missing from the first one (the genotypes are not
 *    permutations of the same values).
 *
 *  Crosses each pair of genotypes present in both individuals, as described in
 *  the class description. The positions of the first parent's values, and
 *  offspring 1 while it is built, are kept in maps from value to position
 *  (CCXMap); offspring 2 is built in a vector. Pairs of empty genotypes are
 *  left unchanged.
 */
bool Beagle::IntVec::CrossoverCycleOp::mate(Beagle::Individual&               ioIndiv1,
                                            [[maybe_unused]] Beagle::Context& ioContext1,
                                            Beagle::Individual&               ioIndiv2,
                                            Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (before integer vector cycle crossover): " << ioIndiv1 << ", " << ioIndiv2);

	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		IntVec::IntegerVector::Handle lIndividual1 = castHandleT<IntegerVector>(ioIndiv1[i]);
		IntVec::IntegerVector::Handle lIndividual2 = castHandleT<IntegerVector>(ioIndiv2[i]);

		unsigned int lSize = minOf<unsigned int>(lIndividual1->size(), lIndividual2->size());
		if(lSize == 0) continue;
		CCXMap lParent1;
		for(unsigned int j = 0; j < lSize; ++j) {
			lParent1.insert(std::make_pair((*lIndividual1)[j], j));
		}
		CCXMap           lChild1;
		std::vector<int> lChild2(lSize);

		// i = 1, X'_i = X_i
		lChild1.insert(std::make_pair((*lIndividual1)[0], 0));
		lChild2[0] = (*lIndividual2)[0];
		// Search for Y_i in X
		CCXMap::const_iterator lParent1Iter = lParent1.find((*lIndividual2)[0]);
		// Continue until Y_i is present in X'_i (a cycle)
		while(true) {
			if(lParent1Iter == lParent1.end()) {
				std::ostringstream lOSS;
				lOSS << "IntVec::CrossoverCycleOp: the integer vectors must be permutations of the same values, ";
				lOSS << "but a value of the second one is missing from the first one";
				throw Beagle_RunTimeExceptionM(lOSS.str());
			}
			if(lChild1.find(lParent1Iter->first) != lChild1.end()) break;
			// Insert Y_i at X_i
			lChild1.insert(std::make_pair(lParent1Iter->first, lParent1Iter->second));
			// The two childs are symetric
			lChild2[lParent1Iter->second] = (*lIndividual2)[lParent1Iter->second];
			// Search for Y_i in X, set i at the index of Y_i in X
			lParent1Iter = lParent1.find((*lIndividual2)[lParent1Iter->second]);
		}
		// Complete the childs by swapping what is not contained in the cycle
		CCXMap lChild1Copy(lChild1.begin(), lChild1.end());
		for(unsigned int j = 0; j < lSize; ++j) {
			if(lChild1Copy.find((*lIndividual1)[j]) == lChild1Copy.end()) {
				lChild1.insert(std::make_pair((*lIndividual2)[j], j));
				lChild2[j] = (*lIndividual1)[j];
			}
		}
		// Transfer childs in lIndividuals
		for(CCXMap::const_iterator lChildIter = lChild1.begin(); lChildIter != lChild1.end(); ++lChildIter) {
			(*lIndividual1)[lChildIter->second] = lChildIter->first;
			(*lIndividual2)[lChildIter->second] = lChild2[lChildIter->second];
		}
	}

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (after integer vector cycle crossover): " << ioIndiv1 << ", " << ioIndiv2;);

	return true;
	Beagle_StackTraceEndM();
}
