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

// 4.1.0 wave 1, task 1: Pointer::swap, the genotype save and restore of
// GP::Individual::run and GP::ADF::invoke, and the protected division.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

#include <climits>
#include <functional>
#include <string>
#include <vector>

namespace
{

// The value of a register entry, to change it before the components are initialized.
template <class T>
T& entry(Beagle::Register& ioRegister, const std::string& inKey)
{
	Beagle::Object::Handle lEntry = ioRegister[inKey];
	REQUIRE(lEntry.getPointer() != nullptr);
	return Beagle::castObjectT<T&>(*lEntry);
}

// A GP system on one primitive set, with a silent logger, initialized.
Beagle::System::Handle makeInitializedGPSystem(Beagle::GP::PrimitiveSet::Handle inSet)
{
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSuperSet->insert(inSet);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::GP::PackageBase(lSuperSet));
	lSystem->replaceComponentsByConcepts();
	lSystem->registerComponentParams();
	Beagle::Register& lRegister = lSystem->getRegister();
	entry<Beagle::UInt>(lRegister, "lg.console.level").getWrappedValue() = 0;
	entry<Beagle::String>(lRegister, "lg.file.name").getWrappedValue() = "";
	lSystem->initComponents();
	return lSystem;
}

Beagle::GP::Context::Handle makeContext(Beagle::System::Handle ioSystem, Beagle::GP::Individual::Handle inIndividual)
{
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		ioSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(ioSystem);
	lContext->setIndividualHandle(inIndividual);
	return lContext;
}

// A tree from a list of nodes (primitive, subtree size), on primitive set 0.
Beagle::GP::Tree::Handle makeTree(const std::vector<Beagle::GP::Node>& inNodes)
{
	Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
	lTree->setPrimitiveSetIndex(0);
	for(const Beagle::GP::Node& lNode : inNodes) lTree->push_back(lNode);
	return lTree;
}

// Boolean primitives AND, A (true) and B (false).
Beagle::GP::PrimitiveSet::Handle makeBoolSet()
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::And);
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("B", Beagle::Bool(false)));
	return lSet;
}

// Runs the protected division of X by Y (tokens of type T) and returns the result.
template <class T, class DivideType>
T divide(T inX, T inY)
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new DivideType);
	lSet->insert(new Beagle::GP::TokenT<T>("X", inX));
	lSet->insert(new Beagle::GP::TokenT<T>("Y", inY));
	Beagle::System::Handle         lSystem = makeInitializedGPSystem(lSet);
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree({Beagle::GP::Node(lSet->getPrimitiveByName("DIV"), 3),
	                                 Beagle::GP::Node(lSet->getPrimitiveByName("X"), 1),
	                                 Beagle::GP::Node(lSet->getPrimitiveByName("Y"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	T                           lResult;
	lIndividual->run(lResult, *lContext);
	return lResult;
}

}

TEST_CASE("Pointer::swap exchanges the targets and keeps both reference counts")
{
	Beagle::Pointer lFirst = new Beagle::Object;
	Beagle::Pointer lSecond = new Beagle::Object;
	Beagle::Pointer lFirstCopy = lFirst;
	Beagle::Object* lFirstObject = lFirst.getPointer();
	Beagle::Object* lSecondObject = lSecond.getPointer();
	REQUIRE(lFirstObject->getRefCounter() == 2);
	REQUIRE(lSecondObject->getRefCounter() == 1);
	lFirst.swap(lSecond);
	CHECK(lFirst.getPointer() == lSecondObject);
	CHECK(lSecond.getPointer() == lFirstObject);
	CHECK(lFirstObject->getRefCounter() == 2);
	CHECK(lSecondObject->getRefCounter() == 1);

	// With a NULL pointer, and twice: back to the start.
	Beagle::Pointer lNull;
	lNull.swap(lSecond);
	CHECK(lSecond.getPointer() == nullptr);
	CHECK(lNull.getPointer() == lFirstObject);
	CHECK(lFirstObject->getRefCounter() == 2);
	lNull.swap(lSecond);
	CHECK(lSecond.getPointer() == lFirstObject);
	CHECK(lNull.getPointer() == nullptr);
}

TEST_CASE("PointerT::swap exchanges typed handles and keeps both reference counts")
{
	Beagle::GP::Tree::Handle lFirst = new Beagle::GP::Tree;
	Beagle::GP::Tree::Handle lSecond = new Beagle::GP::Tree;
	Beagle::GP::Tree*        lFirstTree = lFirst.getPointer();
	Beagle::GP::Tree*        lSecondTree = lSecond.getPointer();
	lFirst.swap(lSecond);
	CHECK(lFirst.getPointer() == lSecondTree);
	CHECK(lSecond.getPointer() == lFirstTree);
	CHECK(lFirstTree->getRefCounter() == 1);
	CHECK(lSecondTree->getRefCounter() == 1);
}

TEST_CASE("GP::Context::swapGenotypeHandle exchanges the context's tree without counting")
{
	Beagle::System::Handle      lSystem = makeInitializedGPSystem(makeBoolSet());
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, new Beagle::GP::Individual);
	Beagle::GP::Tree::Handle    lInContext = new Beagle::GP::Tree;
	Beagle::GP::Tree::Handle    lOutside = new Beagle::GP::Tree;
	lContext->setGenotypeHandle(lInContext);
	Beagle::GP::Tree* lInContextTree = lInContext.getPointer();
	Beagle::GP::Tree* lOutsideTree = lOutside.getPointer();
	REQUIRE(lInContextTree->getRefCounter() == 2);
	REQUIRE(lOutsideTree->getRefCounter() == 1);
	lContext->swapGenotypeHandle(lOutside);
	CHECK(lContext->getGenotypeHandle().getPointer() == lOutsideTree);
	CHECK(lOutside.getPointer() == lInContextTree);
	CHECK(lInContextTree->getRefCounter() == 2);
	CHECK(lOutsideTree->getRefCounter() == 1);
}

TEST_CASE("GP::Individual::run restores the context's genotype after a normal run")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	Beagle::System::Handle           lSystem = makeInitializedGPSystem(lSet);
	Beagle::GP::Individual::Handle   lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree({Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 3),
	                                 Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1),
	                                 Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	Beagle::GP::Tree::Handle    lOther = new Beagle::GP::Tree;
	lContext->setGenotypeHandle(lOther);
	lContext->setGenotypeIndex(7);
	const unsigned int lTreeCount = (*lIndividual)[0]->getRefCounter();
	Beagle::Bool       lResult(false);
	lIndividual->run(lResult, *lContext);
	CHECK(lResult.getWrappedValue() == true);
	CHECK(lContext->getGenotypeHandle().getPointer() == lOther.getPointer());
	CHECK(lContext->getGenotypeIndex() == 7);
	CHECK(lOther->getRefCounter() == 2);
	CHECK((*lIndividual)[0]->getRefCounter() == lTreeCount);
}

TEST_CASE("GP::Individual::run restores the context's genotype after MaxNodesExecutionException")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	Beagle::System::Handle           lSystem = makeInitializedGPSystem(lSet);
	Beagle::GP::Individual::Handle   lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree({Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 3),
	                                 Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1),
	                                 Beagle::GP::Node(lSet->getPrimitiveByName("B"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	Beagle::GP::Tree::Handle    lOther = new Beagle::GP::Tree;
	lContext->setGenotypeHandle(lOther);
	lContext->setGenotypeIndex(7);
	lContext->setAllowedNodesExecution(2);
	const unsigned int lTreeCount = (*lIndividual)[0]->getRefCounter();
	Beagle::Bool       lResult(false);
	CHECK_THROWS_AS(lIndividual->run(lResult, *lContext), Beagle::GP::MaxNodesExecutionException);
	CHECK(lContext->getNodesExecutionCount() == 3);
	CHECK(lContext->getGenotypeHandle().getPointer() == lOther.getPointer());
	CHECK(lContext->getGenotypeIndex() == 7);
	CHECK(lOther->getRefCounter() == 2);
	CHECK((*lIndividual)[0]->getRefCounter() == lTreeCount);
}

TEST_CASE("GP::Context::incrementNodesExecuted throws only past the limit")
{
	Beagle::System::Handle      lSystem = makeInitializedGPSystem(makeBoolSet());
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, new Beagle::GP::Individual);
	lContext->setNodesExecutionCount(0);
	lContext->setAllowedNodesExecution(2);
	CHECK_NOTHROW(lContext->incrementNodesExecuted());
	CHECK_NOTHROW(lContext->incrementNodesExecuted());
	try {
		lContext->incrementNodesExecuted();
		FAIL("no exception");
	} catch(Beagle::GP::MaxNodesExecutionException& inException) {
		CHECK(inException.getNodesExecuted() == 3);
		CHECK(inException.getMaxNodesAllowed() == 2);
	}
	CHECK(lContext->getNodesExecutionCount() == 3);
	lContext->setAllowedNodesExecution(UINT_MAX);
	CHECK_NOTHROW(lContext->incrementNodesExecuted());
}

TEST_CASE("GP::Context::checkExecutionTime throws only with a limit that is past")
{
	Beagle::System::Handle      lSystem = makeInitializedGPSystem(makeBoolSet());
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, new Beagle::GP::Individual);
	lContext->getExecutionTimer().reset();
	lContext->setAllowedExecutionTime(0.0);
	CHECK_NOTHROW(lContext->checkExecutionTime());
	lContext->setAllowedExecutionTime(1000.0);
	CHECK_NOTHROW(lContext->checkExecutionTime());
	lContext->setAllowedExecutionTime(1e-300);
	while(lContext->getExecutionTimer().getValue() <= 1e-300) { }
	CHECK_THROWS_AS(lContext->checkExecutionTime(), Beagle::GP::MaxTimeExecutionException);
}

TEST_CASE("GP::Divide keeps its protected division on doubles")
{
	using Beagle::Double;
	using Beagle::GP::Divide;
	CHECK(divide<Double, Divide>(Double(1.0), Double(2.0)).getWrappedValue() == 0.5);
	CHECK(divide<Double, Divide>(Double(3.0), Double(0.0)).getWrappedValue() == 1.0);
	CHECK(divide<Double, Divide>(Double(3.0), Double(0.0005)).getWrappedValue() == 1.0);
	CHECK(divide<Double, Divide>(Double(3.0), Double(-0.0005)).getWrappedValue() == 1.0);
	CHECK(divide<Double, Divide>(Double(3.0), Double(0.001)).getWrappedValue() == 3.0 / 0.001);
	CHECK(divide<Double, Divide>(Double(3.0), Double(-0.001)).getWrappedValue() == 3.0 / -0.001);
	CHECK(divide<Double, Divide>(Double(-7.0), Double(3.0)).getWrappedValue() == -7.0 / 3.0);
}

TEST_CASE("GP::DivideT on integers has zero bounds and protects only the division by zero")
{
	using Beagle::Int;
	using IntDivide = Beagle::GP::DivideT<Int>;
	CHECK(divide<Int, IntDivide>(Int(7), Int(2)).getWrappedValue() == 3);
	CHECK(divide<Int, IntDivide>(Int(7), Int(0)).getWrappedValue() == 1);
	CHECK(divide<Int, IntDivide>(Int(7), Int(-1)).getWrappedValue() == -7);
	CHECK(divide<Int, IntDivide>(Int(-9), Int(3)).getWrappedValue() == -3);
}
