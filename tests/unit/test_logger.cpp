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
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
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

	const std::string            lOut = lCapture.str();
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
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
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

	const std::string            lOut = lCapture.str();
	const std::string::size_type lLate = lOut.find("<Log>late</Log>");
	const std::string::size_type lAfter = lOut.find("<Log>after</Log>");
	INFO(lOut);
	REQUIRE(lLate != std::string::npos);
	REQUIRE(lAfter != std::string::npos);
	CHECK(lLate < lAfter);
	CHECK(lOut.find("hidden") == std::string::npos);
}

TEST_CASE("LoggerXML::logMessage before init is buffered")
{
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		Beagle::System::Handle lSystem = new Beagle::System;
		Beagle::Logger&        lLogger = lSystem->getLogger();

		// Direct calls, not through the macros: they used to throw.
		CHECK_NOTHROW(lLogger.logMessage("early", Beagle::Logger::eBasic, __FILE__, "test"));
		Beagle_AddToLogBufferM(lLogger, Beagle::Logger::eBasic, "macro");
		CHECK_NOTHROW(lLogger.logMessage("direct2", Beagle::Logger::eBasic, __FILE__, "test"));

		lSystem->registerComponentParams();
		Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		lSystem->initComponents();
		lLogger.terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);

	const std::string            lOut = lCapture.str();
	const std::string::size_type lEarly = lOut.find("<Log>early</Log>");
	const std::string::size_type lMacro = lOut.find("<Log>macro</Log>");
	const std::string::size_type lDirect2 = lOut.find("<Log>direct2</Log>");
	INFO(lOut);
	REQUIRE(lEarly != std::string::npos);
	REQUIRE(lMacro != std::string::npos);
	REQUIRE(lDirect2 != std::string::npos);
	CHECK(lEarly < lMacro);
	CHECK(lMacro < lDirect2);
}

TEST_CASE("LoggerXML::logObject before init is buffered")
{
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		Beagle::System::Handle lSystem = new Beagle::System;
		Beagle::Logger&        lLogger = lSystem->getLogger();

		Beagle::UInt lValue(4242);
		CHECK_NOTHROW(lLogger.logObject(lValue, Beagle::Logger::eBasic, __FILE__, "test"));
		Beagle_AddToLogBufferM(lLogger, Beagle::Logger::eBasic, "macro");

		lSystem->registerComponentParams();
		Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		lSystem->initComponents();
		lLogger.terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);

	const std::string            lOut = lCapture.str();
	const std::string::size_type lObject = lOut.find("4242");
	const std::string::size_type lMacro = lOut.find("<Log>macro</Log>");
	INFO(lOut);
	REQUIRE(lObject != std::string::npos);
	REQUIRE(lMacro != std::string::npos);
	CHECK(lObject < lMacro);
}

namespace
{

// A logger whose sink always fails.
class ThrowingLogger : public Beagle::Logger
{
public:
	ThrowingLogger()
	{
		mConsoleLevel = new Beagle::UInt(Beagle::Logger::eBasic);
		mFileLevel = new Beagle::UInt(Beagle::Logger::eBasic);
		setInitializedFlag(true);
	}
	virtual void logMessage(const std::string&, unsigned int, const std::string&, const std::string&)
	{
		throw Beagle_RunTimeExceptionM("sink failure");
	}
	virtual void logObject(const Beagle::Object&, unsigned int, const std::string&, const std::string&)
	{
		throw Beagle_RunTimeExceptionM("sink failure");
	}
	virtual void terminate() { }
};

}

TEST_CASE("A log entry whose write fails does not terminate the program")
{
	ThrowingLogger     lLogger;
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cerr.rdbuf(lCapture.rdbuf());
	try {
		{
			Beagle::Logger::Entry lEntry(lLogger, Beagle::Logger::eBasic, "file.cpp", "function");
			lEntry << "text";
		}
		{
			Beagle::Logger::Entry lEntry(lLogger, Beagle::Logger::eBasic, "file.cpp", "function");
			Beagle::String        lObject("object");
			lEntry << lObject;
		}
	} catch(...) {
		std::cerr.rdbuf(lOldBuf);
		throw;
	}
	std::cerr.rdbuf(lOldBuf);
	INFO(lCapture.str());
	CHECK(lCapture.str().find("sink failure") != std::string::npos);
}
