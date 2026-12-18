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

// Migration operators: MigrationMapOp with a replacement operator,
// MigrationGridOp's map, and the migration buffer written to and read from XML.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

#include <sstream>
#include <string>
#include <vector>

namespace
{

// A MigrationMapOp whose map is set directly, without the register.
class FixedMapOp : public Beagle::EC::MigrationMapOp
{
public:
	FixedMapOp(Beagle::EC::SelectionOp::Handle inSelectionOp, Beagle::EC::SelectionOp::Handle inReplacementOp) :
		Beagle::EC::MigrationMapOp(inSelectionOp, inReplacementOp)
	{ }
	void setMap(const std::vector<std::vector<unsigned int>>& inMap)
	{
		mMigrationMap = inMap;
	}
	void validate(Beagle::System& ioSystem) const
	{
		validateMap(mMigrationMap, ioSystem);
	}
};

// A MigrationGridOp that exposes the map built by init().
class GridOp : public Beagle::EC::MigrationGridOp
{
public:
	const std::vector<std::vector<unsigned int>>& getMap() const
	{
		return mMigrationMap;
	}
};

// A deme of individuals with simple (maximised) fitness values.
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

float fitnessOf(const Beagle::Individual& inIndividual)
{
	return Beagle::castHandleT<const Beagle::EC::FitnessSimple>(inIndividual.getFitness())->getValue();
}

}

TEST_CASE("MigrationMapOp replaces the individuals chosen by its replacement operator")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(makeDeme({5.f, 1.f, 9.f, 3.f}));
	lVivarium->push_back(makeDeme({4.f, 8.f, 2.f, 6.f}));

	// One emigrant each way: the best of each deme replaces the worst of the other.
	FixedMapOp lOp(new Beagle::EC::SelectBestOp, new Beagle::EC::SelectWorstOp);
	lOp.setMap({{0, 1}, {1, 0}});

	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setVivariumHandle(lVivarium);
	for(unsigned int i = 0; i < lVivarium->size(); ++i) {
		lContext.setDemeHandle((*lVivarium)[i]);
		lContext.setDemeIndex(i);
		lOp.migrate(*(*lVivarium)[i], lContext);
	}

	// Deme 1: its worst (2, index 2) became deme 0's best (9).
	CHECK(fitnessOf(*(*(*lVivarium)[1])[2]) == 9.f);
	// Deme 0: its worst (1, index 1) became deme 1's best (8).
	CHECK(fitnessOf(*(*(*lVivarium)[0])[1]) == 8.f);
	for(unsigned int i = 0; i < lVivarium->size(); ++i) {
		Beagle::EC::MigrationBuffer::Handle lBuffer =
			Beagle::castHandleT<Beagle::EC::MigrationBuffer>((*lVivarium)[i]->getMember("MigrationBuffer"));
		REQUIRE((lBuffer != NULL));
		CHECK(lBuffer->getNumberOfImmigrants() == 0);
	}
}

TEST_CASE("MigrationMapOp reports both counts of an unbalanced map")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	FixedMapOp             lOp(new Beagle::EC::SelectBestOp, NULL);
	lOp.registerParams(*lSystem);
	Beagle::UIntArray::Handle lPopSize = Beagle::castHandleT<Beagle::UIntArray>(lSystem->getRegister()["ec.pop.size"]);
	lPopSize->resize(2, 10);
	// The first deme sends two individuals and receives one.
	lOp.setMap({{0, 2}, {1, 0}});
	std::string lMessage;
	try {
		lOp.validate(*lSystem);
	} catch(const Beagle::ValidationException& inException) {
		lMessage = inException.what();
	}
	CHECK(lMessage.find("1st deme (2) mismatch") != std::string::npos);
	CHECK(lMessage.find("in this deme (1)") != std::string::npos);
}

TEST_CASE("MigrationGridOp builds a balanced map when the last row is incomplete")
{
	// Three demes on a grid two demes wide: 0 1 on the first row, 2 alone below 0.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	GridOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::UIntArray::Handle lPopSize = Beagle::castHandleT<Beagle::UIntArray>(lSystem->getRegister()["ec.pop.size"]);
	lPopSize->resize(3, 10);
	Beagle::UInt::Handle lWidth = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.mig.gridwidth"]);
	lWidth->getWrappedValue() = 2;
	Beagle::UInt::Handle lNbMigrants = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.mig.size"]);
	lNbMigrants->getWrappedValue() = 1;
	lOp.init(*lSystem);
	const std::vector<std::vector<unsigned int>> lExpected = {{0, 1, 1}, {1, 0, 0}, {1, 0, 0}};
	CHECK(lOp.getMap() == lExpected);
	for(const std::vector<unsigned int>& lRow : lOp.getMap()) CHECK(lRow.size() == 3);
}

TEST_CASE("MigrationGridOp wraps the incomplete last row of a toroidal grid")
{
	// Five demes on a toroidal grid two demes wide: 0 1 / 2 3 / 4. Deme 4 would
	// be its own western and eastern neighbour; it sent migrants to itself up to
	// Phase 10 PR D (ledger EC-2), and now sends none.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	GridOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::UIntArray::Handle lPopSize = Beagle::castHandleT<Beagle::UIntArray>(lSystem->getRegister()["ec.pop.size"]);
	lPopSize->resize(5, 10);
	Beagle::UInt::Handle lWidth = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.mig.gridwidth"]);
	lWidth->getWrappedValue() = 2;
	Beagle::UInt::Handle lNbMigrants = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.mig.size"]);
	lNbMigrants->getWrappedValue() = 1;
	CHECK_NOTHROW(lOp.init(*lSystem));
	REQUIRE(lOp.getMap().size() == 5);
	const std::vector<unsigned int> lExpected = {1, 0, 1, 0, 0};
	CHECK(lOp.getMap()[4] == lExpected);
}

TEST_CASE("MigrationGridOp sends no migrants from a deme to itself")
{
	// Five demes on the default toroidal grid, three demes wide: 0 1 2 / 3 4.
	// Deme 2 is alone in its column, which wrapped onto itself.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	GridOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::UIntArray::Handle lPopSize = Beagle::castHandleT<Beagle::UIntArray>(lSystem->getRegister()["ec.pop.size"]);
	lPopSize->resize(5, 10);
	Beagle::UInt::Handle lNbMigrants = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.mig.size"]);
	lNbMigrants->getWrappedValue() = 1;
	CHECK_NOTHROW(lOp.init(*lSystem));
	REQUIRE(lOp.getMap().size() == 5);
	for(unsigned int i = 0; i < 5; ++i) CHECK(lOp.getMap()[i][i] == 0);
}
