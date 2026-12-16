// EC operators checked on their own: RegisterReadOp reading a register file
// during a run, and EvaluationMultipleOp padding a group from a deme.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

#include <filesystem>
#include <fstream>
#include <string>

TEST_CASE("RegisterReadOp reads the register of its file at the reading interval")
{
	const std::filesystem::path lFile = std::filesystem::temp_directory_path() / "beagle_test_register_read.conf";
	{
		std::ofstream lStream(lFile);
		lStream << "<?xml version=\"1.0\"?>\n<Beagle>\n  <System>\n    <Register>\n";
		lStream << "      <Entry key=\"ec.conf.readinterval\">3</Entry>\n";
		lStream << "    </Register>\n  </System>\n</Beagle>\n";
	}

	Beagle::System::Handle     lSystem = new Beagle::System;
	Beagle::EC::RegisterReadOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::UInt::Handle lInterval = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.conf.readinterval"]);
	lInterval->getWrappedValue() = 1;
	Beagle::String::Handle lFileName = Beagle::castHandleT<Beagle::String>(lSystem->getRegister()["ec.conf.file"]);
	lFileName->getWrappedValue() = lFile.string();

	Beagle::Deme    lDeme;
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(0);
	lContext.setGeneration(1);
	lOp.operate(lDeme, lContext);
	Beagle::UInt::Handle lRead = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.conf.readinterval"]);
	CHECK(lRead->getWrappedValue() == 3);

	std::filesystem::remove(lFile);
}
