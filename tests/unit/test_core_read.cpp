// Core evolution classes (Phase 10, PR B): reading vivariums, histories, halls
// of fame, data sets, statistics and evolver files from XML, and the evolver's
// command line. Each case reproduces a defect found in the Phase 10 review
// (ledger IDs in the comments): a malformed or unusual input must give the
// documented result or a Beagle exception, not a crash.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <new>
#include <sstream>
#include <string>
#include <vector>

namespace
{

Beagle::System::Handle makeBitStrSystem()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	return lSystem;
}

Beagle::Context::Handle makeContext(Beagle::System::Handle ioSystem)
{
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(ioSystem);
	return lContext;
}

// A temporary file holding inText, removed by the destructor.
struct TempFile
{
	std::string mPath;
	TempFile(const std::string& inName, const std::string& inText) :
		mPath((std::filesystem::temp_directory_path() / inName).string())
	{
		std::ofstream lOut(mPath.c_str());
		lOut << inText;
	}
	~TempFile()
	{
		std::remove(mPath.c_str());
	}
};

// The individual inIndividual written as XML text.
std::string writeIndividual(const Beagle::Individual& inIndividual)
{
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		inIndividual.write(lStreamer, false);
	}
	return lOSS.str();
}

// A bit string individual of the system's concept, with no fitness.
Beagle::Individual::Handle makeIndividual(Beagle::System& ioSystem)
{
	Beagle::Individual::Handle lIndividual = Beagle::castHandleT<Beagle::Individual>(
		ioSystem.getFactory().getConceptAllocator("Individual")->allocate());
	lIndividual->push_back(Beagle::castHandleT<Beagle::Genotype>(
		ioSystem.getFactory().getConceptAllocator("Genotype")->allocate()));
	return lIndividual;
}

// Gives access to the protected members of the evolver used by the tests.
class TestEvolver : public Beagle::Evolver
{
public:
	using Beagle::Evolver::parseCommandLine;
	using Beagle::Evolver::readMilestone;
	using Beagle::Evolver::testIndividual;
};

// The message of the IOException thrown by inRead, or "" if none.
template <class Function>
std::string ioErrorOf(Function inRead)
{
	try {
		inRead();
	} catch(Beagle::IOException& inException) {
		return inException.getMessage();
	}
	return "";
}

}  // namespace


// B-001: a <Deme> without a type attribute is allocated from the Deme concept.
TEST_CASE("Vivarium::readWithContext reads a deme that has no type attribute")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	std::istringstream      lStream(
		"<Vivarium><Population><Deme><Population/></Deme><Deme><Population/></Deme></Population></Vivarium>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::Vivarium      lVivarium;
	lVivarium.readWithContext(lDocument.getFirstDataTag(), *lContext);
	CHECK(lVivarium.size() == 2);
}
