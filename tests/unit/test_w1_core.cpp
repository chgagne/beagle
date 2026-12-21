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
// 4.1.0 wave 2, task 1: move operations on Pointer and PointerT, the moving
// Context setters and the element exchange of the EC crossover templates.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"
#include "Beagle/LinGP.hpp"

#include <algorithm>
#include <climits>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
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

TEST_CASE("Pointer and PointerT have noexcept move operations, and so do the structs that hold handles")
{
	CHECK(std::is_nothrow_move_constructible<Beagle::Pointer>::value);
	CHECK(std::is_nothrow_move_assignable<Beagle::Pointer>::value);
	CHECK(std::is_nothrow_move_constructible<Beagle::GP::Tree::Handle>::value);
	CHECK(std::is_nothrow_move_assignable<Beagle::GP::Tree::Handle>::value);
	CHECK(std::is_nothrow_move_constructible<Beagle::GP::Node>::value);
	CHECK(std::is_nothrow_move_assignable<Beagle::GP::Node>::value);
	CHECK(std::is_nothrow_move_constructible<Beagle::HallOfFame::Entry>::value);
	CHECK(std::is_nothrow_move_assignable<Beagle::HallOfFame::Entry>::value);
}

TEST_CASE("Pointer move construction and move assignment steal the object without counting")
{
	Beagle::Pointer lSource = new Beagle::Object;
	Beagle::Object* lObject = lSource.getPointer();
	REQUIRE(lObject->getRefCounter() == 1);

	Beagle::Pointer lTarget(std::move(lSource));
	CHECK(lSource.getPointer() == nullptr);
	CHECK(lTarget.getPointer() == lObject);
	CHECK(lObject->getRefCounter() == 1);

	// Move assignment releases the target's object (here kept alive by a copy).
	Beagle::Pointer lOther = new Beagle::Object;
	Beagle::Pointer lOtherCopy = lOther;
	Beagle::Object* lOtherObject = lOther.getPointer();
	REQUIRE(lOtherObject->getRefCounter() == 2);
	lOther = std::move(lTarget);
	CHECK(lTarget.getPointer() == nullptr);
	CHECK(lOther.getPointer() == lObject);
	CHECK(lObject->getRefCounter() == 1);
	CHECK(lOtherObject->getRefCounter() == 1);

	// A moved-from pointer can be assigned again.
	lTarget = lOtherCopy;
	CHECK(lTarget.getPointer() == lOtherObject);
	CHECK(lOtherObject->getRefCounter() == 2);

	// Moving a NULL pointer gives NULL and releases the target's object.
	Beagle::Pointer lNull;
	lTarget = std::move(lNull);
	CHECK(lTarget.getPointer() == nullptr);
	CHECK(lOtherObject->getRefCounter() == 1);
}

TEST_CASE("Pointer self-move-assignment keeps the object")
{
	Beagle::Pointer  lHandle = new Beagle::Object;
	Beagle::Object*  lObject = lHandle.getPointer();
	Beagle::Pointer& lAlias = lHandle;
	lHandle = std::move(lAlias);
	CHECK(lHandle.getPointer() == lObject);
	CHECK(lObject->getRefCounter() == 1);

	Beagle::GP::Tree::Handle  lTree = new Beagle::GP::Tree;
	Beagle::GP::Tree*         lTreeObject = lTree.getPointer();
	Beagle::GP::Tree::Handle& lTreeAlias = lTree;
	lTree = std::move(lTreeAlias);
	CHECK(lTree.getPointer() == lTreeObject);
	CHECK(lTreeObject->getRefCounter() == 1);
}

TEST_CASE("PointerT move operations steal the object, also into a base handle")
{
	Beagle::GP::Tree::Handle lSource = new Beagle::GP::Tree;
	Beagle::GP::Tree*        lTree = lSource.getPointer();
	Beagle::GP::Tree::Handle lTarget(std::move(lSource));
	CHECK(lSource.getPointer() == nullptr);
	CHECK(lTarget.getPointer() == lTree);
	CHECK(lTree->getRefCounter() == 1);

	Beagle::GP::Tree::Handle lOther = new Beagle::GP::Tree;
	lOther = std::move(lTarget);
	CHECK(lTarget.getPointer() == nullptr);
	CHECK(lOther.getPointer() == lTree);
	CHECK(lTree->getRefCounter() == 1);

	Beagle::Genotype::Handle lBase(std::move(lOther));
	CHECK(lOther.getPointer() == nullptr);
	CHECK(lBase.getPointer() == lTree);
	CHECK(lTree->getRefCounter() == 1);

	Beagle::Object::Handle lObject;
	lObject = std::move(lBase);
	CHECK(lBase.getPointer() == nullptr);
	CHECK(lObject.getPointer() == lTree);
	CHECK(lTree->getRefCounter() == 1);
}

TEST_CASE("Growing a vector of handles and sorting it leave every count unchanged")
{
	std::vector<Beagle::Object*>        lObjects;
	std::vector<Beagle::Object::Handle> lHandles;
	for(unsigned int i = 0; i < 100; ++i) {
		lHandles.push_back(new Beagle::Object);
		lObjects.push_back(lHandles.back().getPointer());
	}
	for(Beagle::Object* lObject : lObjects) CHECK(lObject->getRefCounter() == 1);

	// The comparison sees every object with its single handle: no copy is held
	// aside while the sort moves the elements.
	bool lOnlyOne = true;
	std::sort(lHandles.begin(), lHandles.end(),
	          [&lOnlyOne](const Beagle::Object::Handle& inLeft, const Beagle::Object::Handle& inRight) {
				  if((inLeft->getRefCounter() != 1) || (inRight->getRefCounter() != 1)) lOnlyOne = false;
				  return inRight.getPointer() < inLeft.getPointer();
			  });
	CHECK(lOnlyOne);
	for(Beagle::Object* lObject : lObjects) CHECK(lObject->getRefCounter() == 1);
	CHECK(std::is_sorted(lHandles.begin(), lHandles.end(),
	                     [](const Beagle::Object::Handle& inLeft, const Beagle::Object::Handle& inRight) {
							 return inRight.getPointer() < inLeft.getPointer();
						 }));
}

TEST_CASE("Swapping and sorting GP nodes leaves the counts of primitives no super set owns unchanged")
{
	// The set is in no primitive super set: its primitives are not marked, and each
	// node counts its reference (since 4.1.0, the nodes on primitives that a super
	// set owns do not; see the uncounted-primitive cases below).
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	Beagle::GP::Primitive::Handle    lAnd = lSet->getPrimitiveByName("AND");
	Beagle::GP::Primitive::Handle    lA = lSet->getPrimitiveByName("A");
	REQUIRE_FALSE(lAnd->isUncounted());
	const unsigned int lAndCount = lAnd->getRefCounter();
	const unsigned int lACount = lA->getRefCounter();

	Beagle::GP::Node lFirst(lAnd, 3);
	Beagle::GP::Node lSecond(lA, 1);
	REQUIRE(lAnd->getRefCounter() == lAndCount + 1);
	REQUIRE(lA->getRefCounter() == lACount + 1);
	std::swap(lFirst, lSecond);
	CHECK(lFirst.mPrimitive.getPointer() == lA.getPointer());
	CHECK(lFirst.mSubTreeSize == 1);
	CHECK(lSecond.mPrimitive.getPointer() == lAnd.getPointer());
	CHECK(lSecond.mSubTreeSize == 3);
	CHECK(lAnd->getRefCounter() == lAndCount + 1);
	CHECK(lA->getRefCounter() == lACount + 1);

	// Twenty nodes on one primitive: no comparison sees a copy held aside.
	std::vector<Beagle::GP::Node> lNodes;
	for(unsigned int i = 0; i < 20; ++i) lNodes.push_back(Beagle::GP::Node(lA, 20 - i));
	const unsigned int lExpected = lA->getRefCounter();
	bool               lUnchanged = true;
	std::sort(lNodes.begin(), lNodes.end(),
	          [&](const Beagle::GP::Node& inLeft, const Beagle::GP::Node& inRight) {
				  if(lA->getRefCounter() != lExpected) lUnchanged = false;
				  return inLeft.mSubTreeSize < inRight.mSubTreeSize;
			  });
	CHECK(lUnchanged);
	CHECK(lA->getRefCounter() == lExpected);
	for(unsigned int i = 0; i < 20; ++i) CHECK(lNodes[i].mSubTreeSize == i + 1);
	lNodes.erase(lNodes.begin(), lNodes.begin() + 5);
	CHECK(lA->getRefCounter() == lExpected - 5);
}

TEST_CASE("Context setters store the handle, from an lvalue or an rvalue")
{
	Beagle::System::Handle     lSystem = makeInitializedGPSystem(makeBoolSet());
	Beagle::Context            lContext;
	Beagle::Individual::Handle lIndividual = new Beagle::Individual;
	lContext.setIndividualHandle(lIndividual);
	CHECK(lContext.getIndividualHandle().getPointer() == lIndividual.getPointer());
	CHECK(lIndividual->getRefCounter() == 2);
	Beagle::Individual* lIndividualObject = lIndividual.getPointer();
	lContext.setIndividualHandle(std::move(lIndividual));
	CHECK(lContext.getIndividualHandle().getPointer() == lIndividualObject);
	CHECK(lIndividualObject->getRefCounter() == 1);

	Beagle::Genotype::Handle lGenotype = new Beagle::GP::Tree;
	Beagle::Genotype*        lGenotypeObject = lGenotype.getPointer();
	lContext.setGenotypeHandle(std::move(lGenotype));
	CHECK(lContext.getGenotypeHandle().getPointer() == lGenotypeObject);
	CHECK(lGenotypeObject->getRefCounter() == 1);

	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	lContext.setDemeHandle(lDeme);
	CHECK(lContext.getDemeHandle().getPointer() == lDeme.getPointer());
	CHECK(lDeme->getRefCounter() == 2);

	lContext.setSystemHandle(lSystem);
	CHECK(lContext.getSystemHandle().getPointer() == lSystem.getPointer());
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lContext.setVivariumHandle(lVivarium);
	CHECK(lContext.getVivariumHandle().getPointer() == lVivarium.getPointer());
	CHECK(lVivarium->getRefCounter() == 2);

	// Setting the handle already held keeps it.
	lContext.setDemeHandle(lContext.getDemeHandle());
	CHECK(lContext.getDemeHandle().getPointer() == lDeme.getPointer());
	CHECK(lDeme->getRefCounter() == 2);
}

namespace
{

// An instruction that does nothing.
class W2NopInstruction : public Beagle::LinGP::Instruction
{
public:
	explicit W2NopInstruction(std::string inName) :
		Beagle::LinGP::Instruction(inName)
	{ }
	virtual void execute(Beagle::LinGP::Context& ioContext)
	{
		execNextInstruction(ioContext);
	}
};

// Two individuals with one program of eight instructions each: the first one
// on the instructions of inFirst, the second on those of inSecond.
std::pair<Beagle::Individual::Handle, Beagle::Individual::Handle>
makeProgramPair(Beagle::LinGP::Instruction::Handle inFirst, Beagle::LinGP::Instruction::Handle inSecond)
{
	Beagle::Individual::Handle     lIndiv1 = new Beagle::Individual;
	Beagle::Individual::Handle     lIndiv2 = new Beagle::Individual;
	Beagle::LinGP::Program::Handle lProgram1 = new Beagle::LinGP::Program;
	Beagle::LinGP::Program::Handle lProgram2 = new Beagle::LinGP::Program;
	for(unsigned int i = 0; i < 8; ++i) {
		lProgram1->push_back(inFirst);
		lProgram2->push_back(inSecond);
	}
	lIndiv1->push_back(lProgram1);
	lIndiv2->push_back(lProgram2);
	return std::make_pair(lIndiv1, lIndiv2);
}

// Checks that every position holds one instruction of each kind, and returns
// how many positions of the first program now hold the second instruction.
unsigned int countExchanged(Beagle::Individual& inIndiv1, Beagle::Individual& inIndiv2,
                            Beagle::LinGP::Instruction* inFirst, Beagle::LinGP::Instruction* inSecond)
{
	Beagle::LinGP::Program& lProgram1 = Beagle::castObjectT<Beagle::LinGP::Program&>(*inIndiv1[0]);
	Beagle::LinGP::Program& lProgram2 = Beagle::castObjectT<Beagle::LinGP::Program&>(*inIndiv2[0]);
	REQUIRE(lProgram1.size() == 8);
	REQUIRE(lProgram2.size() == 8);
	unsigned int lExchanged = 0;
	for(unsigned int i = 0; i < 8; ++i) {
		const bool lSwapped = (lProgram1[i].getPointer() == inSecond);
		CHECK((lSwapped ? lProgram2[i].getPointer() == inFirst : lProgram1[i].getPointer() == inFirst));
		CHECK((lSwapped ? true : lProgram2[i].getPointer() == inSecond));
		if(lSwapped) ++lExchanged;
	}
	return lExchanged;
}

} // namespace

TEST_CASE("The EC crossover templates exchange instruction handles and keep their counts")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::LinGP::Package);
	Beagle::LinGP::CrossoverOnePointOp  lOnePoint;
	Beagle::LinGP::CrossoverTwoPointsOp lTwoPoints;
	Beagle::LinGP::CrossoverUniformOp   lUniform;
	lSystem->replaceComponentsByConcepts();
	lSystem->registerComponentParams();
	lOnePoint.registerParams(*lSystem);
	lTwoPoints.registerParams(*lSystem);
	lUniform.registerParams(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	entry<Beagle::UInt>(lRegister, "lg.console.level").getWrappedValue() = 0;
	entry<Beagle::String>(lRegister, "lg.file.name").getWrappedValue() = "";
	lSystem->initComponents();
	lOnePoint.init(*lSystem);
	lTwoPoints.init(*lSystem);
	lUniform.init(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	Beagle::LinGP::Instruction::Handle    lFirst = new W2NopInstruction("A");
	Beagle::LinGP::Instruction::Handle    lSecond = new W2NopInstruction("B");
	std::vector<Beagle::EC::CrossoverOp*> lOps = {&lOnePoint, &lTwoPoints, &lUniform};
	unsigned int                          lTotalExchanged = 0;
	for(Beagle::EC::CrossoverOp* lOp : lOps) {
		for(unsigned int lRun = 0; lRun < 20; ++lRun) {
			auto lPair = makeProgramPair(lFirst, lSecond);
			REQUIRE(lFirst->getRefCounter() == 9);
			REQUIRE(lSecond->getRefCounter() == 9);
			lOp->mate(*lPair.first, lContext, *lPair.second, lContext);
			CHECK(lFirst->getRefCounter() == 9);
			CHECK(lSecond->getRefCounter() == 9);
			lTotalExchanged += countExchanged(*lPair.first, *lPair.second, lFirst.getPointer(), lSecond.getPointer());
		}
		CHECK(lFirst->getRefCounter() == 1);
		CHECK(lSecond->getRefCounter() == 1);
	}
	CHECK(lTotalExchanged > 0);
}

TEST_CASE("GP::Tree::getTreeDepth: deep combs and every subtree, against a recursive count")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	Beagle::System::Handle           lSystem = makeInitializedGPSystem(lSet);
	(void)lSystem;
	// Depth by the arity of each node, as 4.0.0 computed it.
	std::function<unsigned int(const Beagle::GP::Tree&, unsigned int)> lReference =
		[&](const Beagle::GP::Tree& inTree, unsigned int inIndex) -> unsigned int {
		unsigned int lDepth = 1;
		unsigned int lChild = inIndex + 1;
		for(unsigned int i = 0; i < inTree[inIndex].mPrimitive->getNumberArguments(); ++i) {
			lDepth = std::max(lDepth, lReference(inTree, lChild) + 1);
			lChild += inTree[lChild].mSubTreeSize;
		}
		return lDepth;
	};
	for(unsigned int lCount : {0u, 1u, 5u, 63u, 64u, 65u, 200u}) {
		// Left comb AND(AND(...(A, B)...), B) and right comb AND(A, AND(A, ...B)).
		std::vector<Beagle::GP::Node> lLeft, lRight;
		for(unsigned int k = 0; k < lCount; ++k)
			lLeft.push_back(Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 2 * (lCount - k) + 1));
		lLeft.push_back(Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1));
		for(unsigned int k = 0; k < lCount; ++k) lLeft.push_back(Beagle::GP::Node(lSet->getPrimitiveByName("B"), 1));
		for(unsigned int k = 0; k < lCount; ++k) {
			lRight.push_back(Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 2 * (lCount - k) + 1));
			lRight.push_back(Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1));
		}
		lRight.push_back(Beagle::GP::Node(lSet->getPrimitiveByName("B"), 1));
		for(const std::vector<Beagle::GP::Node>* lNodes : {&lLeft, &lRight}) {
			Beagle::GP::Tree::Handle lTree = makeTree(*lNodes);
			CHECK(lTree->getTreeDepth() == lCount + 1);
			for(unsigned int i = 0; i < lTree->size(); ++i) CHECK(lTree->getTreeDepth(i) == lReference(*lTree, i));
		}
	}
	CHECK(Beagle::GP::Tree().getTreeDepth() == 0);
}

namespace
{

// Counts the destructions of probe objects.
int gProbesDeleted = 0;

// A Release library deletes the objects its owners release; a Debug library
// keeps them allocated and marked released, to report a tree that outlives its
// System (Object::removeUncountedOwner()).
#ifdef BEAGLE_NDEBUG
constexpr int gOwnerFrees = 1;
#else  // BEAGLE_NDEBUG
constexpr int gOwnerFrees = 0;
#endif // BEAGLE_NDEBUG

class ProbeObject : public Beagle::Object
{
public:
	virtual ~ProbeObject()
	{
		++gProbesDeleted;
	}
};

class ProbeToken : public Beagle::GP::TokenT<Beagle::Bool>
{
public:
	explicit ProbeToken(std::string inName) :
		Beagle::GP::TokenT<Beagle::Bool>(inName, Beagle::Bool(true))
	{ }
	virtual ~ProbeToken()
	{
		++gProbesDeleted;
	}
};

class ProbeInstruction : public W2NopInstruction
{
public:
	explicit ProbeInstruction(std::string inName) :
		W2NopInstruction(inName)
	{ }
	virtual ~ProbeInstruction()
	{
		++gProbesDeleted;
	}
};

} // namespace

TEST_CASE("Object owner marks: counted pointers never delete a marked object; the last owner decides")
{
	gProbesDeleted = 0;
	Beagle::Object* lObject = new ProbeObject;
	Beagle::Pointer lHandle = lObject;
	REQUIRE(lObject->getRefCounter() == 1);
	CHECK_FALSE(lObject->isUncounted());
	REQUIRE(lObject->addUncountedOwner());
	REQUIRE(lObject->addUncountedOwner()); // A second owner.
	CHECK(lObject->isUncounted());
	CHECK(lObject->getRefCounter() == 1);
	{
		Beagle::Pointer lCopy = lHandle;
		CHECK(lObject->getRefCounter() == 2);
	}
	lHandle = NULL; // Count 0, but marked: not deleted.
	CHECK(gProbesDeleted == 0);
	CHECK(lObject->getRefCounter() == 0);
	CHECK_FALSE(lObject->removeUncountedOwner()); // One owner left.
	CHECK(lObject->isUncounted());
	CHECK_FALSE(lObject->isReleasedByOwner());
#ifdef BEAGLE_NDEBUG
	CHECK(lObject->removeUncountedOwner()); // No owner, no reference: the caller deletes.
	CHECK_FALSE(lObject->isUncounted());
	delete lObject;
	CHECK(gProbesDeleted == 1);
#else  // BEAGLE_NDEBUG
	CHECK_FALSE(lObject->removeUncountedOwner()); // Debug: kept allocated, marked released.
	CHECK(lObject->isReleasedByOwner());
	CHECK(gProbesDeleted == 0);
#endif // BEAGLE_NDEBUG

	// The last owner leaves while a counted pointer remains: the pointer deletes it
	// (a Debug library keeps it, marked released; a new owner takes it up again).
	Beagle::Pointer lKept = new ProbeObject;
	REQUIRE(lKept->addUncountedOwner());
	CHECK_FALSE(lKept->removeUncountedOwner());
	CHECK(lKept->isReleasedByOwner() == (gOwnerFrees == 0));
	CHECK(lKept->getRefCounter() == 1);
	REQUIRE(lKept->addUncountedOwner());
	CHECK(lKept->isUncounted());
	CHECK_FALSE(lKept->isReleasedByOwner());
	CHECK_FALSE(lKept->removeUncountedOwner());
	lKept = NULL;
	CHECK(gProbesDeleted == 2 * gOwnerFrees);
}

TEST_CASE("UncountedPointerT counts an unmarked object and leaves a marked one's count alone")
{
	typedef Beagle::UncountedPointerT<Beagle::Object, Beagle::Pointer> Uncounted;
	gProbesDeleted = 0;
	Beagle::UncountedOwner lOwner;
	Beagle::Pointer        lMarked = new ProbeObject;
	Beagle::Pointer        lPlain = new ProbeObject;
	REQUIRE(lOwner.own(lMarked.getPointer()));
	CHECK(lOwner.own(lMarked.getPointer())); // Owned once only.
	CHECK(lOwner.size() == 1);
	CHECK(lOwner.owns(lMarked.getPointer()));
	CHECK_FALSE(lOwner.owns(lPlain.getPointer()));
	{
		std::vector<Uncounted> lHandles;
		for(int i = 0; i < 10; ++i) {
			lHandles.push_back(Uncounted(lMarked));
			lHandles.push_back(Uncounted(lPlain));
		}
		CHECK(lMarked->getRefCounter() == 1);
		CHECK(lPlain->getRefCounter() == 11);
		std::vector<Uncounted> lCopy = lHandles;
		CHECK(lMarked->getRefCounter() == 1);
		CHECK(lPlain->getRefCounter() == 21);
		std::swap(lCopy[0], lCopy[1]);
		lCopy[2] = lCopy[3];            // Plain over marked: one more plain reference.
		lCopy[5] = lMarked;             // Marked over plain, from a base handle: one fewer.
		lCopy[7] = std::move(lCopy[6]); // Marked moved over plain: one fewer.
		CHECK(lMarked->getRefCounter() == 1);
		CHECK(lPlain->getRefCounter() == 20);
		Beagle::Pointer lRead = lCopy[3]; // A base copy counts its own reference.
		CHECK(lPlain->getRefCounter() == 21);
	}
	CHECK(lMarked->getRefCounter() == 1);
	CHECK(lPlain->getRefCounter() == 1);
	lMarked = NULL;
	CHECK(gProbesDeleted == 0); // Owned: alive.
	lOwner.releaseAll();
	CHECK(gProbesDeleted == gOwnerFrees);
	lPlain = NULL;
	CHECK(gProbesDeleted == gOwnerFrees + 1);

	// The handle is not a Pointer: no reference to a plain handle can be bound to
	// it, so it cannot be changed through the base type (4.1.0 review).
	static_assert(!std::is_base_of<Beagle::Pointer, Uncounted>::value, "UncountedPointerT must not derive from its handle type");
	static_assert(!std::is_convertible<Uncounted&, Beagle::Pointer&>::value, "no Pointer& to an UncountedPointerT");
	static_assert(std::is_convertible<const Uncounted&, Beagle::Pointer>::value, "converts to a counted copy");
	static_assert(sizeof(Uncounted) == sizeof(void*), "one plain pointer");
	static_assert(sizeof(Beagle::GP::Node) == 2 * sizeof(void*), "a node stays two words");

	// A copy of an owner owns the same objects: they live until both are released.
	gProbesDeleted = 0;
	{
		Beagle::UncountedOwner lFirst;
		REQUIRE(lFirst.own(new ProbeObject));
		{
			Beagle::UncountedOwner lCopy(lFirst);
			CHECK(lCopy.size() == 1);
			lFirst.releaseAll();
			CHECK(gProbesDeleted == 0);
		}
		CHECK(gProbesDeleted == gOwnerFrees);
	}
	CHECK(gProbesDeleted == gOwnerFrees);
}

TEST_CASE("GP nodes do not count the primitives owned by the super set; ephemeral instances stay counted")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	lSet->insert(new Beagle::GP::EphemeralDouble);
	Beagle::System::Handle        lSystem = makeInitializedGPSystem(lSet);
	Beagle::GP::Primitive::Handle lAnd = lSet->getPrimitiveByName("AND");
	Beagle::GP::Primitive::Handle lA = lSet->getPrimitiveByName("A");
	REQUIRE(lAnd->isUncounted());
	REQUIRE(lA->isUncounted());
	const unsigned int lAndCount = lAnd->getRefCounter();
	const unsigned int lACount = lA->getRefCounter();
	{
		Beagle::GP::Tree::Handle lTree = makeTree({Beagle::GP::Node(lAnd, 3), Beagle::GP::Node(lA, 1), Beagle::GP::Node(lA, 1)});
		Beagle::GP::Tree::Handle lCopy = new Beagle::GP::Tree(*lTree);
		lCopy->insert(lCopy->end(), lTree->begin(), lTree->end());
		std::swap((*lCopy)[0], (*lCopy)[1]);
		(*lCopy)[2].mPrimitive = lAnd;
		lCopy->erase(lCopy->begin());
		CHECK(lAnd->getRefCounter() == lAndCount);
		CHECK(lA->getRefCounter() == lACount);
	}
	CHECK(lAnd->getRefCounter() == lAndCount);
	CHECK(lA->getRefCounter() == lACount);

	// An ephemeral constant made for a node is the node's own: counted, and freed with it.
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	Beagle::GP::Primitive::Handle  lConstant = lSet->getPrimitiveByName("E")->giveReference(0, *lContext);
	REQUIRE(lConstant.getPointer() != lSet->getPrimitiveByName("E").getPointer());
	CHECK_FALSE(lConstant->isUncounted());
	CHECK(lConstant->getRefCounter() == 1);
	{
		Beagle::GP::Tree::Handle lTree = makeTree({Beagle::GP::Node(lConstant, 1)});
		Beagle::GP::Tree::Handle lCopy = new Beagle::GP::Tree(*lTree);
		CHECK(lConstant->getRefCounter() == 3);
	}
	CHECK(lConstant->getRefCounter() == 1);
}

TEST_CASE("The System owns the primitives of replaced sets and deletes them when it is destroyed")
{
	gProbesDeleted = 0;
	{
		Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
		lSet->insert(new ProbeToken("P"));
		lSet->insert(new ProbeToken("Q"));
		Beagle::System::Handle        lSystem = makeInitializedGPSystem(lSet);
		Beagle::GP::Primitive::Handle lQ = lSet->getPrimitiveByName("Q"); // Kept past the System.
		{
			Beagle::GP::Tree::Handle lTree =
				makeTree({Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 3), Beagle::GP::Node(lSet->getPrimitiveByName("P"), 1),
				          Beagle::GP::Node(lSet->getPrimitiveByName("P"), 1)});
			// Replace the set: P is in no set any more, but the tree still uses it.
			Beagle::GP::PrimitiveSuperSet& lSuperSet =
				Beagle::castObjectT<Beagle::GP::PrimitiveSuperSet&>(*lSystem->getComponent("GP-PrimitiveSuperSet"));
			lSuperSet.getPrimitiveMap().erase("P");
			lSuperSet[0] = makeBoolSet();
			lSuperSet.ownSetPrimitives(*lSystem);
			lSet = NULL;
			CHECK(gProbesDeleted == 0);
			Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
			lIndividual->push_back(lTree);
			Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
			Beagle::Bool                lResult;
			lIndividual->run(lResult, *lContext);
			CHECK(lResult.getWrappedValue() == true);
		}
		CHECK(gProbesDeleted == 0);
		lSystem = NULL; // The System releases P (no counted handle) and Q (still held).
		CHECK(gProbesDeleted == gOwnerFrees);
		CHECK(lQ->isUncounted() == (gOwnerFrees == 0));
		CHECK(lQ->getRefCounter() == 1);
	}
	CHECK(gProbesDeleted == 2 * gOwnerFrees);
}

TEST_CASE("castHandleT on a node primitive returns a counted handle that a const reference keeps alive")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	Beagle::System::Handle           lSystem = makeInitializedGPSystem(lSet);
	Beagle::GP::Tree::Handle         lTree = makeTree({Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1)});
	Beagle::GP::Primitive*           lA = lSet->getPrimitiveByName("A").getPointer();
	const unsigned int               lCount = lA->getRefCounter();
	{
		// Valid 4.0 code: the result is a temporary handle whose life the reference extends.
		const Beagle::GP::Primitive::Handle& lHandle = Beagle::castHandleT<Beagle::GP::Primitive>((*lTree)[0].mPrimitive);
		CHECK(lHandle.getPointer() == lA);
		CHECK(lHandle->getName() == "A");
		CHECK(lA->getRefCounter() == lCount + 1);
		const Beagle::GP::TokenT<Beagle::Bool>::Handle lToken =
			Beagle::castHandleT<Beagle::GP::TokenT<Beagle::Bool>>((*lTree)[0].mPrimitive);
		CHECK(lToken->getToken().getWrappedValue() == true);
	}
	CHECK(lA->getRefCounter() == lCount);
}

#ifdef BEAGLE_NDEBUG
TEST_CASE("A tree destroyed after its System, with the primitive set kept, leaves the counts balanced (Release)")
{
	// Breaks the rule (Debug builds stop the program, see gp_lifetime_check), but a
	// node records whether it counted its reference: destroying it releases
	// nothing, and the set's own references delete the primitives later.
	gProbesDeleted = 0;
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	lSet->insert(new ProbeToken("P"));
	Beagle::GP::Tree::Handle lTree;
	{
		Beagle::System::Handle lSystem = makeInitializedGPSystem(lSet);
		lTree = makeTree({Beagle::GP::Node(lSet->getPrimitiveByName("P"), 1)});
	}
	Beagle::GP::Primitive* lP = lSet->getPrimitiveByName("P").getPointer();
	const unsigned int     lCount = lP->getRefCounter();
	lTree = NULL;
	CHECK(lP->getRefCounter() == lCount);
	CHECK(gProbesDeleted == 0);
	lSet = NULL;
	CHECK(gProbesDeleted == 1);
}
#endif // BEAGLE_NDEBUG

TEST_CASE("LinGP programs do not count the instructions of the instruction sets")
{
	gProbesDeleted = 0;
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addPackage(new Beagle::LinGP::Package);
		Beagle::LinGP::InstructionSet::Handle lSet = new Beagle::LinGP::InstructionSet;
		lSet->insert(new ProbeInstruction("A"));
		lSystem->replaceComponentsByConcepts();
		Beagle::LinGP::InstructionSuperSet& lSuperSet =
			Beagle::castObjectT<Beagle::LinGP::InstructionSuperSet&>(*lSystem->getComponent("LinGP-InstructionSuperSet"));
		lSuperSet.insert(lSet);
		lSet->insert(new ProbeInstruction("B")); // Inserted last: marked by init() too.
		lSystem->registerComponentParams();
		Beagle::Register& lRegister = lSystem->getRegister();
		entry<Beagle::UInt>(lRegister, "lg.console.level").getWrappedValue() = 0;
		entry<Beagle::String>(lRegister, "lg.file.name").getWrappedValue() = "";
		lSystem->initComponents();
		Beagle::LinGP::Instruction::Handle lA = lSet->getInstructionByName("A");
		Beagle::LinGP::Instruction::Handle lB = lSet->getInstructionByName("B");
		REQUIRE(lA->isUncounted());
		REQUIRE(lB->isUncounted());
		const unsigned int lACount = lA->getRefCounter();
		{
			Beagle::LinGP::Program::Handle lProgram = new Beagle::LinGP::Program;
			for(unsigned int i = 0; i < 8; ++i) lProgram->push_back((i % 2 == 0) ? lA : lB);
			Beagle::LinGP::Program::Handle lCopy = new Beagle::LinGP::Program(*lProgram);
			std::swap((*lCopy)[0], (*lCopy)[1]);
			CHECK(lA->getRefCounter() == lACount);
		}
		CHECK(lA->getRefCounter() == lACount);
		lA = NULL;
		lB = NULL;
		lSet = NULL;
		CHECK(gProbesDeleted == 0);
	}
	CHECK(gProbesDeleted == 2 * gOwnerFrees);
}
