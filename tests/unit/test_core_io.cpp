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

TEST_CASE("IsLessMapPairPredicate orders pairs by key, then by value")
{
	// The predicate required both the key and the value to be less, so pairs
	// with equal keys and different values, or with a smaller key and a larger
	// value, compared as equivalent (ledger coreA-15).
	Beagle::IsLessMapPairPredicate                       lLess;
	const std::pair<std::string, Beagle::Object::Handle> lA1("a", new Beagle::Int(1));
	const std::pair<std::string, Beagle::Object::Handle> lA2("a", new Beagle::Int(2));
	const std::pair<std::string, Beagle::Object::Handle> lB0("b", new Beagle::Int(0));
	CHECK(lLess(lA1, lA2));
	CHECK_FALSE(lLess(lA2, lA1));
	CHECK(lLess(lA2, lB0));
	CHECK_FALSE(lLess(lB0, lA2));
	CHECK_FALSE(lLess(lA1, lA1));

	Beagle::Map lLeft, lRight;
	lLeft["a"] = new Beagle::Int(1);
	lRight["a"] = new Beagle::Int(2);
	CHECK(lLeft.isLess(lRight));
	CHECK_FALSE(lRight.isLess(lLeft));
}
