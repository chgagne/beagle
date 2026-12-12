// Logger: messages logged through the Beagle_Log*M macros before the logger is
// initialized go to the log buffer and are emitted, in order, when it is.
// Before 4.0 such a message dereferenced the null console-level handle
// (SIGSEGV in Release, AssertException in Debug).

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <iostream>
#include <sstream>
#include <string>

TEST_CASE("A message logged before the logger is initialized is buffered, not a crash")
{
	std::ostringstream lCapture;
	std::streambuf* lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		Beagle::System::Handle lSystem = new Beagle::System;

		// Before registerParams: the logger has no console/file level yet.
		Beagle_LogBasicM(lSystem->getLogger(), "early");
		Beagle_AddToLogBufferM(lSystem->getLogger(), Beagle::Logger::eBasic, "buffered");

		lSystem->registerComponentParams();
		// Between registerParams and init.
		Beagle_LogBasicM(lSystem->getLogger(), "registered");
		// Console only: no beagle.log in the test's working directory.
		Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		lSystem->initComponents();
		Beagle_LogBasicM(lSystem->getLogger(), "after");
		lSystem->getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);

	const std::string lOut = lCapture.str();
	const std::string::size_type lEarly = lOut.find("<Log>early</Log>");
	const std::string::size_type lBuffered = lOut.find("<Log>buffered</Log>");
	const std::string::size_type lRegistered = lOut.find("<Log>registered</Log>");
	const std::string::size_type lAfter = lOut.find("<Log>after</Log>");
	INFO(lOut);
	REQUIRE(lEarly != std::string::npos);
	REQUIRE(lBuffered != std::string::npos);
	REQUIRE(lRegistered != std::string::npos);
	REQUIRE(lAfter != std::string::npos);
	CHECK(lEarly < lBuffered);
	CHECK(lBuffered < lRegistered);
	CHECK(lRegistered < lAfter);
}

TEST_CASE("Beagle_AddToLogBufferM after the logger is initialized logs directly")
{
	std::ostringstream lCapture;
	std::streambuf* lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->registerComponentParams();
		Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		lSystem->initComponents();

		CHECK_NOTHROW(Beagle_AddToLogBufferM(lSystem->getLogger(), Beagle::Logger::eBasic, "late"));
		// Above the console level (2): filtered like any other message.
		CHECK_NOTHROW(Beagle_AddToLogBufferM(lSystem->getLogger(), Beagle::Logger::eTrace, "hidden"));
		Beagle_LogBasicM(lSystem->getLogger(), "after");
		lSystem->getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);

	const std::string lOut = lCapture.str();
	const std::string::size_type lLate = lOut.find("<Log>late</Log>");
	const std::string::size_type lAfter = lOut.find("<Log>after</Log>");
	INFO(lOut);
	REQUIRE(lLate != std::string::npos);
	REQUIRE(lAfter != std::string::npos);
	CHECK(lLate < lAfter);
	CHECK(lOut.find("hidden") == std::string::npos);
}
