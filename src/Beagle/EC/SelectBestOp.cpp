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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/SelectBestOp.cpp
 *  \brief  Source code of class SelectBestOp.
 *  \author Matthew Walker
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


namespace
{

class TempPoolPredicate
{
public:
	TempPoolPredicate()
	{ }
	~TempPoolPredicate()
	{ }

	/*!
	 *  \brief Tests whether the left individual comes before the right one, best
	 *    first.
	 *  \param inLeft Pair of a pool index and a handle to the left individual.
	 *  \param inRight Pair of a pool index and a handle to the right individual.
	 *  \return True if the left individual is better than the right one; false if
	 *    either handle is NULL.
	 */
	inline bool operator()(const std::pair<unsigned int, Pointer>& inLeft,
	                       const std::pair<unsigned int, Pointer>& inRight) const
	{
		Beagle_StackTraceBeginM();
		if((!inLeft.second) || (!inRight.second)) return false;
		return inRight.second->isLess(*inLeft.second);
		Beagle_StackTraceEndM();
	}
};

}


/*!
 *  \brief Constructs a selection operator of the best individuals.
 *  \param inReproProbaName Register key of the reproduction probability, passed to
 *    Beagle::EC::SelectionOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SelectBestOp::SelectBestOp(std::string inReproProbaName, std::string inName) :
	Beagle::EC::SelectionOp(inReproProbaName, inName)
{ }


/*!
 *  \brief Selects the \p inN best individuals of a pool.
 *  \param inN Number of selections to make.
 *  \param ioPool Pool of individuals; it is not modified.
 *  \param ioContext Evolutionary context; its logger is used.
 *  \param outSelections Selection table written: resized to the pool size, entry
 *    \e j is the number of times individual \e j was selected.
 *  \throw Beagle::RunTimeException If the pool is empty and \p inN is not 0.
 *
 *  See the class description for the order and for \p inN larger than the pool.
 */
void SelectBestOp::selectManyIndividuals(unsigned int               inN,
                                         Individual::Bag&           ioPool,
                                         Context&                   ioContext,
                                         std::vector<unsigned int>& outSelections)
{
	Beagle_StackTraceBeginM();
	if(ioPool.empty()) {
		outSelections.clear();
		if(inN == 0) return;
		throw Beagle_RunTimeExceptionM("Pool for selection is empty!");
	}

	// Check that we're not selecting all the individuals
	if((inN % ioPool.size()) == 0) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			std::string("Warning!  Selecting the best ") + uint2str(inN) + " individuals from a pool size of " +
				uint2str(ioPool.size()) + " (during SelectBestOp) means that every individual will be selected " +
				uint2str(inN / ioPool.size()) + " times, thus applying no selective pressure.");
	}

	// Copy the pool, pairing indices and handles to individuals
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Copying pool's individuals and pairing them to their indices");
	typedef std::vector<std::pair<unsigned int, Individual::Handle>> lTempPoolType;
	lTempPoolType                                                    lTempPool;
	lTempPool.resize(ioPool.size());
	unsigned int lIndex = 0;
	for(lTempPoolType::iterator lItr = lTempPool.begin(); lItr != lTempPool.end(); ++lItr) {
		lItr->first = lIndex;
		lItr->second = ioPool[lIndex++];
	}
	Beagle_AssertM(ioPool.size() == lTempPool.size());

	// Sort population
	if(inN > ioPool.size()) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			std::string("Warning sorting entire copy of pool because number to select (") + uint2str(inN) +
				") is greater than size of pool (" + uint2str(ioPool.size()) + ")");
		std::sort(lTempPool.begin(), lTempPool.end(), TempPoolPredicate());
	} else {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Partial sorting top ") + uint2str(inN) + " individuals in copy of pool");
		std::partial_sort(lTempPool.begin(), lTempPool.begin() + inN, lTempPool.end(), TempPoolPredicate());
	}

	// Write to the selection table
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Writing selection table");
	outSelections.clear();
	outSelections.resize(lTempPool.size());
	for(unsigned int i = 0; i < inN; i++) {
		unsigned int lSelection = lTempPool[i % lTempPool.size()].first;
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Selecting ") + uint2ordinal(i + 1) + " best (" + uint2ordinal(lSelection + 1) + " individual)");
		++(outSelections[lSelection]);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the best individual of a pool.
 *  \param ioPool Pool of individuals; it is not modified.
 *  \param ioContext Evolutionary context; not used.
 *  \return Index of the best individual of \p ioPool, the first one on a tie.
 *  \throw Beagle::RunTimeException If the pool is empty.
 */
unsigned int SelectBestOp::selectOneIndividual(Individual::Bag& ioPool, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if(ioPool.empty()) throw Beagle_RunTimeExceptionM("Pool for selection is empty!");
	unsigned int lBestIndex = 0;
	for(unsigned int i = 1; i < ioPool.size(); ++i) {
		if(ioPool[lBestIndex]->isLess(*ioPool[i])) {
			lBestIndex = i;
		}
	}
	return lBestIndex;
	Beagle_StackTraceEndM();
}
