// Tests of the LinGP library: the instruction super set as a system component
// (ruling D3 of Phase 10 PR D) and the LinGP operators (ledger tag LinGP-1).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/LinGP.hpp"

#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// An instruction that does nothing but execute the next one.
class NopInstruction : public Beagle::LinGP::Instruction
{
public:
	explicit NopInstruction(std::string inName) :
		Beagle::LinGP::Instruction(inName)
	{ }
	virtual void execute(Beagle::LinGP::Context& ioContext)
	{
		execNextInstruction(ioContext);
	}
};

// A set holding the instructions A, B and C.
Beagle::LinGP::InstructionSet::Handle makeSet()
{
	Beagle::LinGP::InstructionSet::Handle lSet = new Beagle::LinGP::InstructionSet;
	lSet->insert(new NopInstruction("A"));
	lSet->insert(new NopInstruction("B"));
	lSet->insert(new NopInstruction("C"));
	return lSet;
}

// A system with the LinGP package, whose instruction super set gets inNumberSets sets.
Beagle::System::Handle makeLinGPSystem(unsigned int inNumberSets = 1)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::LinGP::Package);
	Beagle::LinGP::InstructionSuperSet::Handle lSuperSet =
		Beagle::castHandleT<Beagle::LinGP::InstructionSuperSet>(lSystem->getComponent("LinGP-InstructionSuperSet"));
	for(unsigned int i = 0; i < inNumberSets; ++i) lSuperSet->insert(makeSet());
	return lSystem;
}

// The value of a register entry, to change it before the components are initialized.
template <class T>
T& entry(Beagle::Register& ioRegister, const std::string& inKey)
{
	Beagle::Object::Handle lEntry = ioRegister[inKey];
	REQUIRE(lEntry.getPointer() != nullptr);
	return Beagle::castObjectT<T&>(*lEntry);
}

// Registers the parameters of the system and of the operators, lets inSet change the
// register (the logger is silent), then initializes the system and the operators.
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

Beagle::LinGP::Context::Handle makeContext(Beagle::System& ioSystem)
{
	Beagle::LinGP::Context::Handle lContext = new Beagle::LinGP::Context;
	lContext->setSystemHandle(&ioSystem);
	return lContext;
}

std::string writeSystem(const Beagle::System& inSystem)
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	inSystem.write(lStreamer, false);
	return lOSS.str();
}

} // namespace

TEST_CASE("LinGP-1: the package installs one instruction super set named LinGP-InstructionSuperSet")
{
	Beagle::System lSystem;
	lSystem.addPackage(new Beagle::LinGP::Package);
	Beagle::Component::Handle lComponent = lSystem.haveComponent("LinGP-InstructionSuperSet");
	REQUIRE(lComponent.getPointer() != nullptr);
	CHECK(lComponent->getName() == "LinGP-InstructionSuperSet");
	CHECK(lSystem.haveComponent("Unnamed component").getPointer() == nullptr);
}

TEST_CASE("LinGP-1: the initialization and mutation operators find the instruction super set")
{
	Beagle::System::Handle          lSystem = makeLinGPSystem();
	Beagle::LinGP::InitializationOp lInitOp;
	Beagle::LinGP::MutationOp       lMutOp;
	initSystem(*lSystem, {&lInitOp, &lMutOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::Float>(ioRegister, "lingp.mut.instructpb").getWrappedValue() = 1.0f;
	});
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	Beagle::Individual             lIndividual;
	lInitOp.initIndividual(lIndividual, *lContext);
	REQUIRE(lIndividual.size() == 1);
	const Beagle::LinGP::Program& lProgram = Beagle::castObjectT<const Beagle::LinGP::Program&>(*lIndividual[0]);
	CHECK(lProgram.size() >= 2);
	CHECK(lProgram.size() <= 10);
	CHECK(lMutOp.mutate(lIndividual, *lContext));
}

TEST_CASE("LinGP-1: a written system with an instruction super set reads back")
{
	Beagle::System::Handle lSystem = makeLinGPSystem(2);
	initSystem(*lSystem, {});
	const std::string lText = writeSystem(*lSystem);
	CHECK(lText.find("<LinGP-InstructionSuperSet><InstructionSet><A/><B/><C/></InstructionSet><InstructionSet><A/><B/><C/></InstructionSet></LinGP-InstructionSuperSet>") != std::string::npos);

	Beagle::System::Handle lOther = makeLinGPSystem(2);
	initSystem(*lOther, {});
	std::istringstream    lISS(lText);
	Beagle::XML::Document lDocument(lISS, "test");
	CHECK_NOTHROW(lOther->read(lDocument.getFirstDataTag()));
	CHECK(writeSystem(*lOther) == lText);
}

TEST_CASE("LinGP-1: InstructionSuperSet::readWithSystem rejects another tag and more sets than it holds")
{
	Beagle::System::Handle                     lSystem = makeLinGPSystem(1);
	Beagle::LinGP::InstructionSuperSet::Handle lSuperSet =
		Beagle::castHandleT<Beagle::LinGP::InstructionSuperSet>(lSystem->getComponent("LinGP-InstructionSuperSet"));
	{
		std::istringstream    lISS("<InstructionSuperSet><InstructionSet/></InstructionSuperSet>");
		Beagle::XML::Document lDocument(lISS, "test");
		CHECK_THROWS_AS(lSuperSet->readWithSystem(lDocument.getFirstDataTag(), *lSystem), Beagle::IOException);
	}
	{
		std::istringstream    lISS("<LinGP-InstructionSuperSet><InstructionSet/><InstructionSet/></LinGP-InstructionSuperSet>");
		Beagle::XML::Document lDocument(lISS, "test");
		CHECK_THROWS_AS(lSuperSet->readWithSystem(lDocument.getFirstDataTag(), *lSystem), Beagle::IOException);
	}
}

TEST_CASE("LinGP-1: a written program reads back")
{
	Beagle::System::Handle          lSystem = makeLinGPSystem();
	Beagle::LinGP::InitializationOp lInitOp;
	initSystem(*lSystem, {&lInitOp});
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	Beagle::Individual             lIndividual;
	lInitOp.initIndividual(lIndividual, *lContext);
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	lIndividual[0]->write(lStreamer, false);

	Beagle::LinGP::Program lRead;
	std::istringstream     lISS(lOSS.str());
	Beagle::XML::Document  lDocument(lISS, "test");
	lContext->setGenotypeIndex(0);
	lRead.readWithContext(lDocument.getFirstDataTag(), *lContext);
	CHECK(lRead.isEqual(*lIndividual[0]));
}
