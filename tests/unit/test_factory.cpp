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

// Factory: the pre-2015 short names (as registered by 4.0.0-alpha2) keep
// resolving in 4.0, either as deprecated aliases of the 2015 names or, for
// classes that no longer exist, with an explicit "removed in 4.0" error.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/IntVec.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/ES.hpp"
#include "Beagle/SAES.hpp"
#include "Beagle/CMA.hpp"
#include "Beagle/EMO.hpp"
#include "Beagle/GP.hpp"
#include "Beagle/STGP.hpp"
#include "Beagle/LinGP.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// One System holding every package the built module libraries provide.
Beagle::System::Handle makeSystemWithAllPackages()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Package);
	lSystem->addPackage(new Beagle::EC::Package);
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	lSystem->addPackage(new Beagle::IntVec::Package(8));
	lSystem->addPackage(new Beagle::FltVec::Package(8));
	lSystem->addPackage(new Beagle::ES::Package);
	lSystem->addPackage(new Beagle::SAES::Package(8));
	lSystem->addPackage(new Beagle::CMA::PackageCMAES(8));
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	lSystem->addPackage(new Beagle::GP::PackageBase);
	lSystem->addPackage(new Beagle::STGP::PackageConstrained);
	lSystem->addPackage(new Beagle::LinGP::Package);
	return lSystem;
}

// Initialize the system with console logging only, capturing nothing itself.
void initSystemConsoleOnly(Beagle::System& ioSystem)
{
	ioSystem.registerComponentParams();
	Beagle::Object::Handle lFileName = ioSystem.getRegister().getEntry("lg.file.name");
	Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
	ioSystem.initComponents();
}

std::string::size_type countOccurrences(const std::string& inText, const std::string& inPattern)
{
	std::string::size_type lCount = 0;
	for(std::string::size_type lPos = inText.find(inPattern); lPos != std::string::npos;
	    lPos = inText.find(inPattern, lPos + inPattern.size())) {
		++lCount;
	}
	return lCount;
}

}

// The deprecation message is logged once per name per process, so this case
// uses a legacy name of its own, which no other case resolves: the result
// does not depend on the order in which the cases run.
TEST_CASE("A legacy name logs its deprecation once")
{
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		Beagle::System::Handle lSystem = makeSystemWithAllPackages();
		lSystem->getFactory().aliasLegacyAllocator("BitStr-InitUniformOp", "Test-OnceInitBitStrOp");
		initSystemConsoleOnly(*lSystem);
		CHECK((lSystem->getFactory().getAllocator("Test-OnceInitBitStrOp") != NULL));
		CHECK((lSystem->getFactory().getAllocator("Test-OnceInitBitStrOp") != NULL));
		lSystem->getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);

	const std::string lOut = lCapture.str();
	INFO(lOut);
	CHECK(countOccurrences(lOut, "Name 'Test-OnceInitBitStrOp' is deprecated since Open BEAGLE 4.0; "
	                             "use 'BitStr-InitUniformOp'.") == 1);
}

TEST_CASE("Every 4.0.0-alpha2 short name resolves or is marked removed")
{
	std::ifstream lFile(BEAGLE_TEST_DATA_DIR "/alpha2-short-names.txt");
	REQUIRE(lFile.good());
	std::vector<std::string> lNames;
	for(std::string lLine; std::getline(lFile, lLine);) {
		if(!lLine.empty()) lNames.push_back(lLine);
	}
	REQUIRE(lNames.size() == 226);

	// The logger is not initialized: deprecation messages stay in its buffer.
	std::vector<std::string> lUnknown, lBadError;
	Beagle::System::Handle   lSystem = makeSystemWithAllPackages();
	const Beagle::Factory&   lFactory = lSystem->getFactory();
	for(const std::string& lName : lNames) {
		try {
			if(lFactory.getAllocator(lName) == NULL) lUnknown.push_back(lName);
		} catch(Beagle::RunTimeException& inException) {
			const std::string lMessage = inException.getMessage();
			if((lMessage.find("'" + lName + "'") == std::string::npos) ||
			   (lMessage.find("removed in Open BEAGLE 4.0") == std::string::npos)) {
				lBadError.push_back(lName + ": " + lMessage);
			}
		}
	}

	std::ostringstream lUnknownList;
	for(const std::string& lName : lUnknown) lUnknownList << lName << "\n";
	INFO("Unknown names:\n"
	     << lUnknownList.str());
	CHECK(lUnknown.empty());
	std::ostringstream lBadList;
	for(const std::string& lEntry : lBadError) lBadList << lEntry << "\n";
	INFO("Unexpected errors:\n"
	     << lBadList.str());
	CHECK(lBadError.empty());
}

TEST_CASE("Legacy and canonical names give the same allocator")
{
	Beagle::System::Handle lSystem = makeSystemWithAllPackages();
	const Beagle::Factory& lFactory = lSystem->getFactory();
	const char*            lPairs[][2] = {
		{"GA-CrossoverOnePointBitStrOp", "BitStr-CrossoverOnePointOp"},
		{"GA-MutationGaussianFltVecOp", "FltVec-MutationGaussianOp"},
		{"GA-InitIntVecOp", "IntVec-InitializationOp"},
		{"GA-MutationESVecOp", "SAES-MutationOp"},
		{"GA-AlgoCMAES", "CMA-AlgoCMAES"},
		{"PackageBase", "Package"},
	};
	for(const auto& lPair : lPairs) {
		INFO(lPair[0] << " -> " << lPair[1]);
		Beagle::Allocator::Handle lCanonical = lFactory.getAllocator(lPair[1]);
		REQUIRE((lCanonical != NULL));
		CHECK((lFactory.getAllocator(lPair[0]) == lCanonical));
	}
}

TEST_CASE("A removed name throws, and setConcept stores the current name")
{
	Beagle::System::Handle lSystem = makeSystemWithAllPackages();
	Beagle::Factory&       lFactory = lSystem->getFactory();
	CHECK_THROWS_WITH_AS(lFactory.getAllocator("HPC-AlgoSequential"),
	                     doctest::Contains("Name 'HPC-AlgoSequential' was removed in Open BEAGLE 4.0: "),
	                     Beagle::RunTimeException);
	lFactory.setConcept("Genotype", "GA-FloatVector");
	CHECK(lFactory.getConceptTypeName("Genotype") == "FltVec-FloatVector");
	CHECK((lFactory.getConceptAllocator("Genotype") == lFactory.getAllocator("FltVec-FloatVector")));
}

TEST_CASE("tests/data/legacy-names.txt matches the factory")
{
	std::ifstream lFile(BEAGLE_TEST_DATA_DIR "/legacy-names.txt");
	REQUIRE(lFile.good());
	Beagle::System::Handle lSystem = makeSystemWithAllPackages();
	const Beagle::Factory& lFactory = lSystem->getFactory();
	unsigned int           lCount = 0;
	for(std::string lLine; std::getline(lFile, lLine);) {
		if(lLine.empty() || (lLine[0] == '#')) continue;
		const std::string::size_type lTab = lLine.find('\t');
		REQUIRE(lTab != std::string::npos);
		const std::string lLegacy = lLine.substr(0, lTab);
		const std::string lCurrent = lLine.substr(lTab + 1);
		INFO(lLegacy << " -> " << lCurrent);
		++lCount;
		if(lCurrent == "-") {
			CHECK_THROWS_WITH_AS(lFactory.getAllocator(lLegacy),
			                     doctest::Contains("removed in Open BEAGLE 4.0"),
			                     Beagle::RunTimeException);
		} else {
			Beagle::Allocator::Handle lCanonical = lFactory.getAllocator(lCurrent);
			REQUIRE((lCanonical != NULL));
			CHECK((lFactory.getAllocator(lLegacy) == lCanonical));
		}
	}
	CHECK(lCount == 82);
}

TEST_CASE("Destroying a System detaches only its own factory link")
{
	// Two systems share one factory; the factory logs through the last one
	// constructed. Destroying the other one must not detach it.
	Beagle::Factory::Handle lFactory = new Beagle::Factory;
	Beagle::System::Handle  lFirst = new Beagle::System(
		lFactory,
		new Beagle::LoggerXML,
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
		new Beagle::RandomizerMulti,
		new Beagle::OpenMP,
#else
		new Beagle::Randomizer,
#endif
		new Beagle::Register);
	Beagle::System::Handle lSecond = new Beagle::System(
		lFactory,
		new Beagle::LoggerXML,
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
		new Beagle::RandomizerMulti,
		new Beagle::OpenMP,
#else
		new Beagle::Randomizer,
#endif
		new Beagle::Register);
	REQUIRE((lFactory->getSystem() == lSecond.getPointer()));
	lFirst = NULL;
	CHECK((lFactory->getSystem() == lSecond.getPointer()));
	lSecond = NULL;
	CHECK((lFactory->getSystem() == NULL));
}

TEST_CASE("A copied Factory does not point to the original System")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Package);
	REQUIRE((lSystem->getFactory().getSystem() == lSystem.getPointer()));

	Beagle::Factory lCopy(lSystem->getFactory());
	CHECK((lCopy.getSystem() == NULL));
	// The contents are copied.
	CHECK(lCopy.resolveTypeName("Beagle::Factory") == lSystem->getFactory().resolveTypeName("Beagle::Factory"));

	// Assignment copies the contents and keeps the target's own link.
	Beagle::Factory lOther;
	lOther = lSystem->getFactory();
	CHECK((lOther.getSystem() == NULL));
	lSystem->getFactory() = lOther;
	CHECK((lSystem->getFactory().getSystem() == lSystem.getPointer()));
}

TEST_CASE("A copied Register does not point to the original System")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	REQUIRE((lSystem->getRegister().getSystem() == lSystem.getPointer()));

	Beagle::Register lCopy(lSystem->getRegister());
	CHECK((lCopy.getSystem() == NULL));

	Beagle::Register lOther;
	lOther = lSystem->getRegister();
	CHECK((lOther.getSystem() == NULL));
	lSystem->getRegister() = lOther;
	CHECK((lSystem->getRegister().getSystem() == lSystem.getPointer()));
}
