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

// RouletteT must instantiate under strict two-phase lookup (issue #3).
// SelectRouletteOp draws from the pool it is given, by fitness.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

#include <vector>

TEST_CASE("RouletteT selects by weight")
{
	Beagle::Randomizer              lRandomizer(1);
	Beagle::RouletteT<unsigned int> lRoulette;
	lRoulette.insert(1, 0.0);
	lRoulette.insert(2, 1.0);
	for(unsigned int i = 0; i < 100; ++i) CHECK(lRoulette.select(lRandomizer) == 2);
}

namespace
{

Beagle::Deme::Handle makeDeme(const std::vector<float>& inFitness)
{
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(float lValue : inFitness) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(lValue));
		lDeme->push_back(lIndividual);
	}
	return lDeme;
}

}

TEST_CASE("SelectRouletteOp selects from the pool, not the context deme")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	// The context deme has a heavy first individual; the pool's first has fitness 0.
	Beagle::Deme::Handle lDeme = makeDeme({100.f, 0.f, 0.f});
	Beagle::Deme::Handle lPool = makeDeme({0.f, 1.f});
	Beagle::Context      lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeHandle(lDeme);

	Beagle::EC::SelectRouletteOp lOp;
	for(unsigned int i = 0; i < 50; ++i) CHECK(lOp.selectOneIndividual(*lPool, lContext) == 1);

	std::vector<unsigned int> lSelections;
	lOp.selectManyIndividuals(5, *lPool, lContext, lSelections);
	CHECK(lSelections == std::vector<unsigned int>{0, 5});
}
