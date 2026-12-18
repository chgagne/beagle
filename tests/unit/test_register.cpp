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

// Register: the pre-2015 parameter keys (as registered by 4.0.0-alpha2) keep
// working in 4.0, either as deprecated aliases of the current keys or, for
// parameters that no longer exist, with an explicit "removed in 4.0" message.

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
#include "Beagle/Island.hpp"

#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// A factory that lists the names of its allocators.
class ListingFactory : public Beagle::Factory
{
public:
	std::vector<std::string> listNames() const
	{
		std::vector<std::string> lNames;
		for(const auto& lEntry : mAllocatorMap) lNames.push_back(lEntry.first);
		return lNames;
	}
};

// A register that lists its keys with their objects and descriptions.
class ListingRegister : public Beagle::Register
{
public:
	const Beagle::Map& getParameters() const
	{
		return mParameters;
	}
};

void addAllPackages(Beagle::System& ioSystem)
{
	ioSystem.addPackage(new Beagle::Package);
	ioSystem.addPackage(new Beagle::EC::Package);
	ioSystem.addPackage(new Beagle::BitStr::Package(8));
	ioSystem.addPackage(new Beagle::IntVec::Package(8));
	ioSystem.addPackage(new Beagle::FltVec::Package(8));
	ioSystem.addPackage(new Beagle::ES::Package);
	ioSystem.addPackage(new Beagle::SAES::Package(8));
	ioSystem.addPackage(new Beagle::CMA::PackageCMAES(8));
	ioSystem.addPackage(new Beagle::EMO::PackageMultiObj);
	ioSystem.addPackage(new Beagle::GP::PackageBase);
	ioSystem.addPackage(new Beagle::STGP::PackageConstrained);
	ioSystem.addPackage(new Beagle::LinGP::Package);
}

// One System holding every package the built module libraries provide.
Beagle::System::Handle makeSystemWithAllPackages()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	addAllPackages(*lSystem);
	return lSystem;
}

// Concrete classes for the abstract operators whose keys the factory cannot
// reach: their own keys are registered by the base class.
class TestEvaluationOp : public Beagle::EvaluationOp
{
public:
	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context&)
	{
		return NULL;
	}
};

class TestCrossoverOp : public Beagle::EC::CrossoverOp
{
public:
	virtual bool mate(Beagle::Individual&, Beagle::Context&, Beagle::Individual&, Beagle::Context&)
	{
		return false;
	}
};

class TestMutationOp : public Beagle::EC::MutationOp
{
public:
	virtual bool mutate(Beagle::Individual&, Beagle::Context&)
	{
		return false;
	}
};

class TestRecombinationOp : public Beagle::EC::RecombinationOp
{
public:
	virtual Beagle::Individual::Handle recombine(Beagle::Individual::Bag&, Beagle::Context&)
	{
		return NULL;
	}
};

void registerObjectParams(Beagle::Object& ioObject, Beagle::System& ioSystem)
{
	if(Beagle::Component* lComponent = dynamic_cast<Beagle::Component*>(&ioObject)) {
		lComponent->registerParams(ioSystem);
	} else if(Beagle::Operator* lOperator = dynamic_cast<Beagle::Operator*>(&ioObject)) {
		lOperator->registerParams(ioSystem);
	} else if(Beagle::Evolver* lEvolver = dynamic_cast<Beagle::Evolver*>(&ioObject)) {
		lEvolver->registerParams(ioSystem);
	}
}

// A System whose register holds every key a 4.0 object registers: the system
// components', those of every object the factory can allocate, and those of
// the abstract operators and GP ephemeral mutations, which are not in it.
// With inIsland, also the keys of the Island package and its operators, and
// ec.transport.timeout, which only a Communications component registers.
Beagle::System::Handle makeSystemWithAllKeys(bool inIsland = false)
{
	ListingFactory*         lFactory = new ListingFactory;
	Beagle::Factory::Handle lFactoryHandle = lFactory;
	Beagle::System::Handle  lSystem = new Beagle::System(
		lFactoryHandle,
		new Beagle::LoggerXML,
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
		new Beagle::RandomizerMulti,
		new Beagle::OpenMP,
#else
		new Beagle::Randomizer,
#endif
		new ListingRegister);
	addAllPackages(*lSystem);
	if(inIsland) lSystem->addPackage(new Beagle::Island::Package);
	lSystem->registerComponentParams();
	Beagle::Object::Bag lObjects;
	for(const std::string& lName : lFactory->listNames()) {
		// Some allocators are for abstract types and throw.
		try {
			lObjects.push_back(lFactory->getAllocator(lName)->allocate());
		} catch(Beagle::Exception&) {
		}
	}
	lObjects.push_back(new TestEvaluationOp);
	lObjects.push_back(new TestCrossoverOp);
	lObjects.push_back(new TestMutationOp);
	lObjects.push_back(new TestRecombinationOp);
	lObjects.push_back(new Beagle::GP::MutationEphemeralOpT<Beagle::Double>);
	lObjects.push_back(new Beagle::GP::MutationEphemeralDoubleOp);
	for(unsigned int i = 0; i < lObjects.size(); ++i) {
		registerObjectParams(*lObjects[i], *lSystem);
	}
	if(inIsland) Beagle::Island::Communications::registerTimeoutParam(*lSystem);
	return lSystem;
}

// Initialize the system with console logging only.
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

// Read a register configuration given as XML text, with console logging,
// and return what was logged.
std::string readRegisterText(Beagle::System& ioSystem, const std::string& inEntries)
{
	const std::string lXML = "<?xml version=\"1.0\"?><Beagle><Register>" + inEntries +
		"</Register></Beagle>";
	std::istringstream         lStream(lXML);
	Beagle::XML::Document      lDocument(lStream);
	Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle//Register");
	REQUIRE(lPos);

	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		ioSystem.getRegister().readWithSystem(lPos, ioSystem);
		ioSystem.getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	return lCapture.str();
}

std::vector<std::string> readLines(const std::string& inFileName)
{
	std::ifstream lFile(inFileName.c_str());
	REQUIRE(lFile.good());
	std::vector<std::string> lLines;
	for(std::string lLine; std::getline(lFile, lLine);) {
		if(!lLine.empty() && (lLine[0] != '#')) lLines.push_back(lLine);
	}
	return lLines;
}

}

TEST_CASE("Every 4.0.0-alpha2 register key is current, aliased or marked removed")
{
	const std::vector<std::string> lKeys = readLines(BEAGLE_TEST_DATA_DIR "/alpha2-register-keys.txt");
	REQUIRE(lKeys.size() == 150);

	Beagle::System::Handle                                 lSystem = makeSystemWithAllKeys();
	const Beagle::Register&                                lRegister = lSystem->getRegister();
	const std::map<std::string, std::vector<std::string>>& lLegacy = lRegister.getLegacyKeys();
	const std::map<std::string, std::string>&              lRemoved = lRegister.getRemovedKeys();

	std::set<std::string> lCurrentElsewhere;
#if !defined(BEAGLE_USE_OMP_R)
	// Registered by the OpenMP component in STATIC mode only: in DYNAMIC mode
	// the runtime picks the number of threads and the key does not exist.
	lCurrentElsewhere.insert("ec.omp.threads");
#endif

	std::vector<std::string> lUnknown, lBadTarget;
	for(const std::string& lKey : lKeys) {
		if(lRegister.isRegistered(lKey) || (lCurrentElsewhere.count(lKey) == 1)) continue;
		if(lRemoved.find(lKey) != lRemoved.end()) continue;
		std::map<std::string, std::vector<std::string>>::const_iterator lIter = lLegacy.find(lKey);
		if(lIter == lLegacy.end()) {
			lUnknown.push_back(lKey);
			continue;
		}
		for(const std::string& lTarget : lIter->second) {
			if(!lRegister.isRegistered(lTarget)) lBadTarget.push_back(lKey + " -> " + lTarget);
		}
	}

	std::ostringstream lUnknownList;
	for(const std::string& lKey : lUnknown) lUnknownList << lKey << "\n";
	INFO("Unknown keys:\n"
	     << lUnknownList.str());
	CHECK(lUnknown.empty());
	std::ostringstream lBadList;
	for(const std::string& lEntry : lBadTarget) lBadList << lEntry << "\n";
	INFO("Aliases to an unregistered key:\n"
	     << lBadList.str());
	CHECK(lBadTarget.empty());
}

namespace
{

// Type name of a register entry, as -OBhelp names it; "" if not a wrapper or
// array of a fundamental type.
std::string entryTypeName(const Beagle::Object& inEntry)
{
	if(dynamic_cast<const Beagle::Bool*>(&inEntry)) return "Bool";
	if(dynamic_cast<const Beagle::BoolArray*>(&inEntry)) return "BoolArray";
	if(dynamic_cast<const Beagle::Char*>(&inEntry)) return "Char";
	if(dynamic_cast<const Beagle::Double*>(&inEntry)) return "Double";
	if(dynamic_cast<const Beagle::DoubleArray*>(&inEntry)) return "DoubleArray";
	if(dynamic_cast<const Beagle::Float*>(&inEntry)) return "Float";
	if(dynamic_cast<const Beagle::FloatArray*>(&inEntry)) return "FloatArray";
	if(dynamic_cast<const Beagle::Int*>(&inEntry)) return "Int";
	if(dynamic_cast<const Beagle::IntArray*>(&inEntry)) return "IntArray";
	if(dynamic_cast<const Beagle::Long*>(&inEntry)) return "Long";
	if(dynamic_cast<const Beagle::LongArray*>(&inEntry)) return "LongArray";
	if(dynamic_cast<const Beagle::Short*>(&inEntry)) return "Short";
	if(dynamic_cast<const Beagle::ShortArray*>(&inEntry)) return "ShortArray";
	if(dynamic_cast<const Beagle::String*>(&inEntry)) return "String";
	if(dynamic_cast<const Beagle::UChar*>(&inEntry)) return "UChar";
	if(dynamic_cast<const Beagle::UInt*>(&inEntry)) return "UInt";
	if(dynamic_cast<const Beagle::UIntArray*>(&inEntry)) return "UIntArray";
	if(dynamic_cast<const Beagle::ULong*>(&inEntry)) return "ULong";
	if(dynamic_cast<const Beagle::ULongArray*>(&inEntry)) return "ULongArray";
	if(dynamic_cast<const Beagle::UShort*>(&inEntry)) return "UShort";
	if(dynamic_cast<const Beagle::UShortArray*>(&inEntry)) return "UShortArray";
	return "";
}

}

TEST_CASE("The type in each parameter description is the type of the registered object")
{
	// -OBhelp and -OBusage print the type of the description; a value of
	// another type in a configuration is not converted. The Island keys are
	// included here only: the legacy-key tests use the packages of
	// addAllPackages.
	Beagle::System::Handle lSystem = makeSystemWithAllKeys(true);
	const ListingRegister& lRegister = dynamic_cast<const ListingRegister&>(lSystem->getRegister());
	std::ostringstream     lMismatches;
	unsigned int           lChecked = 0;
	for(const auto& lEntry : lRegister.getParameters()) {
		REQUIRE(lEntry.second.getPointer() != nullptr);
		const std::string lType = entryTypeName(*lEntry.second);
		if(lType.empty()) continue;
		++lChecked;
		const std::string& lDescribed = lRegister.getDescription(lEntry.first).mType;
		if(lDescribed != lType) {
			lMismatches << lEntry.first << ": described " << lDescribed << ", registered " << lType << "\n";
		}
	}
	INFO("Mismatches:\n"
	     << lMismatches.str());
	CHECK(lMismatches.str().empty());
	CHECK(lChecked > 100);
	CHECK(lRegister.isRegistered("ec.transport.maxreplace"));
	CHECK(lRegister.isRegistered("ec.transport.timeout"));
}

TEST_CASE("tests/data/legacy-keys.txt matches the register")
{
	Beagle::System::Handle                                 lSystem = makeSystemWithAllPackages();
	const Beagle::Register&                                lRegister = lSystem->getRegister();
	const std::map<std::string, std::vector<std::string>>& lLegacy = lRegister.getLegacyKeys();
	const std::map<std::string, std::string>&              lRemoved = lRegister.getRemovedKeys();
	unsigned int                                           lCount = 0;
	for(const std::string& lLine : readLines(BEAGLE_TEST_DATA_DIR "/legacy-keys.txt")) {
		const std::string::size_type lTab = lLine.find('\t');
		REQUIRE(lTab != std::string::npos);
		const std::string lOld = lLine.substr(0, lTab);
		const std::string lNew = lLine.substr(lTab + 1);
		INFO(lOld << " -> " << lNew);
		++lCount;
		if(lNew == "-") {
			CHECK(lRemoved.find(lOld) != lRemoved.end());
		} else {
			REQUIRE(lLegacy.find(lOld) != lLegacy.end());
			const std::vector<std::string>& lTargets = lLegacy.find(lOld)->second;
			CHECK(std::find(lTargets.begin(), lTargets.end(), lNew) != lTargets.end());
		}
	}
	// One line per (legacy key, current key) pair and per removed key
	unsigned int lPairs = lRemoved.size();
	for(const auto& lEntry : lLegacy) lPairs += lEntry.second.size();
	CHECK(lCount == lPairs);
}

TEST_CASE("A legacy key in a configuration sets the current key")
{
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	initSystemConsoleOnly(*lSystem);
	const std::string lOut = readRegisterText(*lSystem,
	                                          "<Entry key=\"ga.cx1p.prob\">0.125</Entry>"
	                                          "<Entry key=\"ga.mutflip.indpb\">0.75</Entry>");
	INFO(lOut);
	CHECK(lSystem->getRegister()["bitstr.cx1p.prob"]->serialize() == "0.125");
	CHECK(lSystem->getRegister()["bitstr.mutflip.indpb"]->serialize() == "0.75");
	CHECK(countOccurrences(lOut, "unknown parameter") == 0);
}

TEST_CASE("LinGP-InitializationOp registers ec.repro.prob, its old key is a legacy alias")
{
	// LinGP::InitializationOp passed its operator name where EC::InitializationOp
	// takes the key of the reproduction probability.
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	CHECK(lSystem->getRegister().isRegistered("ec.repro.prob"));
	CHECK_FALSE(lSystem->getRegister().isRegistered("LinGP-InitializationOp"));
	initSystemConsoleOnly(*lSystem);
	const std::string lOut = readRegisterText(*lSystem,
	                                          "<Entry key=\"LinGP-InitializationOp\">0.375</Entry>");
	INFO(lOut);
	CHECK(lSystem->getRegister()["ec.repro.prob"]->serialize() == "0.375");
	CHECK(countOccurrences(lOut, "unknown parameter") == 0);
}

TEST_CASE("A legacy key logs its deprecation once")
{
	// A legacy key no other test case uses: the message is logged once per
	// key per process.
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	lSystem->getRegister().aliasLegacyKey("ec.pop.size", "test.once.popsize");
	initSystemConsoleOnly(*lSystem);
	const std::string lOut = readRegisterText(*lSystem,
	                                          "<Entry key=\"test.once.popsize\">17</Entry>"
	                                          "<Entry key=\"test.once.popsize\">19</Entry>");
	INFO(lOut);
	CHECK(countOccurrences(lOut, "Parameter 'test.once.popsize' is deprecated since Open BEAGLE 4.0; "
	                             "use 'ec.pop.size'.") == 1);
	CHECK(lSystem->getRegister()["ec.pop.size"]->serialize() == "19");
}

TEST_CASE("A removed key logs that it was removed and is ignored")
{
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	initSystemConsoleOnly(*lSystem);
	const std::string lOut = readRegisterText(*lSystem,
	                                          "<Entry key=\"lg.show.class\">1</Entry>");
	INFO(lOut);
	CHECK(countOccurrences(lOut, "Parameter 'lg.show.class' was removed in Open BEAGLE 4.0: ") == 1);
	CHECK(countOccurrences(lOut, "unknown parameter") == 0);
	CHECK(lSystem->getRegister().isRegistered("lg.show.class") == false);
}

TEST_CASE("An unregistered key still gets the unknown-parameter warning")
{
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	initSystemConsoleOnly(*lSystem);
	const std::string lOut = readRegisterText(*lSystem,
	                                          "<Entry key=\"no.such.key\">1</Entry>");
	CHECK(countOccurrences(lOut, "WARNING: unknown parameter 'no.such.key'; not registered!") == 1);
}

namespace
{

// Command-line arguments as the char** that main receives.
class Arguments
{
public:
	explicit Arguments(const std::vector<std::string>& inArgs) :
		mArgs(inArgs)
	{
		for(std::string& lArg : mArgs) mPointers.push_back(&lArg[0]);
		mPointers.push_back(NULL);
	}
	int argc() const
	{
		return int(mArgs.size());
	}
	char** argv()
	{
		return &mPointers[0];
	}
private:
	std::vector<std::string> mArgs;
	std::vector<char*>       mPointers;
};

// parseCommandLine is protected in System and Evolver; a derived class can
// name it, and the member pointer it returns is usable on any instance.
class SystemAccess : public Beagle::System
{
public:
	static void parse(Beagle::System& ioSystem, Arguments& ioArgs)
	{
		void (Beagle::System::*lParse)(int, char**) = &SystemAccess::parseCommandLine;
		(ioSystem.*lParse)(ioArgs.argc(), ioArgs.argv());
	}
};

class EvolverAccess : public Beagle::Evolver
{
public:
	static void parse(Beagle::Evolver& ioEvolver, Beagle::System& ioSystem, Arguments& ioArgs)
	{
		void (Beagle::Evolver::*lParse)(Beagle::System&, int, char**) = &EvolverAccess::parseCommandLine;
		(ioEvolver.*lParse)(ioSystem, ioArgs.argc(), ioArgs.argv());
	}
};

}

TEST_CASE("A legacy key on the command line sets the current key (System)")
{
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	Arguments              lArgs({"program", "-OBga.mutflip.indpb=0.5", "-OBga.cx1p.prob=0.25,ga.cmaes.sigma=0.75"});
	SystemAccess::parse(*lSystem, lArgs);
	const Beagle::Register& lRegister = lSystem->getRegister();
	CHECK(lRegister["bitstr.mutflip.indpb"]->serialize() == "0.5");
	// A shared legacy key sets the key of every vector type
	CHECK(lRegister["bitstr.cx1p.prob"]->serialize() == "0.25");
	CHECK(lRegister["intvec.cx1p.prob"]->serialize() == "0.25");
	CHECK(lRegister["fltvec.cx1p.prob"]->serialize() == "0.25");
	CHECK(lRegister["cma.sigma"]->serialize() == "0.75");
}

TEST_CASE("A legacy key on the command line sets the current key (Evolver)")
{
	Beagle::System::Handle  lSystem = makeSystemWithAllKeys();
	Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
	Arguments               lArgs({"program", "-OBga.mutgauss.sigma=0.375", "-OBga.cmaes.tolval=0.5,ec.pop.size=12"});
	EvolverAccess::parse(*lEvolver, *lSystem, lArgs);
	const Beagle::Register& lRegister = lSystem->getRegister();
	CHECK(lRegister["fltvec.mutgauss.sigma"]->serialize() == "0.375");
	CHECK(lRegister["cma.tolval"]->serialize() == "0.5");
	CHECK(lRegister["ec.pop.size"]->serialize() == "12");
}

// R3-7: a malformed value on the command line stops with an IOException that
// names the register key (and the legacy key that set it), as for a file.
TEST_CASE("A malformed register value on the command line names its key")
{
	const auto lMessageOf = [](std::function<void()> inParse) {
		try {
			inParse();
		} catch(Beagle::IOException& inException) {
			return inException.getMessage();
		}
		return std::string();
	};
	{
		Beagle::System::Handle lSystem = makeSystemWithAllKeys();
		Arguments              lArgs({"program", "-OBec.pop.size=abc"});
		const std::string      lMessage = lMessageOf([&] { SystemAccess::parse(*lSystem, lArgs); });
		INFO(lMessage);
		CHECK(lMessage.find("Register entry 'ec.pop.size' on the command line: ") == 0);
	}
	{
		Beagle::System::Handle  lSystem = makeSystemWithAllKeys();
		Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
		Arguments               lArgs({"program", "-OBec.pop.size=abc"});
		const std::string       lMessage = lMessageOf([&] { EvolverAccess::parse(*lEvolver, *lSystem, lArgs); });
		INFO(lMessage);
		CHECK(lMessage.find("Register entry 'ec.pop.size' on the command line: ") == 0);
	}
	{
		Beagle::System::Handle  lSystem = makeSystemWithAllKeys();
		Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
		Arguments               lArgs({"program", "-OBga.cmaes.tolval=abc"});
		const std::string       lMessage = lMessageOf([&] { EvolverAccess::parse(*lEvolver, *lSystem, lArgs); });
		INFO(lMessage);
		CHECK(lMessage.find("Register entry 'cma.tolval' (set by legacy key 'ga.cmaes.tolval') on the command line: ") == 0);
	}
}

TEST_CASE("A legacy key whose current keys are not registered says so")
{
	// Legacy and current keys no other test case uses: the deprecation is
	// logged once per key per process.
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	lSystem->getRegister().aliasLegacyKey("test.hint.current", "test.hint.legacy");
	initSystemConsoleOnly(*lSystem);
	const std::string lOut = readRegisterText(*lSystem,
	                                          "<Entry key=\"test.hint.legacy\">3</Entry>");
	INFO(lOut);
	CHECK(countOccurrences(lOut, "Parameter 'test.hint.legacy' is deprecated since Open BEAGLE 4.0 "
	                             "(now 'test.hint.current', not used by this program).") == 1);
	CHECK(countOccurrences(lOut, "use 'test.hint.current'") == 0);
	CHECK(countOccurrences(lOut, "WARNING: unknown parameter 'test.hint.legacy'; not registered!") == 1);
}

TEST_CASE("A shared legacy bound sets the integer and the real key")
{
	// ga.init.minvalue and ga.init.maxvalue were shared by the integer and
	// float vector initializations. The integer keys are IntArray. Until the
	// Phase 10 ruling 4h, its reader took any non-digit as a separator, so that
	// a fractional value became two components (3.5 was the array 3,5); a
	// fractional value is now an error that names the integer key.
	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	initSystemConsoleOnly(*lSystem);
	const std::string lOut = readRegisterText(*lSystem,
	                                          "<Entry key=\"ga.init.minvalue\">-2</Entry>"
	                                          "<Entry key=\"ga.init.maxvalue\">3</Entry>");
	INFO(lOut);
	const Beagle::Register& lRegister = lSystem->getRegister();
	CHECK(lRegister["fltvec.initunif.minvalue"]->serialize() == "-2");
	CHECK(lRegister["fltvec.initunif.maxvalue"]->serialize() == "3");
	CHECK(lRegister["intvec.init.minvalue"]->serialize() == "-2");
	CHECK(lRegister["intvec.init.maxvalue"]->serialize() == "3");

	std::string lMessage;
	try {
		readRegisterText(*lSystem, "<Entry key=\"ga.init.maxvalue\">3.5</Entry>");
	} catch(Beagle::IOException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("Register entry 'intvec.init.maxvalue' (set by legacy key 'ga.init.maxvalue')") !=
	      std::string::npos);
	CHECK(lMessage.find("'3.5'") != std::string::npos);
}

namespace
{

// Run inCall with console logging and return what was logged.
template <class Call>
std::string captureLog(Beagle::System& ioSystem, Call inCall)
{
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		inCall();
		ioSystem.getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	return lCapture.str();
}

}

TEST_CASE("A legacy key in a C++ default value logs a warning and is not translated")
{
	// Legacy keys are translated only when read from a configuration file or
	// the command line. A C++ call with a legacy key sets nothing the program
	// uses: it says so and names the current keys.
	Beagle::System::Handle lSystem = makeSystemWithAllPackages();
	initSystemConsoleOnly(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	const std::string lOut = captureLog(*lSystem, [&]() {
		lRegister.setEntryDefaultValue("ga.init.vectorsize", new Beagle::UInt(5), "5");
	});
	INFO(lOut);
	CHECK(countOccurrences(lOut, "WARNING: 'ga.init.vectorsize' is a legacy key; "
	                             "Register::setEntryDefaultValue does not translate it. "
	                             "Use 'intvec.init.vectorsize' or 'fltvec.init.vectorsize' in C++ code.") == 1);
	CHECK(lRegister.isRegistered("intvec.init.vectorsize") == false);
	CHECK(lRegister.isRegistered("fltvec.init.vectorsize") == false);
}

TEST_CASE("A legacy key in a C++ insertEntry logs a warning and is not translated")
{
	Beagle::System::Handle lSystem = makeSystemWithAllPackages();
	initSystemConsoleOnly(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	const std::string lOut = captureLog(*lSystem, [&]() {
		lRegister.insertEntry("ga.cmaes.sigma", new Beagle::Double(2.0), Beagle::Register::Description());
	});
	INFO(lOut);
	CHECK(countOccurrences(lOut, "WARNING: 'ga.cmaes.sigma' is a legacy key; "
	                             "Register::insertEntry does not translate it. "
	                             "Use 'cma.sigma' in C++ code.") == 1);
	CHECK(lRegister.isRegistered("ga.cmaes.sigma") == true);
	CHECK(lRegister.isRegistered("cma.sigma") == false);
}

TEST_CASE("Register::setEntryDefaultValue with a text is read by the type the key is registered with")
{
	// [PR #38 point 5] A default given as text is read, when the key is
	// registered, by the value object of the registering operator: the caller
	// need not know that ec.rand.seed is a ULong without OpenMP and a ULongArray
	// with it.
	Beagle::Register lRegister;
	lRegister.setEntryDefaultValue("t.scalar", "7");
	lRegister.setEntryDefaultValue("t.array", "7");
	lRegister.setEntryDefaultValue("t.bad", "abc");
	Beagle::Register::Description lDescription("brief", "type", "5", "text");
	Beagle::Object::Handle        lScalar = lRegister.insertEntry("t.scalar", new Beagle::ULong(5), lDescription);
	Beagle::Object::Handle        lArray = lRegister.insertEntry("t.array", new Beagle::ULongArray(1, 5), lDescription);
	REQUIRE((dynamic_cast<Beagle::ULong*>(lScalar.getPointer()) != nullptr) == true);
	CHECK(Beagle::castHandleT<Beagle::ULong>(lScalar)->getWrappedValue() == 7);
	REQUIRE((dynamic_cast<Beagle::ULongArray*>(lArray.getPointer()) != nullptr) == true);
	CHECK(Beagle::castHandleT<Beagle::ULongArray>(lArray)->size() == 1);
	CHECK((*Beagle::castHandleT<Beagle::ULongArray>(lArray))[0] == 7);
	CHECK(lRegister.getDescription("t.scalar").mDefaultValue == "7");
	// A text the registered type cannot read names the key.
	CHECK_THROWS_WITH_AS(lRegister.insertEntry("t.bad", new Beagle::UInt(5), lDescription),
	                     doctest::Contains("t.bad"), Beagle::IOException);
	// As with an object, the default must be set before the key is registered.
	CHECK_THROWS_AS(lRegister.setEntryDefaultValue("t.scalar", "8"), Beagle::RunTimeException);
}
