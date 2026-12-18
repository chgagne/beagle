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

// Breeder trees: an operator name the factory does not know stops the read
// with an error, instead of being dropped from the tree without a message.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <sstream>
#include <string>

namespace
{

// Read the replacement strategy given as XML text into a new operator of
// the same name, allocated by the system's factory.
Beagle::ReplacementStrategyOp::Handle readStrategy(Beagle::System& ioSystem, const std::string& inXML)
{
	std::istringstream         lStream(inXML);
	Beagle::XML::Document      lDocument(lStream);
	Beagle::XML::ConstIterator lPos = lDocument.getFirstDataTag();
	REQUIRE(lPos);
	const std::string                     lName = lPos->getValue();
	Beagle::ReplacementStrategyOp::Handle lOp =
		Beagle::castHandleT<Beagle::ReplacementStrategyOp>(ioSystem.getFactory().getAllocator(lName)->allocate());
	lOp->setName(lName);
	lOp->readWithSystem(lPos, ioSystem);
	return lOp;
}

// The message of the exception thrown when reading inXML, or "" if none.
std::string readError(Beagle::System& ioSystem, const std::string& inXML)
{
	try {
		readStrategy(ioSystem, inXML);
	} catch(Beagle::IOException& inException) {
		return inException.getMessage();
	}
	return "";
}

// Number of CountingSelectOp constructed so far.
unsigned int gCountingSelectOps = 0;

// Random selection that counts its instances, to see how many operators a
// read allocates.
class CountingSelectOp : public Beagle::EC::SelectRandomOp
{
public:
	typedef Beagle::AllocatorT<CountingSelectOp, Beagle::EC::SelectRandomOp::Alloc> Alloc;
	CountingSelectOp() :
		Beagle::EC::SelectRandomOp("ec.repro.prob", "CountingSelectOp")
	{
		++gCountingSelectOps;
	}
};

Beagle::System::Handle makeBitStrSystem()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	return lSystem;
}

}

TEST_CASE("A breeder tree of known operators is read in full")
{
	Beagle::System::Handle                lSystem = makeBitStrSystem();
	Beagle::ReplacementStrategyOp::Handle lOp = readStrategy(*lSystem,
	                                                         "<MuPlusLambdaOp><BitStr-MutationFlipBitOp><SelectRandomOp/></BitStr-MutationFlipBitOp></MuPlusLambdaOp>");
	Beagle::BreederNode::Handle           lRoot = lOp->getRootNode();
	REQUIRE(lRoot.getPointer() != nullptr);
	CHECK(lRoot->getBreederOp()->getName() == "BitStr-MutationFlipBitOp");
	REQUIRE(lRoot->getFirstChild().getPointer() != nullptr);
	CHECK(lRoot->getFirstChild()->getBreederOp()->getName() == "SelectRandomOp");
}

TEST_CASE("An unknown operator at the top of a breeder tree stops the read")
{
	// The maxfctfloat 1+1-es case: an ES operator in a program without the
	// ES package used to leave the replacement strategy with no tree.
	Beagle::System::Handle lSystem = makeBitStrSystem();
	const std::string      lError = readError(*lSystem,
	                                          "<MuPlusLambdaOp><ES-AdaptOneFifthRuleOp><SelectRandomOp/></ES-AdaptOneFifthRuleOp></MuPlusLambdaOp>");
	CHECK(lError.find("Operator named 'ES-AdaptOneFifthRuleOp' is unknown to the object factory!") != std::string::npos);
}

TEST_CASE("An unknown operator inside a breeder tree stops the read")
{
	Beagle::System::Handle lSystem = makeBitStrSystem();
	const std::string      lError = readError(*lSystem,
	                                          "<MuPlusLambdaOp><BitStr-MutationFlipBitOp><NoSuchSelectOp/></BitStr-MutationFlipBitOp></MuPlusLambdaOp>");
	CHECK(lError.find("Operator named 'NoSuchSelectOp' is unknown to the object factory!") != std::string::npos);
}

TEST_CASE("Operators read under a legacy name take the current name")
{
	// The name an operator is read with is the name it is written back with
	// (milestones, -OBdump, logs): a legacy name read from a configuration
	// must not be written back.
	Beagle::System::Handle                lSystem = makeBitStrSystem();
	Beagle::ReplacementStrategyOp::Handle lOp = readStrategy(*lSystem,
	                                                         "<MuPlusLambdaOp><GA-MutationFlipBitStrOp>"
	                                                         "<GA-CrossoverOnePointBitStrOp><SelectRandomOp/><SelectRandomOp/></GA-CrossoverOnePointBitStrOp>"
	                                                         "</GA-MutationFlipBitStrOp></MuPlusLambdaOp>");
	Beagle::BreederNode::Handle           lRoot = lOp->getRootNode();
	REQUIRE(lRoot.getPointer() != nullptr);
	CHECK(lRoot->getBreederOp()->getName() == "BitStr-MutationFlipBitOp");
	REQUIRE(lRoot->getFirstChild().getPointer() != nullptr);
	CHECK(lRoot->getFirstChild()->getBreederOp()->getName() == "BitStr-CrossoverOnePointOp");

	Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
	std::istringstream      lStream(
		"<Evolver><BootStrapSet><GA-InitBitStrOp/></BootStrapSet>"
		"<MainLoopSet><GA-MutationFlipBitStrOp/></MainLoopSet></Evolver>");
	Beagle::XML::Document lDocument(lStream);
	lEvolver->readWithSystem(lDocument.getFirstDataTag(), *lSystem);
	REQUIRE(lEvolver->getBootStrapSet().size() == 1);
	CHECK(lEvolver->getBootStrapSet()[0]->getName() == "BitStr-InitUniformOp");
	REQUIRE(lEvolver->getMainLoopSet().size() == 1);
	CHECK(lEvolver->getMainLoopSet()[0]->getName() == "BitStr-MutationFlipBitOp");
}

TEST_CASE("Reading a breeder tree allocates each operator once")
{
	Beagle::System::Handle lSystem = makeBitStrSystem();
	lSystem->getFactory().insertAllocator("CountingSelectOp", new CountingSelectOp::Alloc);
	gCountingSelectOps = 0;
	readStrategy(*lSystem, "<MuPlusLambdaOp><CountingSelectOp/><CountingSelectOp/></MuPlusLambdaOp>");
	CHECK(gCountingSelectOps == 2);
	gCountingSelectOps = 0;
	readStrategy(*lSystem,
	             "<MuPlusLambdaOp><BitStr-CrossoverOnePointOp><CountingSelectOp/><CountingSelectOp/></BitStr-CrossoverOnePointOp></MuPlusLambdaOp>");
	CHECK(gCountingSelectOps == 2);
}
