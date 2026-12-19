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

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <unistd.h>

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

// 4.1.0 (W1, review rows R1, R3, C8): LoggerXML flushes each device once per
// message, not once per closed element, and the Beagle_Log*M macros test the
// level before they build an entry or evaluate the message.

namespace
{

// A stream buffer that tells flushed output from output still pending: text is
// held in mPending until the stream is flushed (sync), which moves it to
// mVisible and counts the flush.
class SyncRecorderBuf : public std::streambuf
{
public:
	std::string mVisible;   // Text received before the last flush.
	std::string mPending;   // Text received since the last flush.
	unsigned    mSyncs = 0; // Number of flushes.

protected:
	int_type overflow(int_type inChar) override
	{
		if(!traits_type::eq_int_type(inChar, traits_type::eof())) mPending.push_back(traits_type::to_char_type(inChar));
		return traits_type::not_eof(inChar);
	}
	std::streamsize xsputn(const char* inData, std::streamsize inSize) override
	{
		mPending.append(inData, std::size_t(inSize));
		return inSize;
	}
	int sync() override
	{
		mVisible += mPending;
		mPending.clear();
		++mSyncs;
		return 0;
	}
};

// A nested object written like a Stats: indented elements, one-line leaves.
class NestedObject : public Beagle::Object
{
public:
	void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const override
	{
		ioStreamer.openTag("Stats", inIndent);
		ioStreamer.insertAttribute("id", "deme0");
		for(unsigned i = 0; i < 2; ++i) {
			ioStreamer.openTag("Item", inIndent);
			ioStreamer.insertAttribute("key", (i == 0) ? "a" : "b");
			ioStreamer.insertStringContent("1");
			ioStreamer.closeTag();
		}
		ioStreamer.openTag("Measure", inIndent);
		ioStreamer.insertAttribute("id", "fitness");
		const char* lNames[] = {"Avg", "Std", "Max", "Min"};
		for(const char* lName : lNames) {
			ioStreamer.openTag(lName, false);
			ioStreamer.insertStringContent("0.5");
			ioStreamer.closeTag();
		}
		ioStreamer.closeTag();
		ioStreamer.closeTag();
	}
};

// A system with its logger initialized, console only.
Beagle::System::Handle makeConsoleSystem()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->registerComponentParams();
	Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
	Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
	lSystem->initComponents();
	return lSystem;
}

void setUIntEntry(Beagle::System& ioSystem, const std::string& inKey, unsigned int inValue)
{
	Beagle::Object::Handle lEntry = ioSystem.getRegister().getEntry(inKey);
	Beagle::castHandleT<Beagle::UInt>(lEntry)->setWrappedValue(inValue);
}

}

namespace
{

// Sends std::cout to a stream buffer while it exists. The checks run between
// these scopes, so that doctest's own report (on std::cout) is not captured.
class CoutRedirect
{
public:
	explicit CoutRedirect(std::streambuf* inBuf) :
		mOld(std::cout.rdbuf(inBuf))
	{ }
	~CoutRedirect() { std::cout.rdbuf(mOld); }
	CoutRedirect(const CoutRedirect&) = delete;
	CoutRedirect& operator=(const CoutRedirect&) = delete;

private:
	std::streambuf* mOld;
};

}

TEST_CASE("LoggerXML flushes the console once at the end of each message")
{
	SyncRecorderBuf        lBuf;
	Beagle::System::Handle lSystem;
	{
		CoutRedirect lRedirect(&lBuf);
		lSystem = makeConsoleSystem();
	}
	Beagle::Logger& lLogger = lSystem->getLogger();

	unsigned lSyncs = lBuf.mSyncs;
	{
		CoutRedirect lRedirect(&lBuf);
		Beagle_LogBasicM(lLogger, "text message");
	}
	CHECK(lBuf.mVisible.find("<Log>text message</Log>") != std::string::npos);
	CHECK(lBuf.mPending.empty());
	CHECK(lBuf.mSyncs == lSyncs + 1);

	// A nested object: nine elements closed, still one flush.
	NestedObject lObject;
	lSyncs = lBuf.mSyncs;
	{
		CoutRedirect lRedirect(&lBuf);
		Beagle_LogBasicM(lLogger, lObject);
	}
	const std::string::size_type lMin = lBuf.mVisible.find("<Min>0.5</Min>");
	CHECK(lMin != std::string::npos);
	CHECK(lBuf.mVisible.find("</Log>", lMin) != std::string::npos);
	CHECK(lBuf.mPending.empty());
	CHECK(lBuf.mSyncs == lSyncs + 1);

	// Direct calls behave the same.
	lSyncs = lBuf.mSyncs;
	{
		CoutRedirect lRedirect(&lBuf);
		lLogger.logMessage("direct", Beagle::Logger::eBasic, __FILE__, "test");
	}
	CHECK(lBuf.mVisible.find("<Log>direct</Log>") != std::string::npos);
	CHECK(lBuf.mSyncs == lSyncs + 1);

	// Outside the messages the streamers flush after each element, as in 4.0.0.
	{
		CoutRedirect lRedirect(&lBuf);
		lLogger.terminate();
	}
	CHECK(lBuf.mPending.empty());
	REQUIRE(lBuf.mVisible.size() >= 10);
	CHECK(lBuf.mVisible.compare(lBuf.mVisible.size() - 10, 10, "</Beagle>\n") == 0);
}

TEST_CASE("LoggerXML writes each message completely to the log file before returning")
{
	const std::filesystem::path lPath =
		std::filesystem::temp_directory_path() / ("beagle-test-logger-" + std::to_string(::getpid()) + ".log");
	std::filesystem::remove(lPath);
	auto lReadFile = [&lPath]() {
		std::ifstream      lIn(lPath);
		std::ostringstream lOut;
		lOut << lIn.rdbuf();
		return lOut.str();
	};
	std::ostringstream     lCapture;
	Beagle::System::Handle lSystem = new Beagle::System;
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		lSystem->registerComponentParams();
		Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue(lPath.string());
		lSystem->initComponents();
		Beagle_LogBasicM(lSystem->getLogger(), "file message");
	}
	const std::string lAfterText = lReadFile();
	NestedObject      lObject;
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		Beagle_LogBasicM(lSystem->getLogger(), lObject);
	}
	const std::string lAfterObject = lReadFile();
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		lSystem->getLogger().terminate();
	}
	const std::string lAfterTerminate = lReadFile();
	std::filesystem::remove(lPath);
	std::filesystem::remove(lPath.string() + "~");

	INFO(lAfterObject);
	CHECK(lAfterText.find("<Log>file message</Log>") != std::string::npos);
	const std::string::size_type lMin = lAfterObject.find("<Min>0.5</Min>");
	REQUIRE(lMin != std::string::npos);
	CHECK(lAfterObject.find("</Log>", lMin) != std::string::npos);
	REQUIRE(lAfterTerminate.size() >= 10);
	CHECK(lAfterTerminate.compare(lAfterTerminate.size() - 10, 10, "</Beagle>\n") == 0);
}

TEST_CASE("Logger::isLogged keeps buffering before init and follows level changes")
{
	std::ostringstream     lCapture;
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Logger&        lLogger = lSystem->getLogger();
	// Not initialized, levels not registered yet: every level is kept (buffered).
	CHECK(lLogger.isLogged(Beagle::Logger::eDebug));
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		lSystem->registerComponentParams();
	}
	CHECK(lLogger.isLogged(Beagle::Logger::eDebug));
	{
		CoutRedirect           lRedirect(lCapture.rdbuf());
		Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		lSystem->initComponents();
	}

	// Defaults: console 2, file 3.
	CHECK(lLogger.isLogged(Beagle::Logger::eBasic));
	CHECK(lLogger.isLogged(Beagle::Logger::eInfo));
	CHECK_FALSE(lLogger.isLogged(Beagle::Logger::eDetailed));

	// A level raised after construction (as -OBlg.console.level=5 does) is read at once.
	setUIntEntry(*lSystem, "lg.console.level", 5);
	CHECK(lLogger.isLogged(Beagle::Logger::eTrace));
	CHECK_FALSE(lLogger.isLogged(Beagle::Logger::eVerbose));
	setUIntEntry(*lSystem, "lg.console.level", 0);
	setUIntEntry(*lSystem, "lg.file.level", 4);
	CHECK(lLogger.isLogged(Beagle::Logger::eDetailed));
	CHECK_FALSE(lLogger.isLogged(Beagle::Logger::eTrace));
	setUIntEntry(*lSystem, "lg.file.level", 0);
	CHECK_FALSE(lLogger.isLogged(Beagle::Logger::eBasic));
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		lLogger.terminate();
	}
}

TEST_CASE("A message below both levels does not evaluate its operands")
{
	std::ostringstream lCapture;
	unsigned           lCount = 0;
	auto               lTouch = [&lCount]() {
		++lCount;
		return std::string("operand");
	};
	Beagle::System::Handle lSystem;
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		lSystem = makeConsoleSystem();
		Beagle::Logger& lLogger = lSystem->getLogger();
		Beagle_LogTraceM(lLogger, "trace " << lTouch());
		Beagle_LogDetailedM(lLogger, "detailed " << lTouch());
		Beagle_LogM(lLogger, Beagle::Logger::eTrace, "any " << lTouch());
	}
	CHECK(lCount == 0);

	// Shown on the console: evaluated once and written.
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		Beagle_LogStatsM(lSystem->getLogger(), "stats " << lTouch());
	}
	CHECK(lCount == 1);

	// Raised after initialization: the next trace message is evaluated and written.
	setUIntEntry(*lSystem, "lg.console.level", 5);
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		Beagle_LogTraceM(lSystem->getLogger(), "trace " << lTouch());
		lSystem->getLogger().terminate();
	}
	CHECK(lCount == 2);

	const std::string lOut = lCapture.str();
	INFO(lOut);
	CHECK(lOut.find("<Log>stats operand</Log>") != std::string::npos);
	CHECK(lOut.find("<Log>trace operand</Log>") != std::string::npos);
	CHECK(lOut.find("detailed") == std::string::npos);
	CHECK(lOut.find("any") == std::string::npos);
}

TEST_CASE("A message logged before init still evaluates its operands and is buffered")
{
	std::ostringstream     lCapture;
	unsigned               lCount = 0;
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle_LogBasicM(lSystem->getLogger(), "early " << (++lCount));
	CHECK(lCount == 1);
	{
		CoutRedirect lRedirect(lCapture.rdbuf());
		lSystem->registerComponentParams();
		Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		lSystem->initComponents();
		lSystem->getLogger().terminate();
	}
	CHECK(lCapture.str().find("<Log>early 1</Log>") != std::string::npos);
}
