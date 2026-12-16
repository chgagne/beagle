// Core value parsing and access checks: ArrayT and Vector reading, the str2*
// conversions, the ContainerT bounds assertion, the castHandleT message and
// the ordering of Map pairs.

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <string>
#include <typeinfo>

namespace
{

Beagle::XML::Node stringNode(const std::string& inValue)
{
	return Beagle::XML::Node(inValue, Beagle::XML::eString);
}

}

TEST_CASE("ArrayT::read of an empty string or a null iterator gives an empty array")
{
	// An empty array is written as an empty string, so reading it back must give
	// an empty array, not one element with an indeterminate value (ledger coreA-06).
	Beagle::UIntArray lArray(2, 7);
	Beagle::XML::Node lEmpty = stringNode("");
	lArray.read(Beagle::XML::ConstIterator(&lEmpty));
	CHECK(lArray.size() == 0);

	Beagle::DoubleArray lDoubles(3, 1.5);
	lDoubles.read(Beagle::XML::ConstIterator());
	CHECK(lDoubles.size() == 0);
}

TEST_CASE("ArrayT::read ignores a trailing comma")
{
	Beagle::DoubleArray lArray;
	Beagle::XML::Node   lNode = stringNode("1,2,");
	lArray.read(Beagle::XML::ConstIterator(&lNode));
	REQUIRE(lArray.size() == 2);
	CHECK(lArray[0] == 1.0);
	CHECK(lArray[1] == 2.0);
}

TEST_CASE("Vector::read of an empty string, a null iterator or a trailing comma")
{
	Beagle::Vector    lVector(3, 1.5);
	Beagle::XML::Node lEmpty = stringNode("");
	lVector.read(Beagle::XML::ConstIterator(&lEmpty));
	CHECK(lVector.eigen().size() == 0);

	Beagle::Vector lFromNull(3, 1.5);
	lFromNull.read(Beagle::XML::ConstIterator());
	CHECK(lFromNull.eigen().size() == 0);

	Beagle::Vector    lTrailing;
	Beagle::XML::Node lNode = stringNode("1,2,");
	lTrailing.read(Beagle::XML::ConstIterator(&lNode));
	REQUIRE(lTrailing.eigen().size() == 2);
	CHECK(lTrailing.eigen()[0] == 1.0);
	CHECK(lTrailing.eigen()[1] == 2.0);
}

TEST_CASE("str2int, str2uint and str2dbl of an empty or blank string give zero")
{
	// operator>> leaves its target untouched when the stream holds no character
	// to read, so the result was the indeterminate value of an uninitialised
	// local (ledger coreA-08). Zero is what a non-numeric text such as "abc" gives.
	for(const char* lText : {"", "   "}) {
		CAPTURE(lText);
		CHECK(Beagle::str2int(lText) == 0);
		CHECK(Beagle::str2uint(lText) == 0);
		CHECK(Beagle::str2dbl(lText) == 0.0);
	}
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("ContainerT bounds assertion rejects any index of an empty container (Debug)")
{
	// size()-1 wrapped to the largest value on an empty container, so the
	// assertion accepted every index (ledger coreA-16).
	Beagle::Individual lIndividual;
	CHECK_THROWS_AS(lIndividual[0], Beagle::AssertException);
	const Beagle::Individual& lConst = lIndividual;
	CHECK_THROWS_AS(lConst[0], Beagle::AssertException);
	CHECK_THROWS_AS(lIndividual.at(0), Beagle::AssertException);
	CHECK_THROWS_AS(lConst.at(0), Beagle::AssertException);
}

TEST_CASE("castHandleT names the type of the object, not of the handle (Debug)")
{
	// The message gave typeid of the handle, always Beagle::PointerT<...>
	// (ledger coreA-17).
	Beagle::Object::Handle       lHandle = new Beagle::Int(3);
	const Beagle::Object::Handle lConstHandle = lHandle;
	const std::string            lIntName = typeid(Beagle::Int).name();
	try {
		Beagle::castHandleT<Beagle::Double>(lHandle);
		FAIL("castHandleT accepted an Int as a Double");
	} catch(const Beagle::BadCastException& lException) {
		CHECK(lException.getMessage().find(std::string("Type of the object to cast: ") + lIntName) != std::string::npos);
	}
	try {
		Beagle::castHandleT<Beagle::Double>(lConstHandle);
		FAIL("castHandleT accepted an Int as a Double");
	} catch(const Beagle::BadCastException& lException) {
		CHECK(lException.getMessage().find(std::string("Type of the object to cast: ") + lIntName) != std::string::npos);
	}
}
#endif // BEAGLE_NDEBUG
