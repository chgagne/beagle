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

// Regression tests for bugs found in the GP, STGP and LinGP modules during the
// Phase 10 review (ledger IDs in each test name).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"
#include "Beagle/LinGP.hpp"
#include "Beagle/STGP.hpp"

#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{

Beagle::XML::ConstIterator parseText(Beagle::XML::Document& ioDocument, const std::string& inText)
{
	std::istringstream lISS(inText);
	ioDocument.parse(lISS, "test");
	return ioDocument.getFirstDataTag();
}

// The value of a register entry, to change it before the components are initialized.
template <class T>
T& entry(Beagle::Register& ioRegister, const std::string& inKey)
{
	Beagle::Object::Handle lEntry = ioRegister[inKey];
	REQUIRE(lEntry.getPointer() != nullptr);
	return Beagle::castObjectT<T&>(*lEntry);
}

// The boolean primitives AND, OR, NOT, A and B in one set.
Beagle::GP::PrimitiveSet::Handle makeBoolSet(const std::type_info* inRootType = NULL)
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet(inRootType);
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

// A leaf without a return type (getReturnType gives NULL).
class UntypedLeaf : public Beagle::GP::Primitive
{
public:
	UntypedLeaf() :
		Beagle::GP::Primitive(0, "UNTYPED")
	{ }
	virtual const std::type_info* getReturnType(Beagle::GP::Context&) const { return NULL; }
	virtual void                  execute(Beagle::GP::Datum&, Beagle::GP::Context&) { }
};

// A linear GP evaluation operator built with the constructor that takes a name.
class NamedLinGPEvalOp : public Beagle::LinGP::EvaluationOp
{
public:
	NamedLinGPEvalOp() :
		Beagle::LinGP::EvaluationOp("NamedLinGPEvalOp")
	{ }
	using Beagle::LinGP::EvaluationOp::evaluate;
	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::LinGP::Context&) { return NULL; }
};

} // namespace

TEST_CASE("gp-04: StatsCalcFitnessKozaOp uses each individual's fitness")
{
	Beagle::Deme lDeme;
	const float  lValues[3] = {0.25f, 0.75f, 0.5f};
	for(unsigned int i = 0; i < 3; ++i) {
		Beagle::GP::Individual::Handle lIndiv = new Beagle::GP::Individual;
		lIndiv->setFitness(new Beagle::GP::FitnessKoza(lValues[i], lValues[i], lValues[i], lValues[i], i + 1));
		lDeme.push_back(lIndiv);
	}
	Beagle::Context lContext;
	Beagle::Stats   lStats;
	Beagle::GP::StatsCalcFitnessKozaOp().calculateStatsDeme(lStats, lDeme, lContext);
	REQUIRE(lStats.size() == 7);
	CHECK(lStats[0].mID == "normalized");
	CHECK(lStats[0].mMax == doctest::Approx(0.75));
	CHECK(lStats[0].mMin == doctest::Approx(0.25));
	CHECK(lStats[0].mAvg == doctest::Approx(0.5));
	CHECK(lStats[4].mID == "hits");
	CHECK(lStats[4].mMax == doctest::Approx(2.0));
	CHECK(lStats[4].mMin == doctest::Approx(1.0));
}

TEST_CASE("gp-05: FitnessKoza::copy keeps the Koza measures")
{
	Beagle::System          lSystem;
	Beagle::GP::FitnessKoza lOriginal(0.5f, 0.25f, 3.0f, 4.0f, 7);
	Beagle::GP::FitnessKoza lCopy;
	Beagle::Member&         lCopyMember = lCopy;
	lCopyMember.copy(lOriginal, lSystem);
	CHECK(lCopy.getNormalizedFitness() == doctest::Approx(0.5));
	CHECK(lCopy.getAdjustedFitness() == doctest::Approx(0.25));
	CHECK(lCopy.getStandardizedFitness() == doctest::Approx(3.0));
	CHECK(lCopy.getRawFitness() == doctest::Approx(4.0));
	CHECK(lCopy.getHits() == 7);
	CHECK(lCopy.isValid());
}

TEST_CASE("gp-06: FitnessKoza::read marks a valid fitness as valid")
{
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseText(
		lDocument,
		"<Fitness type=\"GP-FitnessKoza\" valid=\"yes\"><Normalized>0.5</Normalized><Adjusted>0.25</Adjusted>"
		"<Standardized>3</Standardized><Raw>4</Raw><Hits>7</Hits></Fitness>");
	Beagle::GP::FitnessKoza lFitness;
	CHECK_FALSE(lFitness.isValid());
	lFitness.read(lRoot);
	CHECK(lFitness.isValid());
	CHECK(lFitness.getNormalizedFitness() == doctest::Approx(0.5));
	CHECK(lFitness.getHits() == 7);
}

TEST_CASE("gp-03: GP::InitGrowOp with gp.init.kozagrow and maximum depth 1 makes a leaf")
{
	Beagle::System::Handle lSystem = makeGPSystem(makeBoolSet());
	Beagle::GP::InitGrowOp lInitOp;
	initSystem(*lSystem, {&lInitOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::Bool>(ioRegister, "gp.init.kozagrow").getWrappedValue() = true;
	});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	for(unsigned int i = 0; i < 20; ++i) {
		Beagle::GP::Tree::Handle lTree = makeTree(0, {});
		lContext->setGenotypeHandle(lTree);
		lContext->setGenotypeIndex(0);
		CHECK(lInitOp.initTree(*lTree, 1, 1, *lContext) == 1);
		CHECK(lTree->size() == 1);
	}
}

TEST_CASE("sle-08: STGP::InitGrowConstrainedOp with gp.init.kozagrow and maximum depth 1 makes a leaf")
{
	Beagle::System::Handle              lSystem = makeGPSystem(makeBoolSet());
	Beagle::STGP::InitGrowConstrainedOp lInitOp;
	initSystem(*lSystem, {&lInitOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::Bool>(ioRegister, "gp.init.kozagrow").getWrappedValue() = true;
	});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	for(unsigned int i = 0; i < 20; ++i) {
		Beagle::GP::Tree::Handle lTree = makeTree(0, {});
		lContext->setGenotypeHandle(lTree);
		lContext->setGenotypeIndex(0);
		lContext->emptyCallStack();
		CHECK(lInitOp.initTree(*lTree, 1, 1, *lContext) == 1);
		CHECK(lTree->size() == 1);
	}
}

TEST_CASE("gp-09: GP::CrossoverOp mates individuals with different numbers of trees")
{
	Beagle::System::Handle  lSystem = makeGPSystem(makeBoolSet());
	Beagle::GP::CrossoverOp lCrossoverOp;
	initSystem(*lSystem, {&lCrossoverOp});
	const Beagle::GP::PrimitiveSet& lSet =
		*(*Beagle::castHandleT<Beagle::GP::PrimitiveSuperSet>(lSystem->getComponent("GP-PrimitiveSuperSet")))[0];
	const Beagle::GP::Node         lAnd(lSet.getPrimitiveByName("AND"), 3);
	const Beagle::GP::Node         lA(lSet.getPrimitiveByName("A"), 1);
	const Beagle::GP::Node         lB(lSet.getPrimitiveByName("B"), 1);
	Beagle::GP::Individual::Handle lIndiv1 = new Beagle::GP::Individual;
	lIndiv1->push_back(makeTree(0, {lAnd, lA, lB}));
	Beagle::GP::Individual::Handle lIndiv2 = new Beagle::GP::Individual;
	lIndiv2->push_back(makeTree(0, {lAnd, lB, lA}));
	lIndiv2->push_back(makeTree(0, {lA}));
	Beagle::GP::Context::Handle lContext1 = makeContext(lSystem, lIndiv1);
	Beagle::GP::Context::Handle lContext2 = makeContext(lSystem, lIndiv2);
	CHECK_NOTHROW(lCrossoverOp.mate(*lIndiv1, *lContext1, *lIndiv2, *lContext2));
}

TEST_CASE("gp-10: GP::Tree::readWithContext reports an empty <Genotype>")
{
	Beagle::System::Handle lSystem = makeGPSystem(makeBoolSet());
	initSystem(*lSystem, {});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	Beagle::XML::Document          lDocument;
	Beagle::XML::ConstIterator     lRoot = parseText(lDocument, "<Genotype type=\"GP-Tree\" primitSetId=\"0\"/>");
	Beagle::GP::Tree               lTree;
	CHECK_THROWS_AS(lTree.readWithContext(lRoot, *lContext), Beagle::IOException);
}

TEST_CASE("gp-14: GP::PrimitiveSuperSet::readWithSystem keeps the root type of the set")
{
	Beagle::System::Handle lSystem = makeGPSystem(makeBoolSet(&typeid(Beagle::Bool)));
	initSystem(*lSystem, {});
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet =
		Beagle::castHandleT<Beagle::GP::PrimitiveSuperSet>(lSystem->getComponent("GP-PrimitiveSuperSet"));
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseText(lDocument,
	                                             "<GP-PrimitiveSuperSet><GP-PrimitiveSet><GP-Primitive name=\"AND\"/>"
	                                             "<GP-Primitive name=\"A\"/></GP-PrimitiveSet></GP-PrimitiveSuperSet>");
	lSuperSet->readWithSystem(lRoot, *lSystem);
	REQUIRE(lSuperSet->size() == 1);
	CHECK((*lSuperSet)[0]->size() == 2);
	REQUIRE(((*lSuperSet)[0]->getRootType() != NULL));
	CHECK(*(*lSuperSet)[0]->getRootType() == typeid(Beagle::Bool));
}

TEST_CASE("gp-15: GP::MutationEphemeralOpT stops with a message on a primitive that is not an ephemeral")
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::Add);
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(1.0)));
	Beagle::System::Handle                           lSystem = makeGPSystem(lSet);
	Beagle::GP::MutationEphemeralOpT<Beagle::Double> lMutationOp;
	initSystem(*lSystem, {&lMutationOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::String>(ioRegister, "gp.muteph.primit").getWrappedValue() = "X";
	});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("X"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	std::string                 lMessage;
	try {
		lMutationOp.mutate(*lIndividual, *lContext);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("'X'") != std::string::npos);
	CHECK(lMessage.find("gp.muteph.primit") != std::string::npos);
}

TEST_CASE("gp-17: GP::DivideT<Int> protects the division by zero")
{
	Beagle::System::Handle   lSystem = new Beagle::System;
	Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
	lTree->push_back(Beagle::GP::Node(new Beagle::GP::DivideT<Beagle::Int>, 3));
	lTree->push_back(Beagle::GP::Node(new Beagle::GP::TokenT<Beagle::Int>("N", Beagle::Int(7)), 1));
	lTree->push_back(Beagle::GP::Node(new Beagle::GP::TokenT<Beagle::Int>("Z", Beagle::Int(0)), 1));
	Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
	lContext->setSystemHandle(lSystem);
	lContext->setGenotypeHandle(lTree);
	lContext->pushCallStack(0);
	Beagle::Int lResult(5);
	(*lTree)[0].mPrimitive->execute(lResult, *lContext);
	CHECK(lResult.getWrappedValue() == 1);
}

TEST_CASE("gp-18: GP::Invoker::getArgType stops with a message when the arguments are not in the invoked tree's set")
{
	Beagle::GP::PrimitiveSet::Handle    lSet0 = makeBoolSet();
	const Beagle::GP::Primitive::Handle lInvoker = new Beagle::GP::ADF(1, 1, "ADF1", "ARGB");
	lSet0->insert(lInvoker);
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSuperSet->insert(lSet0);
	// No ARGB primitive in the set of the invoked tree.
	lSuperSet->insert(makeBoolSet());
	Beagle::System::Handle lSystem = makeGPSystem(lSuperSet);
	initSystem(*lSystem, {});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lInvoker, 2), Beagle::GP::Node(lSet0->getPrimitiveByName("A"), 1)}));
	lIndividual->push_back(makeTree(1, {Beagle::GP::Node(lSet0->getPrimitiveByName("B"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	lContext->setGenotypeHandle((*lIndividual)[0]);
	lContext->setGenotypeIndex(0);
	lContext->pushCallStack(0);
	CHECK_THROWS_AS(lInvoker->getArgType(0, *lContext), Beagle::RunTimeException);
}

TEST_CASE("gp-20: GP::TermMaxHitsOp stops with a message on a fitness that is not a Koza fitness")
{
	Beagle::System::Handle    lSystem = makeGPSystem(makeBoolSet());
	Beagle::GP::TermMaxHitsOp lTermOp;
	initSystem(*lSystem, {&lTermOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::UInt>(ioRegister, "gp.term.maxhits").getWrappedValue() = 3;
	});
	Beagle::Deme                   lDeme;
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->setFitness(new Beagle::EC::FitnessSimple(0.5));
	lDeme.push_back(lIndividual);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	CHECK_THROWS_AS(lTermOp.terminate(lDeme, *lContext), Beagle::RunTimeException);
}

TEST_CASE("gp-11: GP::Primitive::validate logs the rejection of an untyped root")
{
	// The root type is Bool and the root primitive has no return type: the root is
	// rejected (unchanged rule); a Debug build used to dereference the NULL type
	// while building the verbose log message.
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet(&typeid(Beagle::Bool));
	lSet->insert(new UntypedLeaf);
	Beagle::System::Handle lSystem = makeGPSystem(lSet);
	initSystem(*lSystem, {});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("UNTYPED"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	lContext->setGenotypeHandle((*lIndividual)[0]);
	lContext->setGenotypeIndex(0);
	lContext->pushCallStack(0);
	bool lValid = true;
	CHECK_NOTHROW(lValid = (*(*lIndividual)[0])[0].mPrimitive->validate(*lContext));
	CHECK_FALSE(lValid);
}

// Beagle_ValidateParameterM checks gp.try as in the crossover operators; it was
// compiled in Debug builds only until the Phase 10 ruling 4j.
TEST_CASE("sle-07: the STGP shrink mutation and constrained initializations reject gp.try=0")
{
	Beagle::System::Handle                    lSystem = makeGPSystem(makeBoolSet());
	Beagle::STGP::MutationShrinkConstrainedOp lShrinkOp;
	Beagle::STGP::InitGrowConstrainedOp       lGrowOp;
	Beagle::STGP::InitFullConstrainedOp       lFullOp;
	initSystem(*lSystem, {&lShrinkOp, &lGrowOp, &lFullOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::UInt>(ioRegister, "gp.try").getWrappedValue() = 0;
	});
	const Beagle::GP::PrimitiveSet& lSet =
		*(*Beagle::castHandleT<Beagle::GP::PrimitiveSuperSet>(lSystem->getComponent("GP-PrimitiveSuperSet")))[0];
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet.getPrimitiveByName("NOT"), 2), Beagle::GP::Node(lSet.getPrimitiveByName("A"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	CHECK_THROWS_AS(lShrinkOp.mutate(*lIndividual, *lContext), Beagle::ValidationException);
	CHECK((*lIndividual)[0]->size() == 2);

	Beagle::GP::Tree::Handle lTree = makeTree(0, {});
	lContext->setGenotypeHandle(lTree);
	lContext->setGenotypeIndex(0);
	CHECK_THROWS_AS(lGrowOp.initTree(*lTree, 1, 3, *lContext), Beagle::ValidationException);
	CHECK_THROWS_AS(lFullOp.initTree(*lTree, 1, 3, *lContext), Beagle::ValidationException);
}


// The size checks of LinGP::InitializationOp run in every build (see also test_lingp.cpp).
TEST_CASE("sle-04: LinGP::InitializationOp rejects a minimum size above the maximum size")
{
	Beagle::LinGP::InitializationOp lInitOp(Beagle::IntArray(1, 5), Beagle::IntArray(1, 2));
	Beagle::Individual              lIndividual;
	Beagle::Context                 lContext;
	std::string                     lMessage;
	try {
		lInitOp.initIndividual(lIndividual, lContext);
	} catch(Beagle::ValidationException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage == "The parameter lingp.init.maxsize is invalid (value 1 below the minimum size).");
}

TEST_CASE("sle-05: LinGP::EvaluationOp can be constructed with a name")
{
	NamedLinGPEvalOp lEvalOp;
	CHECK(lEvalOp.getName() == "NamedLinGPEvalOp");
}

TEST_CASE("sle-10: LinGP::InstructionSuperSet::readWithSystem rejects more sets than it holds")
{
	Beagle::LinGP::InstructionSuperSet lSuperSet;
	lSuperSet.insert(new Beagle::LinGP::InstructionSet);
	Beagle::System             lSystem;
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot =
		parseText(lDocument, "<LinGP-InstructionSuperSet><InstructionSet/><InstructionSet/></LinGP-InstructionSuperSet>");
	CHECK_THROWS_AS(lSuperSet.readWithSystem(lRoot, lSystem), Beagle::IOException);
}

TEST_CASE("gp-07: reading a GP tree does not draw random numbers")
{
	// Tree::readSubTree asks each primitive for a reference with giveReference(),
	// so a generator primitive drew a value (EphemeralT) or an index (Argument)
	// that the read then replaced. A restart from a milestone thus moved the
	// restored randomizer, and the restarted run differed from the uninterrupted one.
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::Add);
	lSet->insert(new Beagle::GP::EphemeralDouble);
	lSet->insert(new Beagle::GP::Argument(new Beagle::Double::Alloc));
	Beagle::System::Handle lSystem = makeGPSystem(lSet);
	initSystem(*lSystem, {});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Tree::Handle       lTree = new Beagle::GP::Tree;
	lIndividual->push_back(lTree);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	lContext->setGenotypeHandle(lTree);
	lContext->setGenotypeIndex(0);

	const std::string lText =
		"<Genotype type=\"GP-Tree\" size=\"5\" depth=\"3\" primitSetId=\"0\" nbArgs=\"2\">"
		"<ADD><ADD><E value=\"0.25\"/><ARG id=\"1\"/></ADD><E value=\"-0.5\"/></ADD></Genotype>";
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseText(lDocument, lText);
	const std::string          lStateBefore = lSystem->getRandomizer().getState();
	lTree->readWithContext(lRoot, *lContext);
	CHECK(lSystem->getRandomizer().getState() == lStateBefore);

	// The values read are those of the file.
	REQUIRE(lTree->size() == 5);
	Beagle::Double lValue;
	(*lTree)[2].mPrimitive->getValue(lValue);
	CHECK(lValue.getWrappedValue() == 0.25);
	(*lTree)[4].mPrimitive->getValue(lValue);
	CHECK(lValue.getWrappedValue() == -0.5);
	Beagle::GP::Argument::Handle lArgument = Beagle::castHandleT<Beagle::GP::Argument>((*lTree)[3].mPrimitive);
	CHECK(lArgument->getIndex() == 1);

	// Generating a tree still draws: the generators keep their giveReference().
	Beagle::GP::Primitive::Handle lGenerated =
		(*lSet)[1]->giveReference(Beagle::GP::Primitive::eTerminal, *lContext);
	CHECK(lGenerated != (*lSet)[1]);
	CHECK(lSystem->getRandomizer().getState() != lStateBefore);
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("R2-1: GP::Individual, GP::Context and GP::Tree bounds assertions reject indices of an empty container (Debug)")
{
	// size()-1 wrapped to the largest value on an empty container, so the
	// assertions accepted every index.
	Beagle::GP::Individual lIndividual;
	CHECK_THROWS_AS(lIndividual[0], Beagle::AssertException);
	const Beagle::GP::Individual& lConstIndividual = lIndividual;
	CHECK_THROWS_AS(lConstIndividual[0], Beagle::AssertException);

	Beagle::GP::Context lContext;
	CHECK_THROWS_AS(lContext[0], Beagle::AssertException);
	CHECK_THROWS_AS(lContext.getCallStackElement(0), Beagle::AssertException);

	Beagle::GP::Tree lTree;
	CHECK_THROWS_AS(lTree.swap(0, 0), Beagle::AssertException);
}

namespace
{

// A leaf that evaluates a child of the node on top of the call stack, as
// GP::Argument does for the invoker's node.
class ChildCaller : public Beagle::GP::Primitive
{
public:
	ChildCaller() :
		Beagle::GP::Primitive(0, "CALLER")
	{ }
	void call(unsigned int inN, Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
	{
		getArgument(inN, outResult, ioContext);
	}
	virtual void execute(Beagle::GP::Datum&, Beagle::GP::Context&) { }
};

} // namespace

TEST_CASE("R2-gp: GP::Primitive::getArgument bounds the index by the arity of the node on the call stack (Debug)")
{
	// The bound used the caller's arity: 0-1 wrapped to the largest value for a leaf
	// such as GP::Argument, so any index was accepted and a sibling was executed.
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	Beagle::System::Handle           lSystem = makeGPSystem(lSet);
	initSystem(*lSystem, {});
	// AND(NOT(A), B): NOT, at index 1, has one child.
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 4), Beagle::GP::Node(lSet->getPrimitiveByName("NOT"), 2), Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1), Beagle::GP::Node(lSet->getPrimitiveByName("B"), 1)}));
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	lContext->setGenotypeHandle((*lIndividual)[0]);
	lContext->setGenotypeIndex(0);
	lContext->pushCallStack(0);
	lContext->pushCallStack(1);
	ChildCaller  lCaller;
	Beagle::Bool lResult(false);
	lCaller.call(0, lResult, *lContext);
	CHECK(lResult.getWrappedValue() == true);
	CHECK_THROWS_AS(lCaller.call(1, lResult, *lContext), Beagle::AssertException);
}
#endif // BEAGLE_NDEBUG

namespace
{

// A LinGP instruction that records the execution index and count it sees, then
// executes the next instruction.
class RecordInstruction : public Beagle::LinGP::Instruction
{
public:
	explicit RecordInstruction(std::vector<std::pair<unsigned int, unsigned int>>& ioSeen) :
		Beagle::LinGP::Instruction("Record"),
		mSeen(ioSeen)
	{ }
	virtual void execute(Beagle::LinGP::Context& ioContext)
	{
		mSeen.push_back(std::make_pair(ioContext.getExecIndex(), ioContext.getExecCount()));
		execNextInstruction(ioContext);
	}

private:
	std::vector<std::pair<unsigned int, unsigned int>>& mSeen;
};

} // namespace

TEST_CASE("sle-09: LinGP::Program::interpret resets the execution counter and counts the first instruction")
{
	std::vector<std::pair<unsigned int, unsigned int>> lSeen;
	Beagle::LinGP::Program::Handle                     lProgram = new Beagle::LinGP::Program;
	for(unsigned int i = 0; i < 5; ++i)
		lProgram->push_back(new RecordInstruction(lSeen));
	Beagle::Individual::Handle lIndividual = new Beagle::Individual;
	lIndividual->push_back(lProgram);
	Beagle::LinGP::Context lContext;
	lContext.setSystemHandle(new Beagle::System);
	lContext.setIndividualHandle(lIndividual);

	// No limit: the five instructions, at indices 0 to 4, counted 1 to 5.
	lProgram->interpret(lContext);
	REQUIRE(lSeen.size() == 5);
	for(unsigned int i = 0; i < 5; ++i) {
		CHECK(lSeen[i].first == i);
		CHECK(lSeen[i].second == i + 1);
	}
	CHECK(lContext.getExecCount() == 5);

	// A limit of 3 executes three instructions, the first included, and so does a
	// second interpretation with the same context.
	lContext.setExecLimit(3);
	for(unsigned int lRun = 0; lRun < 2; ++lRun) {
		lSeen.clear();
		lProgram->interpret(lContext);
		CHECK(lSeen.size() == 3);
		CHECK(lContext.getExecCount() == 3);
		CHECK(lContext.getExecIndex() == 0);
	}

	// A limit of 1 executes the first instruction only.
	lContext.setExecLimit(1);
	lSeen.clear();
	lProgram->interpret(lContext);
	CHECK(lSeen.size() == 1);
}


namespace
{

// A Double argument that shows the depth of its per-thread frame stacks.
class StackArgument : public Beagle::GP::ArgumentT<Beagle::Double>
{
public:
	explicit StackArgument(unsigned int inEvalMode, unsigned int inIndex = eGenerator) :
		Beagle::GP::ArgumentT<Beagle::Double>(inEvalMode, inIndex, "ARG")
	{ }
	size_t caches() { return mSharedData->mCaches.local().size(); }
	size_t contexts() { return mSharedData->mEvalContext.local().size(); }
};

// A terminal whose execution throws.
class ThrowingLeaf : public Beagle::GP::Primitive
{
public:
	ThrowingLeaf() :
		Beagle::GP::Primitive(0, "THROW")
	{ }
	virtual void execute(Beagle::GP::Datum&, Beagle::GP::Context&) { throw Beagle_RunTimeExceptionM("thrown by THROW"); }
};

// A call with two arguments, standing in for the invoker of an ADF.
class TwoArgNode : public Beagle::GP::Primitive
{
public:
	TwoArgNode() :
		Beagle::GP::Primitive(2, "TWOARGS")
	{ }
	virtual void execute(Beagle::GP::Datum&, Beagle::GP::Context&) { }
};

// A one-argument invoker of a fixed tree whose invocation throws.
class ThrowingInvoker : public Beagle::GP::Invoker
{
public:
	explicit ThrowingInvoker(Beagle::GP::Tree::Handle inTree) :
		Beagle::GP::Invoker(0, 1, "TINV", "ARG"),
		mTree(inTree)
	{ }
	virtual Handle                   generateInvoker(unsigned int, std::string, std::string, Beagle::GP::Context&) const { return NULL; }
	virtual void                     getCandidatesToInvoke(std::vector<unsigned int>&, unsigned int, Beagle::GP::Context&) const { }
	virtual Beagle::GP::Tree::Handle getInvokedTree(Beagle::GP::Context&) const { return mTree; }
	virtual void                     invoke(Beagle::GP::Datum&, Beagle::GP::Tree::Handle, Beagle::GP::Context&) { throw Beagle_RunTimeExceptionM("thrown by the invoked tree"); }

private:
	Beagle::GP::Tree::Handle mTree;
};

} // namespace

TEST_CASE("gp-19: GP::Argument keeps its frames when the evaluation of an argument throws")
{
	for(unsigned int lMode : {Beagle::GP::Argument::eCaching, Beagle::GP::Argument::eJustInTime}) {
		CAPTURE(lMode);
		Beagle::System::Handle   lSystem = makeGPSystem(new Beagle::GP::PrimitiveSet);
		Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
		lTree->push_back(Beagle::GP::Node(new TwoArgNode, 3));
		lTree->push_back(Beagle::GP::Node(new ThrowingLeaf, 1));
		lTree->push_back(Beagle::GP::Node(new Beagle::GP::TokenT<Beagle::Double>("B", Beagle::Double(2.5)), 1));
		Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
		lContext->setSystemHandle(lSystem);
		lContext->setGenotypeHandle(lTree);
		lContext->pushCallStack(0);

		StackArgument lArg(lMode, 0);
		lArg.pushExecutionContext(2, *lContext);
		const size_t lCaches = lArg.caches();
		REQUIRE(lArg.contexts() == 1);
		Beagle::Double lResult;
		CHECK_THROWS_AS(lArg.execute(lResult, *lContext), Beagle::RunTimeException);
		CHECK(lArg.caches() == lCaches);
		CHECK(lArg.contexts() == 1);
		lArg.popExecutionContext();
		CHECK(lArg.caches() == 0);
		CHECK(lArg.contexts() == 0);
	}
}

TEST_CASE("gp-19: GP::Invoker pops the argument frames when the invoked tree throws")
{
	StackArgument*                   lArg = new StackArgument(Beagle::GP::Argument::eCaching);
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(1.0)));
	lSet->insert(lArg); // the set holds the reference
	Beagle::System::Handle lSystem = makeGPSystem(lSet);
	initSystem(*lSystem, {});
	Beagle::GP::Tree::Handle lCalled = makeTree(0, {Beagle::GP::Node(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(1.0)), 1)});
	lCalled->setNumberArguments(1);
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(lCalled);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	lContext->setGenotypeHandle(lCalled);
	lContext->setGenotypeIndex(0);

	ThrowingInvoker lInvoker(lCalled);
	Beagle::Double  lResult;
	CHECK_THROWS_AS(lInvoker.execute(lResult, *lContext), Beagle::RunTimeException);
	CHECK(lArg->caches() == 0);
	CHECK(lArg->contexts() == 0);
}

namespace
{

// The message of GP::InitHalfOp::initIndividual after inSet changes the register.
std::string gpInitMessage(std::function<void(Beagle::Register&)> inSet, Beagle::GP::PrimitiveSuperSet::Handle inSuperSet = NULL)
{
	if(inSuperSet == NULL) {
		inSuperSet = new Beagle::GP::PrimitiveSuperSet;
		inSuperSet->insert(makeBoolSet());
	}
	Beagle::System::Handle lSystem = makeGPSystem(inSuperSet);
	Beagle::GP::InitHalfOp lInitOp;
	initSystem(*lSystem, {&lInitOp}, inSet);
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	try {
		lInitOp.initIndividual(*lIndividual, *lContext);
	} catch(Beagle::Exception& inException) {
		return inException.getMessage();
	}
	return "";
}

} // namespace

TEST_CASE("GP-2: GP::InitializationOp validates its depth, tree and argument ranges in every build")
{
	CHECK(gpInitMessage(nullptr) == "");
	CHECK(gpInitMessage([](Beagle::Register& ioRegister) {
			  entry<Beagle::UInt>(ioRegister, "gp.init.mindepth").getWrappedValue() = 4;
			  entry<Beagle::UInt>(ioRegister, "gp.init.maxdepth").getWrappedValue() = 3;
		  }) == "The parameter gp.init.maxdepth is invalid (below gp.init.mindepth).");
	CHECK(gpInitMessage([](Beagle::Register& ioRegister) {
			  entry<Beagle::UInt>(ioRegister, "gp.init.mintree").getWrappedValue() = 2;
		  }) == "The parameter gp.init.maxtree is invalid (below gp.init.mintree).");
	CHECK(gpInitMessage([](Beagle::Register& ioRegister) {
			  entry<Beagle::UIntArray>(ioRegister, "gp.tree.minargs").assign(1, 2);
			  entry<Beagle::UIntArray>(ioRegister, "gp.tree.maxargs").assign(1, 1);
		  }) == "The parameter gp.tree.maxargs is invalid (below gp.tree.minargs for tree 1).");
	CHECK(gpInitMessage(nullptr, new Beagle::GP::PrimitiveSuperSet).find("no primitive sets in the primitive super set") != std::string::npos);
}

TEST_CASE("R2-gp: GP::InitializationOp rejects an empty gp.tree.maxargs or gp.tree.minargs")
{
	// The last element applies to the trees past the array; an empty array had none
	// (back() on an empty vector: undefined behaviour).
	CHECK(gpInitMessage([](Beagle::Register& ioRegister) {
			  entry<Beagle::UIntArray>(ioRegister, "gp.tree.maxargs").clear();
		  }) == "The parameter gp.tree.maxargs is invalid (empty).");
	CHECK(gpInitMessage([](Beagle::Register& ioRegister) {
			  entry<Beagle::UIntArray>(ioRegister, "gp.tree.minargs").clear();
		  }) == "The parameter gp.tree.minargs is invalid (empty).");
}

TEST_CASE("GP-2: GP::Module::giveReference without a module to call returns a generator")
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(1.0)));
	Beagle::GP::Module::Handle lModule = new Beagle::GP::Module;
	lSet->insert(lModule);
	Beagle::System::Handle lSystem = makeGPSystem(lSet);
	initSystem(*lSystem, {});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Tree::Handle       lTree = makeTree(0, {});
	lIndividual->push_back(lTree);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	lContext->setGenotypeHandle(lTree);
	lContext->setGenotypeIndex(0);
	Beagle::GP::Primitive::Handle lReference = lModule->giveReference(1, *lContext);
	REQUIRE(lReference.getPointer() != nullptr);
	CHECK(Beagle::castHandleT<Beagle::GP::Module>(lReference)->getIndex() == Beagle::GP::Invoker::eGenerator);
}

TEST_CASE("GP-2: GP::InitGrowOp names the primitive set of the tree, not the tree, when it has no leaf")
{
	// One set, without a leaf; the second tree of an individual uses it too.
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::And);
	Beagle::System::Handle lSystem = makeGPSystem(lSet);
	Beagle::GP::InitGrowOp lInitOp;
	initSystem(*lSystem, {&lInitOp});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	Beagle::GP::Tree::Handle       lTree = makeTree(0, {});
	lContext->setGenotypeHandle(lTree);
	lContext->setGenotypeIndex(1);
	std::string lMessage;
	try {
		lInitOp.initTree(*lTree, 1, 1, *lContext);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage == "There is no leaf (primitive without argument) in the 1st primitive set!");
}

namespace
{

// What the console logger of ioSystem writes, at level inLevel, while inCall runs.
std::string captureLog(Beagle::System& ioSystem, unsigned int inLevel, const std::function<void()>& inCall)
{
	entry<Beagle::UInt>(ioSystem.getRegister(), "lg.console.level").getWrappedValue() = inLevel;
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		inCall();
		ioSystem.getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	return lCapture.str();
}

} // namespace

TEST_CASE("GP-3/GP-4: GP log messages give 1-based ordinals")
{
#ifndef BEAGLE_NDEBUG
	// Verbose messages are compiled in Debug builds only.
	SUBCASE("Primitive::validate names the parent node from 1st")
	{
		Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet(&typeid(Beagle::Bool));
		lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("D", Beagle::Double(1.0)));
		Beagle::System::Handle lSystem = makeGPSystem(lSet);
		initSystem(*lSystem, {});
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("NOT"), 2), Beagle::GP::Node(lSet->getPrimitiveByName("D"), 1)}));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		lContext->setGenotypeHandle((*lIndividual)[0]);
		lContext->setGenotypeIndex(0);
		lContext->pushCallStack(0);
		lContext->pushCallStack(1);
		bool              lValid = true;
		const std::string lLog = captureLog(*lSystem, 6, [&]() { lValid = (*(*lIndividual)[0])[1].mPrimitive->validate(*lContext); });
		CHECK_FALSE(lValid);
		INFO(lLog);
		CHECK(lLog.find("required by its parent ('NOT') at the 1st node of the same tree") != std::string::npos);
	}
#endif // BEAGLE_NDEBUG
	SUBCASE("MutationInsertOp names the tree from 1st")
	{
		Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
		Beagle::System::Handle           lSystem = makeGPSystem(lSet);
		Beagle::GP::MutationInsertOp     lMutationOp;
		initSystem(*lSystem, {&lMutationOp});
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1)}));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		bool                        lMutated = false;
		const std::string           lLog = captureLog(*lSystem, 6, [&]() { lMutated = lMutationOp.mutate(*lIndividual, *lContext); });
		REQUIRE(lMutated);
		INFO(lLog);
		CHECK(lLog.find("of the 1st tree of the actual individual") != std::string::npos);
	}
	SUBCASE("MutationEphemeralOpT names the individual, not the tree")
	{
		Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
		lSet->insert(new Beagle::GP::EphemeralDouble);
		Beagle::System::Handle                lSystem = makeGPSystem(lSet);
		Beagle::GP::MutationEphemeralDoubleOp lMutationOp;
		initSystem(*lSystem, {&lMutationOp});
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("E"), 1)}));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		lContext->setIndividualIndex(4);
		lContext->setGenotypeIndex(0);
		const std::string lLog = captureLog(*lSystem, 4, [&]() { lMutationOp.mutate(*lIndividual, *lContext); });
		INFO(lLog);
		CHECK(lLog.find("Mutating 5th individual") != std::string::npos);
	}
}

namespace
{

// Mutates fresh copies of a tree inRuns times; after each call, the context must
// hold the genotype it held before (a sentinel tree, index 7) and an empty call stack.
void checkMutationRestoresContext(Beagle::EC::MutationOp& ioMutationOp, Beagle::GP::PrimitiveSet::Handle inSet,
                                  const std::vector<Beagle::GP::Node>& inNodes, unsigned int inRuns,
                                  std::function<void(Beagle::Register&)> inSet2 = nullptr)
{
	Beagle::System::Handle lSystem = makeGPSystem(inSet);
	initSystem(*lSystem, {&ioMutationOp}, inSet2);
	Beagle::GP::Tree::Handle lSentinel = makeTree(0, {});
	for(unsigned int i = 0; i < inRuns; ++i) {
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeTree(0, inNodes));
		Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
		lContext->setGenotypeHandle(lSentinel);
		lContext->setGenotypeIndex(7);
		lContext->emptyCallStack();
		ioMutationOp.mutate(*lIndividual, *lContext);
		CHECK(lContext->getGenotypeIndex() == 7);
		CHECK(lContext->getGenotypeHandle() == lSentinel);
		CHECK(lContext->getCallStackSize() == 0);
	}
}

} // namespace

TEST_CASE("GP-3: the GP mutations restore the context's genotype and leave the call stack empty")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeBoolSet();
	// AND(OR(A, B), NOT(A)): depth 3.
	const std::vector<Beagle::GP::Node> lNodes = {
		Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 6), Beagle::GP::Node(lSet->getPrimitiveByName("OR"), 3),
		Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1), Beagle::GP::Node(lSet->getPrimitiveByName("B"), 1),
		Beagle::GP::Node(lSet->getPrimitiveByName("NOT"), 2), Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1)};
	SUBCASE("MutationStandardOp, including the early return on a node deeper than gp.tree.maxdepth")
	{
		Beagle::GP::MutationStandardOp lOp;
		checkMutationRestoresContext(lOp, lSet, lNodes, 20, [](Beagle::Register& ioRegister) {
			entry<Beagle::UInt>(ioRegister, "gp.tree.maxdepth").getWrappedValue() = 1;
		});
	}
	SUBCASE("MutationShrinkOp")
	{
		Beagle::GP::MutationShrinkOp lOp;
		checkMutationRestoresContext(lOp, lSet, lNodes, 20);
	}
	SUBCASE("MutationSwapOp, including a node with no replacement")
	{
		Beagle::GP::MutationSwapOp lOp;
		checkMutationRestoresContext(lOp, lSet, lNodes, 20);
		// XOR has 2 arguments but is not in the set: no primitive of the set replaces NOT(A) below.
		Beagle::GP::PrimitiveSet::Handle lNoNot = new Beagle::GP::PrimitiveSet;
		lNoNot->insert(new Beagle::GP::And);
		lNoNot->insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
		Beagle::GP::MutationSwapOp lOp2;
		checkMutationRestoresContext(lOp2, lNoNot, {Beagle::GP::Node(new Beagle::GP::Not, 2), Beagle::GP::Node(lNoNot->getPrimitiveByName("A"), 1)}, 20);
	}
	SUBCASE("MutationSwapSubtreeOp")
	{
		Beagle::GP::MutationSwapSubtreeOp lOp;
		checkMutationRestoresContext(lOp, lSet, lNodes, 20);
	}
	SUBCASE("MutationInsertOp")
	{
		Beagle::GP::MutationInsertOp lOp;
		checkMutationRestoresContext(lOp, lSet, lNodes, 20);
	}
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("GP-1/GP-3: the one-argument NOT primitives assert on an argument index of 1 (Debug)")
{
	Beagle::GP::Context    lContext;
	Beagle::GP::Not        lNot;
	Beagle::GP::BitwiseNot lBitwiseNot;
	CHECK(lNot.getArgType(0, lContext) == &typeid(Beagle::Bool));
	CHECK(lBitwiseNot.getArgType(0, lContext) == &typeid(Beagle::Int));
	CHECK_THROWS_AS(lNot.getArgType(1, lContext), Beagle::AssertException);
	CHECK_THROWS_AS(lBitwiseNot.getArgType(1, lContext), Beagle::AssertException);
}
#endif // BEAGLE_NDEBUG

TEST_CASE("GP-1/GP-4: GP::Tree::deparse writes tokens by name and handles ABS and arguments")
{
	Beagle::GP::TokenT<Beagle::Double>::Handle lX = new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.5));
	Beagle::GP::ArgumentT<Beagle::Double>      lArgGenerator;
	Beagle::GP::Tree::Handle                   lTree = makeTree(0, {Beagle::GP::Node(new Beagle::GP::AddT<Beagle::Double>, 4), Beagle::GP::Node(lX, 1), Beagle::GP::Node(new Beagle::GP::AbsT<Beagle::Double>, 2), Beagle::GP::Node(lArgGenerator.generateArgument(1), 1)});
	std::string                                lExpression;
	CHECK_NOTHROW(lExpression = lTree->deparse());
	CHECK(lExpression == "(X+ABS(ARG1))");
}

TEST_CASE("R2-gp: GP::EphemeralT::deparse writes the constant's value")
{
	// It used the default Primitive::deparse, which wrote E() for every constant.
	Beagle::GP::EphemeralDouble lGenerator;
	Beagle::GP::Tree::Handle    lTree = makeTree(0, {Beagle::GP::Node(new Beagle::GP::AddT<Beagle::Double>, 3), Beagle::GP::Node(new Beagle::GP::EphemeralDouble(new Beagle::Double(0.25)), 1), Beagle::GP::Node(new Beagle::GP::EphemeralDouble(new Beagle::Double(-1.5)), 1)});
	CHECK(lTree->deparse() == "(0.25+-1.5)");
	std::vector<std::string> lNoArgs;
	CHECK(lGenerator.deparse(lNoArgs) == "E");
}

TEST_CASE("GP-4: GP::PrimitiveSet::insert makes the next selection see the new primitive")
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
	Beagle::System::Handle lSystem = makeGPSystem(lSet);
	initSystem(*lSystem, {});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	REQUIRE(lSet->select(Beagle::GP::Primitive::eTerminal, *lContext)->getName() == "A");
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("B", Beagle::Bool(false)), 1000.0);
	bool lSawB = false;
	for(unsigned int i = 0; i < 50; ++i) {
		if(lSet->select(Beagle::GP::Primitive::eTerminal, *lContext)->getName() == "B") lSawB = true;
	}
	CHECK(lSawB);
}

TEST_CASE("STGP-1: the constrained initializations stop with a message when no valid tree exists")
{
	// Root type Bool; NOT takes a Bool, and the only leaf is a Double: no valid tree.
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet(&typeid(Beagle::Bool));
	lSet->insert(new Beagle::GP::Not);
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("D", Beagle::Double(1.0)));
	Beagle::System::Handle              lSystem = makeGPSystem(lSet);
	Beagle::STGP::InitGrowConstrainedOp lGrowOp;
	Beagle::STGP::InitFullConstrainedOp lFullOp;
	initSystem(*lSystem, {&lGrowOp, &lFullOp});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, lIndividual);
	Beagle::GP::Tree::Handle       lTree = makeTree(0, {});
	lContext->setGenotypeHandle(lTree);
	lContext->setGenotypeIndex(0);
	CHECK_THROWS_AS(lFullOp.initTree(*lTree, 1, 2, *lContext), Beagle::RunTimeException);
	CHECK_THROWS_AS(lGrowOp.initTree(*lTree, 1, 2, *lContext), Beagle::RunTimeException);
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("STGP-1: STGP::CrossoverConstrainedOp::mate asserts that the parents are distinct (Debug)")
{
	Beagle::GP::PrimitiveSet::Handle     lSet = makeBoolSet();
	Beagle::System::Handle               lSystem = makeGPSystem(lSet);
	Beagle::STGP::CrossoverConstrainedOp lCrossoverOp;
	initSystem(*lSystem, {&lCrossoverOp});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	lIndividual->push_back(makeTree(0, {Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 3), Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1), Beagle::GP::Node(lSet->getPrimitiveByName("B"), 1)}));
	Beagle::GP::Context::Handle lContext1 = makeContext(lSystem, lIndividual);
	Beagle::GP::Context::Handle lContext2 = makeContext(lSystem, lIndividual);
	// The assertion must be the one at the start of mate(), not a later one.
	std::string  lFile;
	unsigned int lLine = 0;
	try {
		lCrossoverOp.mate(*lIndividual, *lContext1, *lIndividual, *lContext2);
	} catch(Beagle::AssertException& inException) {
		lFile = inException.getFileName();
		lLine = inException.getLineNumber();
	}
	INFO(lFile << ":" << lLine);
	CHECK(lFile.find("CrossoverConstrainedOp.cpp") != std::string::npos);
	// The line of the distinct-parents assertion, looked up in the source file
	// the exception names, so that the test does not pin a line number.
	unsigned int  lExpected = 0;
	std::ifstream lSource(lFile.c_str());
	std::string   lText;
	for(unsigned int lNumber = 1; std::getline(lSource, lText); ++lNumber) {
		if(lText.find("Beagle_AssertM(&ioIndiv1 != &ioIndiv2)") != std::string::npos) {
			lExpected = lNumber;
			break;
		}
	}
	REQUIRE(lExpected != 0);
	CHECK(lLine == lExpected);
}
#endif // BEAGLE_NDEBUG
