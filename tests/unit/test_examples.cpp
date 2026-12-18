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

// Example classes checked on their own sources: the ant simulator, the
// knapsack evaluation and the TSP distance map (Phase 10 PR D, Examples-1 and
// Examples-2 of the ledger).

#include "doctest.h"

#include "Beagle/BitStr.hpp"
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/EMO.hpp"
#include "Beagle/GP.hpp"
#include "Beagle/IntVec.hpp"

#include "AntEvalOp.hpp"
#include "AntSimulator.hpp"
#include "KnapsackEvalOp.hpp"
#include "SpambaseEvalOp.hpp"
#include "SymbRegEvalOp.hpp"
#include "TSPDistanceMap.hpp"
#include "TSPEvalOp.hpp"

#include <sstream>
#include <string>

namespace
{

// Reads inXML into ioSimulator.
void readSimulator(AntSimulator& ioSimulator, const std::string& inXML)
{
	std::istringstream    lISS(inXML);
	Beagle::XML::Document lDocument(lISS);
	ioSimulator.read(lDocument.getFirstDataTag());
}

// A trail of 2 rows and 3 columns, the start in the middle of row 1.
const char* const kTrail =
	"<AntSimulator rows=\"2\" cols=\"3\" row-start=\"1\" col-start=\"1\" dir-start=\"north\" moves-max=\"10\">"
	"#.#\n.S.</AntSimulator>";

} // namespace

TEST_CASE("AntSimulator gives the number of rows, of columns and of food pieces of a trail")
{
	// [Examples-1] getNumberColumns() returned the number of rows and
	// getNumberRows() the number of columns; getPiecesAvailable() was always 0.
	AntSimulator lSimulator;
	readSimulator(lSimulator, kTrail);
	CHECK(lSimulator.getNumberRows() == 2);
	CHECK(lSimulator.getNumberColumns() == 3);
	CHECK(lSimulator.getPiecesAvailable() == 2);
}

TEST_CASE("AntSimulator restores an ant that moved to row 0 from a start on another row")
{
	// [Examples-1] write() omits row-ant when it is 0, and read() then took the
	// start row.
	AntSimulator lSimulator;
	readSimulator(lSimulator, kTrail);
	lSimulator.reset();
	REQUIRE(lSimulator.moveForward());
	REQUIRE(lSimulator.getRowAnt() == 0);
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lSimulator.write(lStreamer, false);
	}
	AntSimulator lRead;
	readSimulator(lRead, lOSS.str());
	CHECK(lRead.getRowAnt() == 0);
	CHECK(lRead.getColumnAnt() == 1);
	CHECK(lRead.getMovesDone() == 1);
}

TEST_CASE("AntSimulator refuses a trail without moves-max")
{
	// [Examples-1] A trail without moves-max gave the ant a budget of 0 actions.
	AntSimulator      lSimulator;
	const std::string lNoBudget =
		"<AntSimulator rows=\"2\" cols=\"3\" row-start=\"1\" col-start=\"1\" dir-start=\"north\">"
		"#.#\n.S.</AntSimulator>";
	CHECK_THROWS_AS(readSimulator(lSimulator, lNoBudget), Beagle::IOException);
}

TEST_CASE("AntEvalOp refuses an AntSimulator component of another type")
{
	// [Examples-1] The NULL check after castHandleT() was dead: the cast is
	// unchecked in Release builds.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addComponent(new Beagle::Component("AntSimulator"));
	AntEvalOp lOp;
	lOp.registerParams(*lSystem);
	CHECK_THROWS_WITH_AS(lOp.init(*lSystem), doctest::Contains("AntSimulator"), Beagle::RunTimeException);
}

TEST_CASE("KnapsackEvalOp refuses a bit string longer than the object vectors")
{
	// [Examples-1] The bits were used as indices into the object vectors with no
	// length check.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(24));
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	KnapsackEvalOp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	Beagle::Object::Handle lLevel = lSystem->getRegister()["lg.console.level"];
	Beagle::castHandleT<Beagle::UInt>(lLevel)->setWrappedValue(0);
	Beagle::Object::Handle lFile = lSystem->getRegister()["lg.file.name"];
	Beagle::castHandleT<Beagle::String>(lFile)->setWrappedValue("");
	lSystem->initComponents();
	lOp.init(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Individual lIndividual;
	lIndividual.push_back(new Beagle::BitStr::BitString(24, true));
	CHECK_NOTHROW(lOp.evaluate(lIndividual, lContext));
	lIndividual[0] = new Beagle::BitStr::BitString(30, true);
	CHECK_THROWS_AS(lOp.evaluate(lIndividual, lContext), Beagle::RunTimeException);
}

TEST_CASE("TSPDistanceMap refuses a matrix read with another number of towns than tsp.map.size")
{
	// [Examples-2] The size of a matrix read from a file was not checked; the
	// vector size is set from tsp.map.size, so a smaller matrix was read out of
	// bounds.
	Beagle::System::Handle lSystem = new Beagle::System;
	TSPDistanceMap::Handle lMap = new TSPDistanceMap(25);
	lSystem->addComponent(lMap);
	lSystem->registerComponentParams();
	std::istringstream    lISS("<TSPDistanceMap><TSPDistanceMatrix rows=\"3\" cols=\"3\">0,1,2;1,0,3;2,3,0</TSPDistanceMatrix></TSPDistanceMap>");
	Beagle::XML::Document lDocument(lISS);
	lMap->readWithSystem(lDocument.getFirstDataTag(), *lSystem);
	CHECK_THROWS_AS(lMap->init(*lSystem), Beagle::RunTimeException);
}

TEST_CASE("TSPEvalOp refuses a TSPDistanceMap component of another type")
{
	// [Examples-2] The NULL check after castHandleT() was dead.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addComponent(new Beagle::Component("TSPDistanceMap"));
	lSystem->addPackage(new Beagle::IntVec::Package(24));
	TSPEvalOp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	CHECK_THROWS_WITH_AS(lOp.init(*lSystem), doctest::Contains("TSPDistanceMap"), Beagle::RunTimeException);
}

TEST_CASE("TSPDistanceMap draws no negative distance")
{
	// [Ruling B10] The Gaussian noise added to the Euclidean distance made the
	// distance of two close towns negative; it is now clamped at 0. With 200
	// towns and seed 1, some noisy distances fall below 0.
	Beagle::System::Handle lSystem = new Beagle::System;
	TSPDistanceMap::Handle lMap = new TSPDistanceMap(200);
	lSystem->addComponent(lMap);
	lSystem->registerComponentParams();
	Beagle::Object::Handle lLevel = lSystem->getRegister()["lg.console.level"];
	Beagle::castHandleT<Beagle::UInt>(lLevel)->setWrappedValue(0);
	Beagle::Object::Handle lFile = lSystem->getRegister()["lg.file.name"];
	Beagle::castHandleT<Beagle::String>(lFile)->setWrappedValue("");
	Beagle::Object::Handle lSeed = lSystem->getRegister()["ec.rand.seed"];
	if(Beagle::ULong* lULong = dynamic_cast<Beagle::ULong*>(lSeed.getPointer()))
		lULong->setWrappedValue(1);
	else
		*Beagle::castHandleT<Beagle::ULongArray>(lSeed) = Beagle::ULongArray(1, 1);
	lSystem->initComponents();
	unsigned int lZeros = 0;
	for(unsigned int i = 0; i < 200; ++i) {
		for(unsigned int j = 0; j < 200; ++j) {
			CAPTURE(i);
			CAPTURE(j);
			REQUIRE(lMap->getDistance(i, j) >= 0.0);
			CHECK(lMap->getDistance(i, j) == lMap->getDistance(j, i));
			if((i != j) && (lMap->getDistance(i, j) == 0.0)) ++lZeros;
		}
	}
	CHECK(lZeros > 0);
}

// Phase 10 PR D round 2: SpambaseEvalOp and SymbRegEvalOp cast their data set
// component with castHandleT(), unchecked in Release builds, and then tested
// the handle against NULL, which getComponent() never returns: a component of
// another type under the expected name was used as a data set.
TEST_CASE("SymbRegEvalOp and SpambaseEvalOp refuse a data set component of another type")
{
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addComponent(new Beagle::DataSetClassification("DataSetRegression"));
		SymbRegEvalOp lOp;
		lOp.registerParams(*lSystem);
		CHECK_THROWS_WITH_AS(lOp.init(*lSystem), doctest::Contains("not a Beagle::DataSetRegression"),
		                     Beagle::RunTimeException);
	}
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addComponent(new Beagle::DataSetRegression("DataSet"));
		Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
		lContext->setSystemHandle(lSystem);
		Beagle::GP::Individual lIndividual;
		SpambaseEvalOp         lOp;
		CHECK_THROWS_WITH_AS(lOp.evaluate(lIndividual, *lContext), doctest::Contains("not a Beagle::DataSetClassification"),
		                     Beagle::RunTimeException);
	}
}
