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

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

// A factory that lists the names of its allocators.
class ListingFactory : public Beagle::Factory
{
public:
	std::vector<std::string> listNames() const {
		std::vector<std::string> lNames;
		for(const auto& lEntry : mAllocatorMap) lNames.push_back(lEntry.first);
		return lNames;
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
	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context&) {
		return NULL;
	}
};

class TestCrossoverOp : public Beagle::EC::CrossoverOp
{
public:
	virtual bool mate(Beagle::Individual&, Beagle::Context&, Beagle::Individual&, Beagle::Context&) {
		return false;
	}
};

class TestMutationOp : public Beagle::EC::MutationOp
{
public:
	virtual bool mutate(Beagle::Individual&, Beagle::Context&) {
		return false;
	}
};

class TestRecombinationOp : public Beagle::EC::RecombinationOp
{
public:
	virtual Beagle::Individual::Handle recombine(Beagle::Individual::Bag&, Beagle::Context&) {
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
Beagle::System::Handle makeSystemWithAllKeys()
{
	ListingFactory* lFactory = new ListingFactory;
	Beagle::Factory::Handle lFactoryHandle = lFactory;
	Beagle::System::Handle lSystem = new Beagle::System(
	    lFactoryHandle,
	    new Beagle::LoggerXML,
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	    new Beagle::RandomizerMulti,
	    new Beagle::OpenMP,
#else
	    new Beagle::Randomizer,
#endif
	    new Beagle::Register);
	addAllPackages(*lSystem);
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
	std::istringstream lStream(lXML);
	PACC::XML::Document lDocument(lStream);
	PACC::XML::ConstFinder lFinder(lDocument.getFirstDataTag());
	PACC::XML::ConstIterator lPos = lFinder.find("/Beagle//Register");
	REQUIRE(lPos);

	std::ostringstream lCapture;
	std::streambuf* lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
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

	Beagle::System::Handle lSystem = makeSystemWithAllKeys();
	const Beagle::Register& lRegister = lSystem->getRegister();
	const std::map< std::string,std::vector<std::string> >& lLegacy = lRegister.getLegacyKeys();
	const std::map<std::string,std::string>& lRemoved = lRegister.getRemovedKeys();

	std::set<std::string> lCurrentElsewhere;
#if !defined(BEAGLE_USE_OMP_NR) && !defined(BEAGLE_USE_OMP_R)
	// Registered by the OpenMP component, present in OpenMP builds only.
	lCurrentElsewhere.insert("ec.omp.threads");
#endif

	std::vector<std::string> lUnknown, lBadTarget;
	for(const std::string& lKey : lKeys) {
		if(lRegister.isRegistered(lKey) || (lCurrentElsewhere.count(lKey) == 1)) continue;
		if(lRemoved.find(lKey) != lRemoved.end()) continue;
		std::map< std::string,std::vector<std::string> >::const_iterator lIter = lLegacy.find(lKey);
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
	INFO("Unknown keys:\n" << lUnknownList.str());
	CHECK(lUnknown.empty());
	std::ostringstream lBadList;
	for(const std::string& lEntry : lBadTarget) lBadList << lEntry << "\n";
	INFO("Aliases to an unregistered key:\n" << lBadList.str());
	CHECK(lBadTarget.empty());
}

TEST_CASE("tests/data/legacy-keys.txt matches the register")
{
	Beagle::System::Handle lSystem = makeSystemWithAllPackages();
	const Beagle::Register& lRegister = lSystem->getRegister();
	const std::map< std::string,std::vector<std::string> >& lLegacy = lRegister.getLegacyKeys();
	const std::map<std::string,std::string>& lRemoved = lRegister.getRemovedKeys();
	unsigned int lCount = 0;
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
