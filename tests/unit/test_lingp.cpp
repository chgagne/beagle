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
		entry<Beagle::Double>(ioRegister, "lingp.mut.instructpb").getWrappedValue() = 1.0;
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

namespace
{

std::string catchMessage(const std::function<void()>& inCall)
{
	try {
		inCall();
	} catch(Beagle::Exception& inException) {
		return inException.getMessage();
	}
	return "";
}

// The message of LinGP::InitializationOp::initIndividual with the given size parameters.
std::string initMessage(const std::vector<int>& inMin, const std::vector<int>& inMax, unsigned int inNumberSets = 2)
{
	Beagle::System::Handle          lSystem = makeLinGPSystem(inNumberSets);
	Beagle::LinGP::InitializationOp lInitOp;
	initSystem(*lSystem, {&lInitOp}, [&](Beagle::Register& ioRegister) {
		entry<Beagle::IntArray>(ioRegister, "lingp.init.minsize").assign(inMin.begin(), inMin.end());
		entry<Beagle::IntArray>(ioRegister, "lingp.init.maxsize").assign(inMax.begin(), inMax.end());
	});
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	Beagle::Individual             lIndividual;
	return catchMessage([&]() { lInitOp.initIndividual(lIndividual, *lContext); });
}

} // namespace

TEST_CASE("LinGP-1: LinGP::InitializationOp validates its size parameters in every build")
{
	CHECK(initMessage({2, 3}, {4, 5}) == "");
	CHECK(initMessage({5}, {2}) == "The parameter lingp.init.maxsize is invalid (value 1 below the minimum size).");
	CHECK(initMessage({2, 3}, {4}) == "The parameter lingp.init.maxsize is invalid (not as many values as lingp.init.minsize).");
	CHECK(initMessage({0}, {4}) == "The parameter lingp.init.minsize is invalid (value 1 not >0).");
	CHECK(initMessage({-2}, {4}) == "The parameter lingp.init.minsize is invalid (value 1 not >0).");
}

TEST_CASE("LinGP-1: LinGP::InitializationOp stops with a message when an instruction set is missing or empty")
{
	CHECK(initMessage({2, 3, 4}, {4, 5, 6}, 2).find("3 programs per individual, but the instruction super set has 2 instruction sets") != std::string::npos);

	Beagle::System::Handle                     lSystem = makeLinGPSystem(1);
	Beagle::LinGP::InstructionSuperSet::Handle lSuperSet =
		Beagle::castHandleT<Beagle::LinGP::InstructionSuperSet>(lSystem->getComponent("LinGP-InstructionSuperSet"));
	lSuperSet->insert(new Beagle::LinGP::InstructionSet);
	Beagle::LinGP::InitializationOp lInitOp;
	initSystem(*lSystem, {&lInitOp}, [&](Beagle::Register& ioRegister) {
		entry<Beagle::IntArray>(ioRegister, "lingp.init.minsize").assign(2, 2);
		entry<Beagle::IntArray>(ioRegister, "lingp.init.maxsize").assign(2, 4);
	});
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	Beagle::Individual             lIndividual;
	CHECK(catchMessage([&]() { lInitOp.initIndividual(lIndividual, *lContext); }).find("instruction set 2 is empty") != std::string::npos);
}

TEST_CASE("LinGP-1: LinGP::MutationOp stops with a message when an instruction set is missing or empty")
{
	Beagle::System::Handle          lSystem = makeLinGPSystem(1);
	Beagle::LinGP::InitializationOp lInitOp;
	Beagle::LinGP::MutationOp       lMutOp;
	initSystem(*lSystem, {&lInitOp, &lMutOp}, [](Beagle::Register& ioRegister) {
		entry<Beagle::Double>(ioRegister, "lingp.mut.instructpb").getWrappedValue() = 1.0;
	});
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	Beagle::Individual             lIndividual;
	lInitOp.initIndividual(lIndividual, *lContext);
	// A second program, with no instruction set for it.
	lIndividual.push_back(lIndividual[0]);
	CHECK(catchMessage([&]() { lMutOp.mutate(lIndividual, *lContext); }).find("2 programs per individual, but the instruction super set has 1 instruction sets") != std::string::npos);
	// An empty set for the second program.
	Beagle::LinGP::InstructionSuperSet::Handle lSuperSet =
		Beagle::castHandleT<Beagle::LinGP::InstructionSuperSet>(lSystem->getComponent("LinGP-InstructionSuperSet"));
	lSuperSet->insert(new Beagle::LinGP::InstructionSet);
	CHECK(catchMessage([&]() { lMutOp.mutate(lIndividual, *lContext); }).find("instruction set 2 is empty") != std::string::npos);
}

TEST_CASE("LinGP-1: LinGP::Program::readWithContext stops with a message when the program has no instruction set")
{
	Beagle::System::Handle         lSystem = makeLinGPSystem(1);
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	lContext->setGenotypeIndex(1);
	Beagle::LinGP::Program lProgram;
	std::istringstream     lISS("<Genotype type=\"LinGP-Program\"><A/></Genotype>");
	Beagle::XML::Document  lDocument(lISS, "test");
	CHECK(catchMessage([&]() { lProgram.readWithContext(lDocument.getFirstDataTag(), *lContext); }).find("no instruction set for program 2") != std::string::npos);
}

TEST_CASE("R2-gp: LinGP::MutationOp registers lingp.mut.instructpb as a Double")
{
	// It was a Float, the one LinGP probability not held in double (lingp.mut.indpb
	// and the other mutation probabilities are Double): 0.1 was written 0.100000001
	// and compared to a double roll as 0.100000001490116.
	Beagle::System::Handle    lSystem = makeLinGPSystem();
	Beagle::LinGP::MutationOp lMutOp;
	initSystem(*lSystem, {&lMutOp});
	Beagle::Object::Handle lEntry = lSystem->getRegister()["lingp.mut.instructpb"];
	REQUIRE(lEntry.getPointer() != nullptr);
	CHECK(dynamic_cast<Beagle::Double*>(lEntry.getPointer()) != nullptr);
	CHECK(lSystem->getRegister().getDescription("lingp.mut.instructpb").mType == "Double");
}

namespace
{

// What a ProbeInstruction saw in the context when it executed.
struct ProbeRecord
{
	const Beagle::LinGP::Program* mGenotype = nullptr;
	unsigned int                  mGenotypeIndex = 0;
	unsigned int                  mExecIndex = 0;
	unsigned int                  mProgramCount = 0;
};

// An instruction that records the context's genotype and indices, then executes
// the next instruction, or throws a RunTimeException if inThrow is true.
class ProbeInstruction : public Beagle::LinGP::Instruction
{
public:
	ProbeInstruction(std::string inName, ProbeRecord& outRecord, bool inThrow) :
		Beagle::LinGP::Instruction(inName),
		mRecord(outRecord),
		mThrow(inThrow)
	{ }
	virtual void execute(Beagle::LinGP::Context& ioContext)
	{
		mRecord.mGenotype = &ioContext.getGenotype();
		mRecord.mGenotypeIndex = ioContext.getGenotypeIndex();
		mRecord.mExecIndex = ioContext.getExecIndex();
		mRecord.mProgramCount = mRecord.mGenotype->getRefCounter();
		if(mThrow) throw Beagle_RunTimeExceptionM("probe");
		execNextInstruction(ioContext);
	}

private:
	ProbeRecord& mRecord;
	bool         mThrow;
};

// An individual of two programs; the second one runs a probe, then two no-ops,
// or a throwing probe.
Beagle::Individual::Handle makeProbedIndividual(ProbeRecord& outRecord, bool inThrow)
{
	Beagle::Individual::Handle     lIndividual = new Beagle::Individual;
	Beagle::LinGP::Program::Handle lFirst = new Beagle::LinGP::Program;
	lFirst->push_back(new NopInstruction("A"));
	Beagle::LinGP::Program::Handle lSecond = new Beagle::LinGP::Program;
	lSecond->push_back(new ProbeInstruction("P", outRecord, inThrow));
	lSecond->push_back(new NopInstruction("A"));
	lSecond->push_back(new NopInstruction("B"));
	lIndividual->push_back(lFirst);
	lIndividual->push_back(lSecond);
	return lIndividual;
}

} // namespace

TEST_CASE("W2-L2: LinGP::Program::interpret sets the context during the run and restores it after")
{
	Beagle::System::Handle         lSystem = makeLinGPSystem();
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	ProbeRecord                    lRecord;
	Beagle::Individual::Handle     lIndividual = makeProbedIndividual(lRecord, false);
	Beagle::LinGP::Program&        lProgram = Beagle::castObjectT<Beagle::LinGP::Program&>(*(*lIndividual)[1]);
	Beagle::LinGP::Program::Handle lOther = new Beagle::LinGP::Program;
	lContext->setIndividualHandle(lIndividual);
	lContext->setGenotypeHandle(lOther);
	lContext->setGenotypeIndex(7);
	lContext->setExecIndex(5);
	const unsigned int lProgramCount = lProgram.getRefCounter();
	const unsigned int lIndividualCount = lIndividual->getRefCounter();

	lProgram.interpret(*lContext);

	CHECK(lRecord.mGenotype == &lProgram);
	CHECK(lRecord.mGenotypeIndex == 1);
	CHECK(lRecord.mExecIndex == 0);
	CHECK(lRecord.mProgramCount == (lProgramCount + 1));
	CHECK(lContext->getGenotypeHandle().getPointer() == lOther.getPointer());
	CHECK(lContext->getGenotypeIndex() == 7);
	CHECK(lContext->getExecIndex() == 5);
	CHECK(lContext->getExecCount() == 3);
	CHECK(lOther->getRefCounter() == 2);
	CHECK(lProgram.getRefCounter() == lProgramCount);
	CHECK(lIndividual->getRefCounter() == lIndividualCount);
}

TEST_CASE("W2-L2: LinGP::Program::interpret restores the context when an instruction throws")
{
	// 4.0.0 left this program, its index and the execution index in the context.
	Beagle::System::Handle         lSystem = makeLinGPSystem();
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	ProbeRecord                    lRecord;
	Beagle::Individual::Handle     lIndividual = makeProbedIndividual(lRecord, true);
	Beagle::LinGP::Program&        lProgram = Beagle::castObjectT<Beagle::LinGP::Program&>(*(*lIndividual)[1]);
	Beagle::LinGP::Program::Handle lOther = new Beagle::LinGP::Program;
	lContext->setIndividualHandle(lIndividual);
	lContext->setGenotypeHandle(lOther);
	lContext->setGenotypeIndex(7);
	lContext->setExecIndex(5);
	const unsigned int lProgramCount = lProgram.getRefCounter();

	CHECK_THROWS_AS(lProgram.interpret(*lContext), Beagle::RunTimeException);

	CHECK(lRecord.mGenotype == &lProgram);
	CHECK(lContext->getGenotypeHandle().getPointer() == lOther.getPointer());
	CHECK(lContext->getGenotypeIndex() == 7);
	CHECK(lContext->getExecIndex() == 5);
	CHECK(lOther->getRefCounter() == 2);
	CHECK(lProgram.getRefCounter() == lProgramCount);
}

TEST_CASE("W2-L2: LinGP::Program::interpret refuses a program that is not in the context's individual")
{
	Beagle::System::Handle         lSystem = makeLinGPSystem();
	Beagle::LinGP::Context::Handle lContext = makeContext(*lSystem);
	ProbeRecord                    lRecord;
	lContext->setIndividualHandle(makeProbedIndividual(lRecord, false));
	Beagle::LinGP::Program::Handle lStranger = new Beagle::LinGP::Program;
	lStranger->push_back(new NopInstruction("A"));
	lContext->setGenotypeIndex(7);
	CHECK_THROWS_AS(lStranger->interpret(*lContext), Beagle::ObjectException);
	CHECK(lContext->getGenotypeIndex() == 7);
	CHECK(lStranger->getRefCounter() == 1);
}

// ==== Copies of a LinGP::Context own their memories (4.1.0 wave 3, review L1)

namespace
{

// A context holding one memory of three Double registers (0, 1, 2) with index 2;
// with inCellAlloc, the memory clones its registers when it is copied.
Beagle::LinGP::Context::Handle makeContextWithRegisters(bool inCellAlloc)
{
	Beagle::LinGP::Memory::Handle lRegisters = new Beagle::LinGP::Memory;
	for(unsigned int i = 0; i < 3; ++i) lRegisters->push_back(new Beagle::Double(double(i)));
	lRegisters->setIndex(2);
	if(inCellAlloc) lRegisters->setCellAllocator(new Beagle::Double::Alloc);
	Beagle::LinGP::Context::Handle lContext = new Beagle::LinGP::Context;
	lContext->getSharedMemories().push_back(lRegisters);
	lContext->setExecLimit(7);
	return lContext;
}

double registerValue(const Beagle::LinGP::Context& inContext, unsigned int inIndex)
{
	return Beagle::castObjectT<const Beagle::Double&>(*(*inContext.getSharedMemories()[0])[inIndex]).getWrappedValue();
}

void setRegister(Beagle::LinGP::Context& ioContext, unsigned int inIndex, double inValue)
{
	Beagle::castObjectT<Beagle::Double&>(*(*ioContext.getSharedMemories()[0])[inIndex]).getWrappedValue() = inValue;
}

}

TEST_CASE("A copied or cloned LinGP::Context owns its registers")
{
	// Under OpenMP each thread evaluates with a clone of the context, made by the
	// copy constructor. It copied the bag of memories handle by handle, so the
	// clones of a context whose registers existed wrote the same registers.
	Beagle::LinGP::Context::Handle lOriginal = makeContextWithRegisters(true);

	Beagle::LinGP::Context         lCopy(*lOriginal);
	Beagle::LinGP::Context::Alloc  lAlloc;
	Beagle::LinGP::Context::Handle lClone = Beagle::castHandleT<Beagle::LinGP::Context>(lAlloc.clone(*lOriginal));
	Beagle::LinGP::Context         lAssigned;
	lAssigned = *lOriginal;

	for(Beagle::LinGP::Context* lOther : {&lCopy, lClone.getPointer(), &lAssigned}) {
		REQUIRE(lOther->getSharedMemories().size() == 1);
		CHECK(lOther->getSharedMemories()[0] != lOriginal->getSharedMemories()[0]);
		CHECK(lOther->getSharedMemories()[0]->getIndex() == 2);
		CHECK(lOther->getSharedMemories()[0]->getCellAllocator() == lOriginal->getSharedMemories()[0]->getCellAllocator());
		CHECK(lOther->getExecLimit() == 7);
		for(unsigned int i = 0; i < 3; ++i) CHECK(registerValue(*lOther, i) == double(i));
	}
	setRegister(lCopy, 0, 10.0);
	setRegister(*lClone, 1, 11.0);
	setRegister(lAssigned, 2, 12.0);
	for(unsigned int i = 0; i < 3; ++i) CHECK(registerValue(*lOriginal, i) == double(i));
	CHECK(registerValue(lCopy, 0) == 10.0);
	CHECK(registerValue(*lClone, 0) == 0.0);
	CHECK(registerValue(lAssigned, 0) == 0.0);

	// Self-assignment keeps the memories.
	Beagle::LinGP::Context& lSelf = lAssigned;
	lAssigned = lSelf;
	CHECK(registerValue(lAssigned, 2) == 12.0);
}

TEST_CASE("A copied LinGP::Memory without a cell allocator shares its cells")
{
	// The library cannot clone an arbitrary Beagle::Object: without a cell
	// allocator the copy has its own vector and index, but the same cells.
	Beagle::LinGP::Context::Handle lOriginal = makeContextWithRegisters(false);
	Beagle::LinGP::Context         lCopy(*lOriginal);
	REQUIRE(lCopy.getSharedMemories().size() == 1);
	CHECK(lCopy.getSharedMemories()[0] != lOriginal->getSharedMemories()[0]);
	lCopy.getSharedMemories()[0]->push_back(new Beagle::Double(3.0));
	lCopy.getSharedMemories()[0]->setIndex(0);
	CHECK(lOriginal->getSharedMemories()[0]->size() == 3);
	CHECK(lOriginal->getSharedMemories()[0]->getIndex() == 2);
	setRegister(lCopy, 0, 10.0);
	CHECK(registerValue(*lOriginal, 0) == 10.0);
}
