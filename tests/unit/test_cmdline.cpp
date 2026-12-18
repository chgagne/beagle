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

// Command line: how the -OB arguments are split into names and values. The
// parsing lives in Evolver::parseCommandLine and System::parseCommandLine; both
// are reached through the public initialize(argc, argv) functions.
// Malformed input calls exit(-1), so those cases are covered by the
// cmdline_malformed_* tests in tests/unit/CMakeLists.txt, which check the
// message each one prints.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// The smallest evaluation operator the default algorithm accepts.
class NullEvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<NullEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	NullEvalOp() :
		Beagle::EvaluationOp("NullEvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context&) override
	{
		return new Beagle::EC::FitnessSimple(0.0f);
	}
};

// Runs initialize(argc, argv) on a fresh System (and Evolver) with console output
// captured, and returns the System. The log file name is left empty, so nothing is
// written, except in the test with spaces in the log name, which writes
// "cmdline_two words.log" in the working directory (removed by that test).
struct Run
{
	Beagle::System::Handle mSystem;
	std::string            mOutput;
};

Run initializeWith(bool inUseEvolver, std::vector<std::string> inArgs)
{
	std::vector<std::string> lStore;
	lStore.push_back("test_cmdline");
	for(const std::string& lArg : inArgs) lStore.push_back(lArg);
	std::vector<char*> lArgv;
	for(std::string& lArg : lStore) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);

	Run lRun;
	lRun.mSystem = new Beagle::System;
	lRun.mSystem->addPackage(new Beagle::Package);
	lRun.mSystem->addPackage(new Beagle::EC::Package);
	lRun.mSystem->addPackage(new Beagle::BitStr::Package(8));
	lRun.mSystem->setEvaluationOp("NullEvalOp", new NullEvalOp::Alloc);
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		if(inUseEvolver) {
			Beagle::Evolver lEvolver;
			lEvolver.initialize(lRun.mSystem, (int)lStore.size(), lArgv.data());
		} else {
			lRun.mSystem->initialize((int)lStore.size(), lArgv.data());
		}
		lRun.mSystem->getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	lRun.mOutput = lCapture.str();
	return lRun;
}

unsigned int uintEntry(Beagle::System& inSystem, const std::string& inKey)
{
	return Beagle::castHandleT<Beagle::UInt>(inSystem.getRegister().getEntry(inKey))->getWrappedValue();
}

std::string stringEntry(Beagle::System& inSystem, const std::string& inKey)
{
	return Beagle::castHandleT<Beagle::String>(inSystem.getRegister().getEntry(inKey))->getWrappedValue();
}

void forBothParsers(void (*inCheck)(bool))
{
	inCheck(true);
	inCheck(false);
}

} // namespace

TEST_CASE("-OB name=value sets one register entry")
{
	forBothParsers([](bool inEvolver) {
		Run lRun = initializeWith(inEvolver, {"-OBlg.file.name=", "-OBlg.console.level=1"});
		CHECK(uintEntry(*lRun.mSystem, "lg.console.level") == 1);
	});
}

TEST_CASE("-OB a=1,b=2 sets several entries")
{
	forBothParsers([](bool inEvolver) {
		Run lRun = initializeWith(inEvolver, {"-OBlg.file.level=3,lg.console.level=1,lg.file.name="});
		CHECK(uintEntry(*lRun.mSystem, "lg.file.level") == 3);
		CHECK(uintEntry(*lRun.mSystem, "lg.console.level") == 1);
		CHECK(stringEntry(*lRun.mSystem, "lg.file.name") == "");
	});
}

TEST_CASE("Several -OB arguments accumulate, later ones win")
{
	forBothParsers([](bool inEvolver) {
		Run lRun = initializeWith(inEvolver,
		                          {"-OBlg.file.name=", "-OBlg.console.level=3", "-OBlg.console.level=4"});
		CHECK(uintEntry(*lRun.mSystem, "lg.console.level") == 4);
	});
}

TEST_CASE("A value with spaces reaches the register whole")
{
	// Spaces are not delimiters for the command-line tokenizer, so the whole text
	// is one token, and String::read keeps it whole (up to 4.0.0-alpha2 and
	// before PR D of Phase 10, it read the first word only).
	forBothParsers([](bool inEvolver) {
		Run lRun = initializeWith(inEvolver, {"-OBlg.file.name=cmdline_two words.log"});
		CHECK(stringEntry(*lRun.mSystem, "lg.file.name") == "cmdline_two words.log");
		std::filesystem::remove("cmdline_two words.log");
		std::filesystem::remove("cmdline_two words.log~");
	});
}

TEST_CASE("An empty value is accepted")
{
	forBothParsers([](bool inEvolver) {
		Run lRun = initializeWith(inEvolver, {"-OBlg.file.name="});
		CHECK(stringEntry(*lRun.mSystem, "lg.file.name") == "");
	});
}

TEST_CASE("Arguments without the -OB prefix are ignored")
{
	forBothParsers([](bool inEvolver) {
		Run lRun = initializeWith(inEvolver, {"-OBlg.file.name=", "plain", "-x=1"});
		CHECK(stringEntry(*lRun.mSystem, "lg.file.name") == "");
	});
}

TEST_CASE("System parser: -OBregister and -OBsystem read their file")
{
	// System::parseCommandLine resolved the name as a register key before
	// testing for the special names, so register, system (and dump, help,
	// usage) stopped as unknown keywords (ledger coreA-03).
	const std::filesystem::path lDir = std::filesystem::temp_directory_path() / "beagle_test_cmdline_special";
	std::filesystem::create_directories(lDir);
	const std::string lRegisterFile = (lDir / "register.conf").string();
	const std::string lSystemFile = (lDir / "system.conf").string();
	{
		std::ofstream lOut(lRegisterFile);
		lOut << "<?xml version=\"1.0\"?>\n<Beagle><Register>"
		     << "<Entry key=\"lg.console.level\">1</Entry></Register></Beagle>\n";
	}
	{
		std::ofstream lOut(lSystemFile);
		lOut << "<?xml version=\"1.0\"?>\n<Beagle><System><Register>"
		     << "<Entry key=\"lg.file.level\">1</Entry></Register></System></Beagle>\n";
	}
	Run lRun = initializeWith(false, {"-OBlg.file.name=", "-OBregister=" + lRegisterFile, "-OBsystem=" + lSystemFile});
	CHECK(uintEntry(*lRun.mSystem, "lg.console.level") == 1);
	CHECK(uintEntry(*lRun.mSystem, "lg.file.level") == 1);
	std::filesystem::remove_all(lDir);
}

TEST_CASE("System parser: a name without '=' in a comma list gets an empty value")
{
	// The value of the previous option was kept for a name given without '='
	// (ledger coreA-04, System part).
	Run lRun = initializeWith(false, {"-OBlg.console.level=1,lg.file.name"});
	CHECK(uintEntry(*lRun.mSystem, "lg.console.level") == 1);
	CHECK(stringEntry(*lRun.mSystem, "lg.file.name") == "");
}

TEST_CASE("System::initialize logs why beagle.conf could not be read")
{
	// The exception was swallowed without a word (ledger coreA-13); the message
	// is the one Evolver::initialize logs.
	Run lRun = initializeWith(false, {"-OBlg.file.name="});
	CHECK(lRun.mOutput.find("Tried to read System from file 'beagle.conf', got this exception:") != std::string::npos);
}

TEST_CASE("System::initialize without Beagle::Package stops with a clear exception")
{
	// The factory then has no type for the Logger concept; its allocator was
	// looked up under the empty name and dereferenced (ledger coreA-12).
	std::string            lProgram = "test_cmdline";
	char*                  lArgv[] = {&lProgram[0], nullptr};
	Beagle::System::Handle lSystem = new Beagle::System;
	CHECK_THROWS_AS(lSystem->initialize(1, lArgv), Beagle::RunTimeException);
}
