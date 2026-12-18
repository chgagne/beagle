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

// GP::Argument in ePreCompute mode: pushExecutionContext computes the
// arguments of the called tree into a cache (the case used to fall through
// to the default branch and throw).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

namespace
{

// A call with two arguments, standing in for the invoker of an ADF.
class TwoArgCall : public Beagle::GP::Primitive
{
public:
	TwoArgCall() :
		Beagle::GP::Primitive(2, "TWOARGS")
	{ }
	virtual void execute(Beagle::GP::Datum&, Beagle::GP::Context&) { }
};

}

TEST_CASE("Argument in ePreCompute mode pushes its cache without throwing")
{
	Beagle::System::Handle   lSystem = new Beagle::System;
	Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
	lTree->push_back(Beagle::GP::Node(new TwoArgCall, 3));
	lTree->push_back(Beagle::GP::Node(new Beagle::GP::TokenT<Beagle::Double>("A", Beagle::Double(1.5)), 1));
	lTree->push_back(Beagle::GP::Node(new Beagle::GP::TokenT<Beagle::Double>("B", Beagle::Double(2.5)), 1));

	Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
	lContext->setSystemHandle(lSystem);
	lContext->setGenotypeHandle(lTree);
	lContext->pushCallStack(0);

	Beagle::GP::ArgumentT<Beagle::Double> lArg(Beagle::GP::Argument::ePreCompute, 1);
	CHECK_NOTHROW(lArg.pushExecutionContext(2, *lContext));

	Beagle::Double lResult;
	lArg.execute(lResult, *lContext);
	CHECK(lResult == 2.5);

	lArg.popExecutionContext();
}

TEST_CASE("GP-1: an argument allocated by the factory (GP-Argument) is a usable Double generator")
{
	Beagle::System::Handle                lSystem = new Beagle::System;
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSystem->addPackage(new Beagle::GP::PackageBase(lSuperSet));
	Beagle::GP::Argument::Handle lArg =
		Beagle::castHandleT<Beagle::GP::Argument>(lSystem->getFactory().getAllocator("GP-Argument")->allocate());
	REQUIRE(lArg.getPointer() != nullptr);
	CHECK(lArg->getName() == "ARG");
	Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
	lContext->setSystemHandle(lSystem);
	CHECK(lArg->getReturnType(*lContext) == &typeid(Beagle::Double));
	Beagle::GP::Argument::Handle lInstance = lArg->generateArgument(1);
	CHECK(lInstance->getReturnType(*lContext) == &typeid(Beagle::Double));
}
