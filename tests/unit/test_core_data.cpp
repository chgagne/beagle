// Core data and I/O (Phase 10, PR D): the logger's entries and XML devices,
// the compound assignments of the numeric wrappers, the readers of matrices,
// vectors, wrappers, statistics, maps, vivariums, histories, individual bags
// and CSV data sets, the XML finder, the string hash and the bound-check
// assertion. Each case reproduces a defect logged by the PR C writers (ledger
// tags in the comments): the reader must refuse malformed input with a Beagle
// exception, or keep the value it was given.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace core_data_test
{

Beagle::XML::Node stringNode(const std::string& inValue)
{
	return Beagle::XML::Node(inValue, Beagle::XML::eString);
}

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

// A bit string individual of the system's concept (4 bits), with no fitness.
Beagle::Individual::Handle makeIndividual(Beagle::System& ioSystem)
{
	Beagle::Individual::Handle lIndividual = Beagle::castHandleT<Beagle::Individual>(
		ioSystem.getFactory().getConceptAllocator("Individual")->allocate());
	Beagle::BitStr::BitString::Handle lGenotype = Beagle::castHandleT<Beagle::BitStr::BitString>(
		ioSystem.getFactory().getConceptAllocator("Genotype")->allocate());
	for(int i = 0; i < 4; ++i) lGenotype->push_back(true);
	lIndividual->push_back(lGenotype);
	return lIndividual;
}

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

// Runs inBody with std::cout captured; returns what was written.
template <class Function>
std::string captureCout(Function inBody)
{
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		inBody();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	return lCapture.str();
}

// The text of inObject written by its own write() method.
template <class T>
std::string writeObject(const T& inObject)
{
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		inObject.write(lStreamer, false);
	}
	return lOSS.str();
}

// Sets lg.console.level.
void setConsoleLevel(Beagle::System& ioSystem, unsigned int inLevel)
{
	Beagle::Object::Handle lLevel = ioSystem.getRegister().getEntry("lg.console.level");
	Beagle::castHandleT<Beagle::UInt>(lLevel)->setWrappedValue(inLevel);
}

// A system with a console-only logger, whose console level is inConsoleLevel at init().
Beagle::System::Handle makeConsoleSystem(unsigned int inConsoleLevel)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->registerComponentParams();
	Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
	Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
	setConsoleLevel(*lSystem, inConsoleLevel);
	lSystem->initComponents();
	return lSystem;
}

}  // namespace core_data_test

using namespace core_data_test;


// [Core-4] Two objects streamed into an empty entry: the first one was replaced
// by the second and never logged.
TEST_CASE("Logger::Entry logs every object streamed into it")
{
	const std::string lOut = captureCout([] {
		Beagle::System::Handle lSystem = makeConsoleSystem(2);
		Beagle::String         lFirst("first-object");
		Beagle::String         lSecond("second-object");
		{
			Beagle::Logger::Entry lEntry(lSystem->getLogger(), Beagle::Logger::eBasic, "file", "function");
			lEntry << lFirst;
			lEntry << lSecond;
		}
		lSystem->getLogger().terminate();
	});
	INFO(lOut);
	const std::string::size_type lFirst = lOut.find("first-object");
	const std::string::size_type lSecond = lOut.find("second-object");
	REQUIRE(lFirst != std::string::npos);
	REQUIRE(lSecond != std::string::npos);
	CHECK(lFirst < lSecond);
}


// [Core-4] A console level raised from 0 after init() wrote Log elements
// outside any XML document (no header, no Beagle and Logger elements).
TEST_CASE("LoggerXML opens the console document when the console is turned on after init")
{
	const std::string lOut = captureCout([] {
		Beagle::System::Handle lSystem = makeConsoleSystem(0);
		setConsoleLevel(*lSystem, 2);
		Beagle_LogBasicM(lSystem->getLogger(), "late-message");
		lSystem->getLogger().terminate();
	});
	INFO(lOut);
	const std::string::size_type lHeader = lOut.find("<?xml");
	const std::string::size_type lLogger = lOut.find("<Logger>");
	const std::string::size_type lMessage = lOut.find("<Log>late-message</Log>");
	const std::string::size_type lEnd = lOut.find("</Beagle>");
	REQUIRE(lMessage != std::string::npos);
	REQUIRE(lHeader != std::string::npos);
	REQUIRE(lLogger != std::string::npos);
	REQUIRE(lEnd != std::string::npos);
	CHECK(lHeader < lLogger);
	CHECK(lLogger < lMessage);
	CHECK(lMessage < lEnd);
}


// [Core-4] Turning the console off after init() left its document unclosed.
TEST_CASE("LoggerXML closes the console document when the console is turned off after init")
{
	const std::string lOut = captureCout([] {
		Beagle::System::Handle lSystem = makeConsoleSystem(2);
		Beagle_LogBasicM(lSystem->getLogger(), "early-message");
		setConsoleLevel(*lSystem, 0);
		lSystem->getLogger().terminate();
	});
	INFO(lOut);
	CHECK(lOut.find("<Log>early-message</Log>") != std::string::npos);
	CHECK(lOut.find("</Beagle>") != std::string::npos);
}


// [Core-4] [Core-6] [Core-1] operator/= with a fundamental right operand
// returned a copy, unlike the other compound assignments; Double and Float
// returned copies for all of them.
TEST_CASE("The compound assignments of the numeric wrappers return a reference")
{
	Beagle::Char   lChar(8);
	Beagle::UChar  lUChar(8);
	Beagle::Short  lShort(8);
	Beagle::UShort lUShort(8);
	Beagle::Int    lInt(8);
	Beagle::UInt   lUInt(8);
	Beagle::Long   lLong(8);
	Beagle::ULong  lULong(8);
	Beagle::Float  lFloat(8.f);
	Beagle::Double lDouble(8.);
	CHECK(std::is_lvalue_reference<decltype(lChar /= char(2))>::value);
	CHECK(std::is_lvalue_reference<decltype(lUChar /= (unsigned char)2)>::value);
	CHECK(std::is_lvalue_reference<decltype(lShort /= short(2))>::value);
	CHECK(std::is_lvalue_reference<decltype(lUShort /= (unsigned short)2)>::value);
	CHECK(std::is_lvalue_reference<decltype(lInt /= 2)>::value);
	CHECK(std::is_lvalue_reference<decltype(lUInt /= 2u)>::value);
	CHECK(std::is_lvalue_reference<decltype(lLong /= 2l)>::value);
	CHECK(std::is_lvalue_reference<decltype(lULong /= 2ul)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat += 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat += lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat -= 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat -= lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat *= 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat *= lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat /= 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat /= lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble += 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble += lDouble)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble -= 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble -= lDouble)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble *= 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble *= lDouble)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble /= 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble /= lDouble)>::value);
	// The value itself is changed in place.
	lInt /= 2;
	CHECK(lInt.getWrappedValue() == 4);
	lDouble /= 2.;
	CHECK(lDouble.getWrappedValue() == 4.);
}


// [Core-4] A trailing ';' threw std::runtime_error, not a Beagle exception.
TEST_CASE("Matrix::parse refuses a malformed matrix with a Beagle::IOException")
{
	Beagle::Matrix    lMatrix;
	Beagle::XML::Node lTrailing = stringNode("1,2;3,4;");
	CHECK_THROWS_AS(lMatrix.read(Beagle::XML::ConstIterator(&lTrailing)), Beagle::IOException);
	Beagle::XML::Node lRagged = stringNode("1,2;3");
	CHECK_THROWS_AS(lMatrix.read(Beagle::XML::ConstIterator(&lRagged)), Beagle::IOException);
	Beagle::XML::Node lGood = stringNode("1,2;3,4");
	lMatrix.read(Beagle::XML::ConstIterator(&lGood));
	CHECK(lMatrix.eigen().rows() == 2);
	CHECK(lMatrix.eigen().cols() == 2);
}
