/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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

// SelectBestOp and SelectWorstOp: selecting several individuals at once must
// return the best (respectively worst) ones, as selecting one at a time does.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

#include <vector>

namespace
{

// A pool of individuals with simple (maximised) fitness values.
Beagle::Individual::Bag makePool(const std::vector<float>& inFitness)
{
	Beagle::Individual::Bag lPool;
	for(float lValue : inFitness) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(lValue));
		lPool.push_back(lIndividual);
	}
	return lPool;
}

// Indices selected at least once, in increasing order.
std::vector<unsigned int> selected(const std::vector<unsigned int>& inSelections)
{
	std::vector<unsigned int> lIndices;
	for(unsigned int i = 0; i < inSelections.size(); ++i) {
		if(inSelections[i] > 0) lIndices.push_back(i);
	}
	return lIndices;
}

}

TEST_CASE("SelectBestOp and SelectWorstOp select the best and worst individuals")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	// Fitness values: index 3 is the best, index 1 the worst.
	Beagle::Individual::Bag lPool = makePool({5.f, 1.f, 3.f, 9.f, 7.f, 2.f});

	Beagle::EC::SelectBestOp  lBest;
	Beagle::EC::SelectWorstOp lWorst;

	CHECK(lBest.selectOneIndividual(lPool, lContext) == 3);
	CHECK(lWorst.selectOneIndividual(lPool, lContext) == 1);

	std::vector<unsigned int> lSelections;
	lBest.selectManyIndividuals(2, lPool, lContext, lSelections);
	CHECK(selected(lSelections) == std::vector<unsigned int>{3, 4});

	lWorst.selectManyIndividuals(2, lPool, lContext, lSelections);
	CHECK(selected(lSelections) == std::vector<unsigned int>{1, 5});

	// More than the pool size: every individual once, then the best (worst) again.
	lBest.selectManyIndividuals(7, lPool, lContext, lSelections);
	CHECK(lSelections[3] == 2);
	CHECK(lSelections[1] == 1);
	lWorst.selectManyIndividuals(7, lPool, lContext, lSelections);
	CHECK(lSelections[1] == 2);
	CHECK(lSelections[3] == 1);
}
