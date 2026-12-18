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

// Tests of the GP and STGP behaviour changes ruled in Phase 10 (ledger IDs in each
// test name). Each test pins the corrected behaviour and fails on the 2017 code.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"
#include "Beagle/STGP.hpp"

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

// The boolean primitives AND, OR, NOT, A and B in one set.
Beagle::GP::PrimitiveSet::Handle makeBoolSet()
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::And);
	lSet->insert(new Beagle::GP::Or);
	lSet->insert(new Beagle::GP::Not);
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("B", Beagle::Bool(false)));
	return lSet;
}

// A system with the GP package on inSuperSet and the STGP package.
Beagle::System::Handle makeGPSystem(Beagle::GP::PrimitiveSuperSet::Handle inSuperSet)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::GP::PackageBase(inSuperSet));
	lSystem->addPackage(new Beagle::STGP::PackageConstrained);
	return lSystem;
}

Beagle::System::Handle makeGPSystem(Beagle::GP::PrimitiveSet::Handle inSet)
{
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSuperSet->insert(inSet);
	return makeGPSystem(lSuperSet);
}

// Registers the parameters of the system and of the operators, lets inSet change the
// register (the logger is silent by default), then initializes the system and the
// operators, in the order of Evolver::initialize.
void initSystem(Beagle::System& ioSystem, const std::vector<Beagle::Operator*>& inOps,
                std::function<void(Beagle::Register&)> inSet = nullptr)
{
	ioSystem.replaceComponentsByConcepts();
	ioSystem.registerComponentParams();
	for(Beagle::Operator* lOp : inOps) lOp->registerParams(ioSystem);
	Beagle::Register& lRegister = ioSystem.getRegister();
	entry<Beagle::UInt>(lRegister, "lg.console.level").getWrappedValue() = 0;
	entry<Beagle::String>(lRegister, "lg.file.name").getWrappedValue() = "";
	if(inSet) inSet(lRegister);
	ioSystem.initComponents();
	for(Beagle::Operator* lOp : inOps) lOp->init(ioSystem);
}

Beagle::GP::Context::Handle makeContext(Beagle::System::Handle ioSystem, Beagle::GP::Individual::Handle inIndividual)
{
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		ioSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(ioSystem);
	lContext->setIndividualHandle(inIndividual);
	return lContext;
}

// A tree of the given primitive set index, from a list of (primitive, subtree size).
Beagle::GP::Tree::Handle makeTree(unsigned int inSetIndex, const std::vector<Beagle::GP::Node>& inNodes)
{
	Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
	lTree->setPrimitiveSetIndex(inSetIndex);
	for(const Beagle::GP::Node& lNode : inNodes) lTree->push_back(lNode);
	return lTree;
}

const Beagle::GP::PrimitiveSet& firstSet(Beagle::System& ioSystem)
{
	return *(*Beagle::castHandleT<Beagle::GP::PrimitiveSuperSet>(ioSystem.getComponent("GP-PrimitiveSuperSet")))[0];
}

// Validates the first tree of inIndividual from its root.
bool validateFirstTree(Beagle::System::Handle ioSystem, Beagle::GP::Individual::Handle inIndividual)
{
	Beagle::GP::Context::Handle lContext = makeContext(ioSystem, inIndividual);
	lContext->setGenotypeHandle((*inIndividual)[0]);
	lContext->setGenotypeIndex(0);
	lContext->emptyCallStack();
	lContext->pushCallStack(0);
	return (*inIndividual)[0]->validateSubTree(0, *lContext);
}

} // namespace

TEST_CASE("gp-01: GP::Module::validate accepts a module node that no other module encloses")
{
	Beagle::System::Handle lSystem = makeGPSystem(makeBoolSet());
	initSystem(*lSystem, {});
	const Beagle::GP::PrimitiveSet& lSet = firstSet(*lSystem);
	const Beagle::GP::Node          lA(lSet.getPrimitiveByName("A"), 1);
	const Beagle::GP::Node          lB(lSet.getPrimitiveByName("B"), 1);
	const Beagle::GP::Node          lAnd(lSet.getPrimitiveByName("AND"), 3);

	// Module 0 takes no argument, module 1 takes one.
	Beagle::GP::ModuleVectorComponent::Handle lModules =
		Beagle::castHandleT<Beagle::GP::ModuleVectorComponent>(lSystem->getComponent("GP-ModuleVector"));
	REQUIRE(lModules.getPointer() != nullptr);
	lModules->add(makeTree(0, {lA}));
	Beagle::GP::Tree::Handle lOneArg = makeTree(0, {lB});
	lOneArg->setNumberArguments(1);
	lModules->add(lOneArg);
	const Beagle::GP::Node lModule0(new Beagle::GP::Module(0, 0), 1);

	// AND(MODULE0, B): the module is not inside another module.
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree(0, {lAnd, lModule0, lB}));
	CHECK(validateFirstTree(lSystem, lIndividual));

	// A module at the root.
	Beagle::GP::Individual::Handle lRootModule = new Beagle::GP::Individual;
	lRootModule->push_back(makeTree(0, {lModule0}));
	CHECK(validateFirstTree(lSystem, lRootModule));

	// MODULE1(MODULE0): a module under another module is still rejected.
	Beagle::GP::Individual::Handle lNested = new Beagle::GP::Individual;
	lNested->push_back(makeTree(0, {Beagle::GP::Node(new Beagle::GP::Module(1, 1), 2), lModule0}));
	CHECK_FALSE(validateFirstTree(lSystem, lNested));
}

namespace
{

// A system whose one set holds the MODULE generator, NOT and A, with module 0 (one
// argument) in GP-ModuleVector: a full or grown tree may draw MODULE at every branch.
Beagle::System::Handle makeModuleSystem(const std::vector<Beagle::Operator*>& inOps)
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::Module);
	lSet->insert(new Beagle::GP::Not);
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
	Beagle::System::Handle lSystem = makeGPSystem(lSet);
	initSystem(*lSystem, inOps);
	Beagle::GP::ModuleVectorComponent::Handle lModules =
		Beagle::castHandleT<Beagle::GP::ModuleVectorComponent>(lSystem->getComponent("GP-ModuleVector"));
	REQUIRE(lModules.getPointer() != nullptr);
	Beagle::GP::Tree::Handle lModuleTree = makeTree(0, {Beagle::GP::Node(firstSet(*lSystem).getPrimitiveByName("A"), 1)});
	lModuleTree->setNumberArguments(1);
	lModules->add(lModuleTree);
	return lSystem;
}

// Number of module nodes of inTree that lie under another module node.
unsigned int countNestedModules(const Beagle::GP::Tree& inTree)
{
	unsigned int lNested = 0;
	for(unsigned int i = 0; i < inTree.size(); ++i) {
		if(inTree[i].mPrimitive->getName() != "MODULE") continue;
		for(unsigned int j = i + 1; j < (i + inTree[i].mSubTreeSize); ++j) {
			if(inTree[j].mPrimitive->getName() == "MODULE") ++lNested;
		}
	}
	return lNested;
}

} // namespace

TEST_CASE("B6: GP::InitFullOp and GP::InitGrowOp never put a module under another module")
{
	// Module::getCandidatesToInvoke refuses a module when a node of the call stack is a
	// module. Before B6 the full and grow methods did not push the nodes they create, so
	// the call stack stayed empty and MODULE(MODULE(...)) was drawn freely.
	Beagle::GP::InitFullOp lFullOp;
	Beagle::GP::InitGrowOp lGrowOp;
	Beagle::System::Handle lSystem = makeModuleSystem({&lFullOp, &lGrowOp});
	unsigned int           lModuleNodes = 0;
	for(unsigned int i = 0; i < 200; ++i) {
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, {}));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		lContext->setGenotypeHandle((*lIndividual)[0]);
		lContext->setGenotypeIndex(0);
		lContext->emptyCallStack();
		const Beagle::GP::InitializationOp& lOp = (i % 2 == 0) ? static_cast<Beagle::GP::InitializationOp&>(lFullOp) : static_cast<Beagle::GP::InitializationOp&>(lGrowOp);
		lOp.initTree(*(*lIndividual)[0], 1, 4, *lContext);
		const Beagle::GP::Tree& lTree = *(*lIndividual)[0];
		CHECK(lContext->getCallStackSize() == 0);
		CHECK(countNestedModules(lTree) == 0);
		for(unsigned int j = 0; j < lTree.size(); ++j) {
			if(lTree[j].mPrimitive->getName() == "MODULE") ++lModuleNodes;
		}
	}
	CHECK(lModuleNodes > 0);
}

TEST_CASE("B6: GP::MutationStandardOp never puts a module under another module")
{
	// The subtree is grown in the new tree, after the copied nodes, so that the indices
	// pushed on the call stack name nodes of the context's genotype.
	Beagle::GP::MutationStandardOp  lMutationOp(new Beagle::GP::InitFullOp);
	Beagle::System::Handle          lSystem = makeModuleSystem({&lMutationOp});
	const Beagle::GP::PrimitiveSet& lSet = firstSet(*lSystem);
	unsigned int                    lMutated = 0;
	for(unsigned int i = 0; i < 200; ++i) {
		// NOT(NOT(A)): a node drawn below the root grows a subtree under NOT.
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 3), Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 2), Beagle::GP::Node(lSet.getPrimitiveByName("A"), 1)}));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		lContext->setGenotypeHandle((*lIndividual)[0]);
		lContext->setGenotypeIndex(0);
		if(lMutationOp.mutate(*lIndividual, *lContext)) ++lMutated;
		CHECK(lContext->getCallStackSize() == 0);
		CHECK(countNestedModules(*(*lIndividual)[0]) == 0);
	}
	CHECK(lMutated > 0);
}

TEST_CASE("sle-02: STGP::MutationSwapSubtreeConstrainedOp draws the mutated node among all the nodes of the individual")
{
	// The first tree, NOT(A), is too small for a swap-subtree mutation; the second can be
	// mutated. Drawing the node among the tree count always picked the first tree.
	Beagle::System::Handle                         lSystem = makeGPSystem(makeBoolSet());
	Beagle::STGP::MutationSwapSubtreeConstrainedOp lMutationOp;
	initSystem(*lSystem, {&lMutationOp});
	const Beagle::GP::PrimitiveSet& lSet = firstSet(*lSystem);
	const Beagle::GP::Node          lA(lSet.getPrimitiveByName("A"), 1);
	const Beagle::GP::Node          lB(lSet.getPrimitiveByName("B"), 1);
	unsigned int                    lNbMutated = 0;
	for(unsigned int i = 0; i < 50; ++i) {
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 2), lA}));
		lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet.getPrimitiveByName("AND"), 6), Beagle::GP::Node(lSet.getPrimitiveByName("OR"), 3), lA, lB, Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 2), lB}));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		lContext->setGenotypeHandle((*lIndividual)[0]);
		lContext->setGenotypeIndex(0);
		if(lMutationOp.mutate(*lIndividual, *lContext)) ++lNbMutated;
		CHECK((*lIndividual)[0]->size() == 2);
	}
	CHECK(lNbMutated > 0);
}

TEST_CASE("sle-03: STGP::CrossoverConstrainedOp limits the depth with the conditions of GP::CrossoverOp")
{
	Beagle::System::Handle               lSystem = makeGPSystem(makeBoolSet());
	Beagle::STGP::CrossoverConstrainedOp lCrossoverOp;
	initSystem(*lSystem, {&lCrossoverOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::UInt>(ioRegister, "gp.tree.maxdepth").getWrappedValue() = 3;
		entry<Beagle::UInt>(ioRegister, "gp.try").getWrappedValue() = 10;
	});
	const Beagle::GP::PrimitiveSet& lSet = firstSet(*lSystem);
	const Beagle::GP::Node          lNot(lSet.getPrimitiveByName("NOT"), 2);
	const Beagle::GP::Node          lA(lSet.getPrimitiveByName("A"), 1);
	const Beagle::GP::Node          lB(lSet.getPrimitiveByName("B"), 1);

	SUBCASE("two parents of depth 2 can give a child of the maximum depth 3")
	{
		// Exchanging A with NOT(B), or NOT(A) with B, gives NOT(NOT(B)) or NOT(NOT(A)), of
		// depth 3. The old bound, min(max - depthUp1, max - depthDown1), rejected both.
		unsigned int lNbAtMax = 0;
		for(unsigned int i = 0; i < 100; ++i) {
			Beagle::GP::Individual::Handle lIndiv1 = new Beagle::GP::Individual;
			lIndiv1->push_back(makeTree(0, {lNot, lA}));
			Beagle::GP::Individual::Handle lIndiv2 = new Beagle::GP::Individual;
			lIndiv2->push_back(makeTree(0, {lNot, lB}));
			Beagle::GP::Context::Handle lContext1 = makeContext(lSystem, lIndiv1);
			Beagle::GP::Context::Handle lContext2 = makeContext(lSystem, lIndiv2);
			lCrossoverOp.mate(*lIndiv1, *lContext1, *lIndiv2, *lContext2);
			const unsigned int lDepth1 = (*lIndiv1)[0]->getTreeDepth();
			const unsigned int lDepth2 = (*lIndiv2)[0]->getTreeDepth();
			CHECK(lDepth1 <= 3);
			CHECK(lDepth2 <= 3);
			if((lDepth1 == 3) || (lDepth2 == 3)) ++lNbAtMax;
		}
		CHECK(lNbAtMax > 0);
	}

	SUBCASE("a first parent deeper than the maximum does not make a deeper child")
	{
		// NOT(NOT(NOT(A))) has depth 4 > 3. Every exchange that the conditions allow gives
		// two children of depth 3; max - depthUp1 used to wrap around for the leaf A, which
		// let NOT(B) replace it (a child of depth 5).
		for(unsigned int i = 0; i < 100; ++i) {
			Beagle::GP::Individual::Handle lIndiv1 = new Beagle::GP::Individual;
			lIndiv1->push_back(makeTree(0, {Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 4), Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 3), lNot, lA}));
			Beagle::GP::Individual::Handle lIndiv2 = new Beagle::GP::Individual;
			lIndiv2->push_back(makeTree(0, {lNot, lB}));
			Beagle::GP::Context::Handle lContext1 = makeContext(lSystem, lIndiv1);
			Beagle::GP::Context::Handle lContext2 = makeContext(lSystem, lIndiv2);
			if(lCrossoverOp.mate(*lIndiv1, *lContext1, *lIndiv2, *lContext2)) {
				CHECK((*lIndiv1)[0]->getTreeDepth() == 3);
				CHECK((*lIndiv2)[0]->getTreeDepth() == 3);
			} else {
				CHECK((*lIndiv1)[0]->getTreeDepth() == 4);
				CHECK((*lIndiv2)[0]->getTreeDepth() == 2);
			}
		}
	}
}

TEST_CASE("R3-4: STGP::MutationStandardConstrainedOp fails on a node deeper than the maximum tree depth")
{
	// NOT(NOT(NOT(NOT(A)))) has depth 5 > gp.tree.maxdepth = 3 (a tree made deeper by
	// another operator, such as GP-ModuleExpandOp). A mutation at depth 1 to 3 gives a
	// tree of depth 3 at most; at depth 4 or 5 it fails and leaves the tree as it was.
	// Before R3-4, depth 4 gave a maximum subtree depth of 0 (initTree asserts, a Release
	// build crashed) and depth 5 wrapped around (a subtree of the regeneration depth).
	Beagle::System::Handle                      lSystem = makeGPSystem(makeBoolSet());
	Beagle::STGP::MutationStandardConstrainedOp lMutationOp;
	initSystem(*lSystem, {&lMutationOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::UInt>(ioRegister, "gp.tree.maxdepth").getWrappedValue() = 3;
	});
	const Beagle::GP::PrimitiveSet& lSet = firstSet(*lSystem);
	unsigned int                    lNbMutated = 0, lNbFailed = 0;
	for(unsigned int i = 0; i < 100; ++i) {
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 5), Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 4), Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 3), Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 2), Beagle::GP::Node(lSet.getPrimitiveByName("A"), 1)}));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		lContext->setGenotypeHandle((*lIndividual)[0]);
		lContext->setGenotypeIndex(0);
		const Beagle::GP::Tree::Handle lOriginal = (*lIndividual)[0];
		if(lMutationOp.mutate(*lIndividual, *lContext)) {
			++lNbMutated;
			CHECK((*lIndividual)[0]->getTreeDepth() <= 3);
		} else {
			++lNbFailed;
			CHECK((*lIndividual)[0] == lOriginal);
			CHECK(lOriginal->size() == 5);
		}
		// The context is given back as it was.
		CHECK(lContext->getGenotypeIndex() == 0);
		CHECK(lContext->getGenotypeHandle() == lOriginal);
	}
	CHECK(lNbMutated > 0);
	CHECK(lNbFailed > 0);
}

TEST_CASE("gp-12: GP::ModuleCompressOp gives the reserved module slot back when it skips an individual")
{
	// One module slot (gp.ema.maxmodules=1), compression probability 1, and five
	// individuals: four single-node trees, which are skipped, and one that can be
	// compressed. Skipping an individual used to lose the slot, so that the compression
	// happened only when the shuffle put the compressible individual first.
	for(unsigned int lTrial = 0; lTrial < 10; ++lTrial) {
		Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
		lSet->insert(new Beagle::GP::Module);
		lSet->insert(new Beagle::GP::ArgumentT<Beagle::Bool>);
		Beagle::System::Handle       lSystem = makeGPSystem(lSet);
		Beagle::GP::ModuleCompressOp lCompressOp;
		initSystem(*lSystem, {&lCompressOp}, [](Beagle::Register& ioRegister) {
			entry<Beagle::UInt>(ioRegister, "gp.ema.maxmodules").getWrappedValue() = 1;
			entry<Beagle::Float>(ioRegister, "gp.ema.compresspb").getWrappedValue() = 1.0f;
		});
		const Beagle::GP::Node lA(lSet->getPrimitiveByName("A"), 1);
		const Beagle::GP::Node lB(lSet->getPrimitiveByName("B"), 1);
		Beagle::Deme::Handle   lDeme = new Beagle::Deme;
		for(unsigned int i = 0; i < 4; ++i) {
			Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
			lIndividual->push_back(makeTree(0, {lA}));
			lDeme->push_back(lIndividual);
		}
		Beagle::GP::Individual::Handle lCompressible = new Beagle::GP::Individual;
		lCompressible->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 6), Beagle::GP::Node(lSet->getPrimitiveByName("OR"), 3), lA, lB, Beagle::GP::Node(lSet->getPrimitiveByName("NOT"), 2), lB}));
		lDeme->push_back(lCompressible);
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lCompressible);
		lContext->setDemeHandle(lDeme);
		lContext->setDemeIndex(1); // Not the first deme: no clean-up of the module vector.
		lCompressOp.operate(*lDeme, *lContext);

		Beagle::GP::ModuleVectorComponent::Handle lModules =
			Beagle::castHandleT<Beagle::GP::ModuleVectorComponent>(lSystem->getComponent("GP-ModuleVector"));
		REQUIRE(lModules->size() == 1);
		CHECK((*lModules)[0].getPointer() != nullptr);
		bool lHasModule = false;
		for(unsigned int i = 0; i < (*lCompressible)[0]->size(); ++i) {
			if((*(*lCompressible)[0])[i].mPrimitive->getName() == "MODULE") lHasModule = true;
		}
		CHECK(lHasModule);
	}
}

TEST_CASE("gp-08: GP::CrossoverOp stops at init when the primitive sets hold invokers or arguments")
{
	struct Case
	{
		const char*                   mName;
		Beagle::GP::Primitive::Handle mPrimitive;
	};
	const std::vector<Case> lCases = {
		{"ADF", new Beagle::GP::ADF},
		{"MODULE", new Beagle::GP::Module},
		{"ARG", new Beagle::GP::ArgumentT<Beagle::Bool>}};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mName);
		Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
		lSet->insert(lCase.mPrimitive);
		Beagle::System::Handle  lSystem = makeGPSystem(lSet);
		Beagle::GP::CrossoverOp lCrossoverOp;
		std::string             lMessage;
		try {
			initSystem(*lSystem, {&lCrossoverOp});
		} catch(Beagle::RunTimeException& inException) {
			lMessage = inException.getMessage();
		}
		CHECK(lMessage.find(std::string("'") + lCase.mName + "'") != std::string::npos);
		CHECK(lMessage.find("GP-CrossoverConstrainedOp") != std::string::npos);

		// The constrained crossover validates each exchange and accepts these sets.
		Beagle::System::Handle               lSystem2 = makeGPSystem(lSet);
		Beagle::STGP::CrossoverConstrainedOp lConstrainedOp;
		CHECK_NOTHROW(initSystem(*lSystem2, {&lConstrainedOp}));
	}

	// Without invokers or arguments, the plain crossover initializes.
	Beagle::System::Handle  lSystem = makeGPSystem(makeBoolSet());
	Beagle::GP::CrossoverOp lCrossoverOp;
	CHECK_NOTHROW(initSystem(*lSystem, {&lCrossoverOp}));
}

TEST_CASE("gp-16: the GP package registers GP-MutationEphemeralDoubleOp in the factory")
{
	Beagle::System::Handle lSystem = makeGPSystem(makeBoolSet());
	const Beagle::Factory& lFactory = lSystem->getFactory();
	for(const char* lName : {"GP-MutationEphemeralDoubleOp", "Beagle::GP::MutationEphemeralDoubleOp"}) {
		CAPTURE(lName);
		Beagle::Allocator::Handle lAlloc = lFactory.getAllocator(lName);
		REQUIRE(lAlloc.getPointer() != nullptr);
		Beagle::GP::MutationEphemeralDoubleOp::Handle lOp =
			Beagle::castHandleT<Beagle::GP::MutationEphemeralDoubleOp>(lAlloc->allocate());
		REQUIRE(lOp.getPointer() != nullptr);
		CHECK(lOp->getName() == "GP-MutationEphemeralDoubleOp");
	}
}

TEST_CASE("GP-3: GP::ModuleCompressOp rejects gp.ema.maxargs=0")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	lSet->insert(new Beagle::GP::Module);
	lSet->insert(new Beagle::GP::ArgumentT<Beagle::Bool>);
	Beagle::System::Handle       lSystem = makeGPSystem(lSet);
	Beagle::GP::ModuleCompressOp lCompressOp;
	initSystem(*lSystem, {&lCompressOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::UInt>(ioRegister, "gp.ema.maxargs").getWrappedValue() = 0;
		entry<Beagle::Float>(ioRegister, "gp.ema.compresspb").getWrappedValue() = 1.0f;
	});
	const Beagle::GP::Node         lA(lSet->getPrimitiveByName("A"), 1);
	const Beagle::GP::Node         lB(lSet->getPrimitiveByName("B"), 1);
	Beagle::Deme::Handle           lDeme = new Beagle::Deme;
	Beagle::GP::Individual::Handle lCompressible = new Beagle::GP::Individual;
	lCompressible->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 6), Beagle::GP::Node(lSet->getPrimitiveByName("OR"), 3), lA, lB, Beagle::GP::Node(lSet->getPrimitiveByName("NOT"), 2), lB}));
	lDeme->push_back(lCompressible);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lCompressible);
	lContext->setDemeHandle(lDeme);
	lContext->setDemeIndex(1);
	std::string lMessage;
	try {
		lCompressOp.operate(*lDeme, *lContext);
	} catch(Beagle::ValidationException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage == "The parameter gp.ema.maxargs is invalid (>0).");
}

TEST_CASE("GP-3: GP::ModuleExpandOp::expand stops with a message on a call to an empty module slot")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	lSet->insert(new Beagle::GP::Module);
	Beagle::System::Handle     lSystem = makeGPSystem(lSet);
	Beagle::GP::ModuleExpandOp lExpandOp;
	initSystem(*lSystem, {&lExpandOp});
	Beagle::GP::ModuleVectorComponent::Handle lModules =
		Beagle::castHandleT<Beagle::GP::ModuleVectorComponent>(lSystem->getComponent("GP-ModuleVector"));
	lModules->add(NULL);
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Tree::Handle       lTree = makeTree(0, {Beagle::GP::Node(new Beagle::GP::Module(0, 0), 1)});
	lIndividual->push_back(lTree);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	lContext->setGenotypeHandle(lTree);
	lContext->setGenotypeIndex(0);
	std::string lMessage;
	try {
		lExpandOp.expand(0, *lTree, *lContext);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("no module in slot 0") != std::string::npos);
}
