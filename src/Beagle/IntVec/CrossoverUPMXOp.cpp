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
 *  \file   Beagle/IntVec/CrossoverUPMXOp.cpp
 *  \brief  Source code of class IntVec::CrossoverUPMXOp.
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
 *  \brief Constructs a uniform partially matched crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inDistribPbName Register key of the distribution probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
Beagle::IntVec::CrossoverUPMXOp::CrossoverUPMXOp(std::string inMatingPbName,
                                                 std::string inDistribPbName,
                                                 std::string inName) :
	EC::CrossoverOp(inMatingPbName, inName),
	mDistribProbaName(inDistribPbName)
{ }


/*!
 *  \brief Replaces two permutations by the offspring of the uniform partially matched crossover.
 *  \param ioIndiv1 First parent, replaced by the first offspring.
 *  \param ioContext1 Context of the first individual; its randomizer and logger
 *    are used.
 *  \param ioIndiv2 Second parent, replaced by the second offspring.
 *  \param ioContext2 Context of the second individual; not used.
 *  \return False if one individual has no genotype; true otherwise.
 *  \throw Beagle::RunTimeException If two genotypes of a pair differ in size,
 *    or if one is not a permutation of 0 to \e n - 1.
 *
 *  Crosses each pair of genotypes present in both individuals, as described in
 *  the class description.
 */
bool Beagle::IntVec::CrossoverUPMXOp::mate(Beagle::Individual& ioIndiv1,
                                           Beagle::Context&    ioContext1,
                                           Beagle::Individual& ioIndiv2,
                                           Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (before uniform partially matched crossover): " << ioIndiv1 << ", " << ioIndiv2);

	Randomizer&  lRandom = ioContext1.getSystem().getRandomizer();
	const double lDistribProba = mDistribProba->getWrappedValue();
	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		IntVec::IntegerVector* lIndividual1 = &castObjectT<IntegerVector&>(*ioIndiv1[i]);
		IntVec::IntegerVector* lIndividual2 = &castObjectT<IntegerVector&>(*ioIndiv2[i]);

		if(lIndividual1->size() != lIndividual2->size()) {
			std::ostringstream lOSS;
			lOSS << "IntVec::CrossoverUPMXOp: the integer vectors must have the same size, not ";
			lOSS << lIndividual1->size() << " and " << lIndividual2->size();
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}

		unsigned int lSize = lIndividual1->size();
		checkPermutation(*lIndividual1, lSize, "IntVec::CrossoverUPMXOp");
		checkPermutation(*lIndividual2, lSize, "IntVec::CrossoverUPMXOp");

		unsigned int* lPos1 = new unsigned int[lSize];
		unsigned int* lPos2 = new unsigned int[lSize];

		for(unsigned int j = 0; j < lSize; ++j) {
			lPos1[(*lIndividual1)[j]] = j;
			lPos2[(*lIndividual2)[j]] = j;
		}

		for(unsigned int j = 0; j < lSize; ++j) {
			const double lRndNum = lRandom.rollUniform();
			if(lRndNum <= lDistribProba) {
				// Keep track of the matched values
				int lTemp1 = (*lIndividual1)[j];
				int lTemp2 = (*lIndividual2)[j];
				// Swap the Matched values
				std::swap((*lIndividual1)[j], (*lIndividual1)[lPos1[lTemp2]]);
				std::swap((*lIndividual2)[j], (*lIndividual2)[lPos2[lTemp1]]);
				// Position bookkeeping
				std::swap(lPos1[lTemp1], lPos1[lTemp2]);
				std::swap(lPos2[lTemp1], lPos2[lTemp2]);
			}
		}

		delete[] lPos1;
		delete[] lPos2;
	}

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals mated (after uniform partially matched crossover): " << ioIndiv1 << ", " << ioIndiv2);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element and its optional attributes.
 *  \param inIter XML element of the operator.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the element is not named after the operator.
 *
 *  Reads `matingpb` and `distrpb`, the register keys of the two probabilities,
 *  and the legacy `mutdistribpb`, which wins over `distrpb` (see the class
 *  description). An absent attribute keeps the current key.
 */
void Beagle::IntVec::CrossoverUPMXOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMatingProbaReadName = inIter->getAttribute("matingpb");
	if(lMatingProbaReadName.empty() == false) mMatingProbaName = lMatingProbaReadName;
	std::string lDistribProbaReadName = inIter->getAttribute("distrpb");
	if(lDistribProbaReadName.empty() == false) mDistribProbaName = lDistribProbaReadName;
	// For backward compatibility, accept ancient name "mutdistribpb"
	std::string lDistribProbaReadNameLegacy = inIter->getAttribute("mutdistribpb");
	if(lDistribProbaReadNameLegacy.empty() == false) mDistribProbaName = lDistribProbaReadNameLegacy;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the mating and distribution probabilities.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mating probability key (Double, default 0.3), calls
 *  Beagle::EC::CrossoverOp::registerParams(), then registers the distribution
 *  probability key (Double, default 0.25). For each key, an existing entry is
 *  taken as is.
 */
void Beagle::IntVec::CrossoverUPMXOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual uniform partially mixed crossover pb.",
			"Double",
			"0.3",
			"Integer vector uniform partially mixed crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	EC::CrossoverOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Uniform partially matched IntVec crossover distribution probability of matching ";
		lOSS << "two elements at a same location. Value of 0.5 means that half of the elements will ";
		lOSS << "be matched and swapped. Value of 0.25 means that 25% of the elements will ";
		lOSS << "be matched and swapped resulting generaly in a 50% (or less) crossover. ";
		Register::Description lDescription("Uniform matching distribution prob.",
		                                   "Double",
		                                   "0.25",
		                                   lOSS.str());
		mDistribProba = castHandleT<Double>(ioSystem.getRegister().insertEntry(mDistribProbaName, new Double(0.25), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `matingpb` and `distrpb` attributes.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether XML output should be indented.
 */
void Beagle::IntVec::CrossoverUPMXOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	EC::CrossoverOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("distrpb", mDistribProbaName);
	Beagle_StackTraceEndM();
}
