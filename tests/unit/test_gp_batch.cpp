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

// Batch GP (4.1.0): the batch datum types, the batch primitives against their
// scalar versions lane by lane, chunking and padding, ADF and module trees on
// batches, the predefined batch primitives of the super set, and the execution
// limits, which apply per chunk. The batch path is equivalent to the scalar one,
// not bit-identical (ruling B2): values are compared with a tolerance.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"
#include "Beagle/STGP.hpp"

#include <cmath>
#include <functional>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace
{

typedef Beagle::GP::BatchDouble  B;
typedef Beagle::GP::BitBatchT<1> BB;  // 64 lanes, so that 100 cases make two chunks.

template <class T>
T& entry(Beagle::Register& ioRegister, const std::string& inKey)
{
	Beagle::Object::Handle lEntry = ioRegister[inKey];
	REQUIRE(lEntry.getPointer() != nullptr);
	return Beagle::castObjectT<T&>(*lEntry);
}

// An initialized system on a super set (silent logger).
Beagle::System::Handle makeSystem(Beagle::GP::PrimitiveSuperSet::Handle inSuperSet)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::GP::PackageBase(inSuperSet));
	lSystem->addPackage(new Beagle::STGP::PackageConstrained);
	lSystem->replaceComponentsByConcepts();
	lSystem->registerComponentParams();
	Beagle::Register& lRegister = lSystem->getRegister();
	entry<Beagle::UInt>(lRegister, "lg.console.level").getWrappedValue() = 0;
	entry<Beagle::String>(lRegister, "lg.file.name").getWrappedValue() = "";
	lSystem->initComponents();
	return lSystem;
}

Beagle::System::Handle makeSystem(const std::vector<Beagle::GP::PrimitiveSet::Handle>& inSets)
{
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	for(const Beagle::GP::PrimitiveSet::Handle& lSet : inSets) lSuperSet->insert(lSet);
	return makeSystem(lSuperSet);
}

Beagle::GP::Context::Handle makeContext(Beagle::System::Handle ioSystem, Beagle::GP::Individual::Handle inIndividual)
{
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		ioSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(ioSystem);
	lContext->setIndividualHandle(inIndividual);
	return lContext;
}

// A GP evaluation operator, only to call runChunks() and setValue().
class BatchTestOp : public Beagle::GP::EvaluationOp
{
public:
	BatchTestOp() :
		Beagle::GP::EvaluationOp("BatchTestOp")
	{ }
	using Beagle::GP::EvaluationOp::evaluate;
	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual&, Beagle::GP::Context&)
	{
		return new Beagle::EC::FitnessSimple(0.0);
	}
};

// A tree in prefix order: the name of each node and, for E, its value.
struct Token
{
	std::string mName;
	double      mValue;
};

// Draws a random expression of depth at most inDepth over the arithmetic primitives.
void drawExpression(std::mt19937& ioRandom, unsigned int inDepth, std::vector<Token>& ioTokens)
{
	static const char* const               lFunctions[] = {"ADD", "SUB", "MUL", "DIV", "SIN", "COS", "EXP", "LOG", "ABS", "IFTE"};
	static const unsigned                  lArity[] = {2, 2, 2, 2, 1, 1, 1, 1, 1, 4};
	std::uniform_real_distribution<double> lUniform(-1.0, 1.0);
	if((inDepth <= 1) || (std::uniform_int_distribution<int>(0, 3)(ioRandom) == 0)) {
		const int lTerminal = std::uniform_int_distribution<int>(0, 2)(ioRandom);
		if(lTerminal == 0)
			ioTokens.push_back({"X", 0.0});
		else if(lTerminal == 1)
			ioTokens.push_back({"Y", 0.0});
		else
			ioTokens.push_back({"E", lUniform(ioRandom)});
		return;
	}
	const int lFunction = std::uniform_int_distribution<int>(0, 9)(ioRandom);
	ioTokens.push_back({lFunctions[lFunction], 0.0});
	for(unsigned int i = 0; i < lArity[lFunction]; ++i) drawExpression(ioRandom, inDepth - 1, ioTokens);
}

// Builds the tree of a token list with the primitives of inSet (index 0); the
// constants are made by inMakeConstant.
Beagle::GP::Tree::Handle buildTree(const std::vector<Token>&                            inTokens,
                                   const Beagle::GP::PrimitiveSet&                      inSet,
                                   std::function<Beagle::GP::Primitive::Handle(double)> inMakeConstant)
{
	std::vector<Beagle::GP::Primitive::Handle> lPrimitives;
	for(const Token& lToken : inTokens) {
		if(lToken.mName == "E")
			lPrimitives.push_back(inMakeConstant(lToken.mValue));
		else
			lPrimitives.push_back(inSet.getPrimitiveByName(lToken.mName));
		REQUIRE(lPrimitives.back().getPointer() != nullptr);
	}
	// Subtree sizes, from the arities, right to left.
	std::vector<unsigned int> lSizes(inTokens.size());
	std::vector<unsigned int> lStack;
	for(std::size_t i = inTokens.size(); i-- > 0;) {
		unsigned int lSize = 1;
		for(unsigned int j = 0; j < lPrimitives[i]->getNumberArguments(); ++j) {
			lSize += lStack.back();
			lStack.pop_back();
		}
		lSizes[i] = lSize;
		lStack.push_back(lSize);
	}
	Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
	lTree->setPrimitiveSetIndex(0);
	for(std::size_t i = 0; i < inTokens.size(); ++i) lTree->push_back(Beagle::GP::Node(lPrimitives[i], lSizes[i]));
	return lTree;
}

Beagle::GP::PrimitiveSet::Handle makeScalarSet()
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::Add);
	lSet->insert(new Beagle::GP::Subtract);
	lSet->insert(new Beagle::GP::Multiply);
	lSet->insert(new Beagle::GP::Divide);
	lSet->insert(new Beagle::GP::Sin);
	lSet->insert(new Beagle::GP::Cos);
	lSet->insert(new Beagle::GP::Exp);
	lSet->insert(new Beagle::GP::Log);
	lSet->insert(new Beagle::GP::AbsT<Beagle::Double>("ABS"));
	lSet->insert(new Beagle::GP::IfThenElseT<Beagle::Double>("IFTE"));
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("X"));
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("Y"));
	lSet->insert(new Beagle::GP::EphemeralDouble);
	return lSet;
}

Beagle::GP::PrimitiveSet::Handle makeBatchSet()
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::AddT<B>);
	lSet->insert(new Beagle::GP::SubtractT<B>);
	lSet->insert(new Beagle::GP::MultiplyT<B>);
	lSet->insert(new Beagle::GP::DivideT<B>);
	lSet->insert(new Beagle::GP::SinT<B>);
	lSet->insert(new Beagle::GP::CosT<B>);
	lSet->insert(new Beagle::GP::ExpT<B>);
	lSet->insert(new Beagle::GP::LogT<B>);
	lSet->insert(new Beagle::GP::AbsT<B>("ABS"));
	lSet->insert(new Beagle::GP::IfThenElseT<B>("IFTE"));
	lSet->insert(new Beagle::GP::TokenT<B>("X"));
	lSet->insert(new Beagle::GP::TokenT<B>("Y"));
	lSet->insert(new Beagle::GP::EphemeralBatchT<B>);
	return lSet;
}

const Beagle::GP::PrimitiveSet& setOf(Beagle::System& ioSystem, unsigned int inIndex = 0)
{
	return *(*Beagle::castHandleT<Beagle::GP::PrimitiveSuperSet>(ioSystem.getComponent("GP-PrimitiveSuperSet")))[inIndex];
}

// Inputs that reach the guards: zero and near-zero denominators and logarithms,
// large exponents, plus random values.
void makeInputs(unsigned int inCount, std::vector<double>& outX, std::vector<double>& outY)
{
	const double                           lSpecial[] = {0.0, 0.0005, -0.0005, 0.001, -0.001, 1e-7, 85.0, -85.0, 79.9};
	std::mt19937                           lRandom(12345);
	std::uniform_real_distribution<double> lUniform(-2.0, 2.0);
	outX.clear();
	outY.clear();
	for(unsigned int i = 0; i < inCount; ++i) {
		outX.push_back((i < 9) ? lSpecial[i] : lUniform(lRandom));
		outY.push_back((i >= 9) && (i < 18) ? lSpecial[i - 9] : lUniform(lRandom));
	}
}

// Lane value equivalent to the scalar one: same class of value, and finite values
// within a relative tolerance (B2).
void checkEquivalent(double inBatch, double inScalar)
{
	if(std::isnan(inScalar)) {
		CHECK(std::isnan(inBatch));
	} else if(std::isinf(inScalar)) {
		CHECK(inBatch == inScalar);
	} else {
		CHECK(inBatch == doctest::Approx(inScalar).epsilon(1e-12));
	}
}

// Values of a scalar individual on every case.
std::vector<double> runScalar(Beagle::System::Handle ioSystem, Beagle::GP::Individual::Handle inIndividual,
                              const std::vector<double>& inX, const std::vector<double>& inY)
{
	BatchTestOp                 lOp;
	Beagle::GP::Context::Handle lContext = makeContext(ioSystem, inIndividual);
	std::vector<double>         lValues;
	for(std::size_t i = 0; i < inX.size(); ++i) {
		lOp.setValue("X", Beagle::Double(inX[i]), *lContext);
		lOp.setValue("Y", Beagle::Double(inY[i]), *lContext);
		Beagle::Double lResult;
		inIndividual->run(lResult, *lContext);
		lValues.push_back(lResult.getWrappedValue());
	}
	return lValues;
}

// Values of a batch individual on every case, through runChunks().
std::vector<double> runBatch(Beagle::System::Handle ioSystem, Beagle::GP::Individual::Handle inIndividual,
                             const Beagle::GP::BatchDataT<B>& inData)
{
	BatchTestOp                 lOp;
	Beagle::GP::Context::Handle lContext = makeContext(ioSystem, inIndividual);
	std::vector<double>         lValues;
	lOp.runChunks(*inIndividual, *lContext, inData, [&](const B& inResult, unsigned int inChunk, unsigned int inCount) {
		CHECK(inChunk * B::Width == lValues.size());
		for(unsigned int k = 0; k < inCount; ++k) lValues.push_back(inResult[k]);
	});
	return lValues;
}

} // namespace


TEST_CASE("Batch GP: BatchT value-initializes to zero and works lane by lane")
{
	const B lZero = B();
	for(unsigned int k = 0; k < B::Width; ++k) CHECK(lZero[k] == 0.0);
	B lA(2.0);
	B lB(0.5);
	lB[3] = -4.0;
	lA += lB;
	CHECK(lA[0] == 2.5);
	CHECK(lA[3] == -2.0);
	lA *= lB;
	CHECK(lA[3] == 8.0);
	lA -= lB;
	CHECK(lA[3] == 12.0);
	CHECK(Beagle::absolute(lB)[3] == 4.0);
	B lCopy(lA);
	CHECK(lCopy.isEqual(lA));
	lCopy[31] = 1.0;
	CHECK_FALSE(lCopy.isEqual(lA));

	const BB lFalse = BB();
	CHECK(lFalse.word(0) == 0);
	BB lBits(false);
	lBits.set(5, true);
	lBits.set(63, true);
	CHECK(lBits.get(5));
	CHECK(lBits.get(63));
	CHECK_FALSE(lBits.get(6));
	CHECK(lBits.word(0) == ((std::uint64_t(1) << 5) | (std::uint64_t(1) << 63)));
	CHECK(lBits.serialize().find("0000010") != std::string::npos);
}

TEST_CASE("Batch GP: BatchDataT cuts columns into chunks and pads the last one with the last case")
{
	std::vector<double> lValues;
	for(unsigned int i = 0; i < 45; ++i) lValues.push_back(double(i) + 0.5);
	Beagle::GP::BatchDataT<B> lData;
	CHECK(lData.getNumberChunks() == 0);
	const unsigned int lColumn = lData.addColumn(lValues, "X");
	CHECK(lColumn == 0);
	CHECK(lData.getNumberCases() == 45);
	CHECK(lData.getNumberChunks() == 2);
	CHECK(lData.getChunkSize(0) == 32);
	CHECK(lData.getChunkSize(1) == 13);
	CHECK(lData.getColumnName(0) == "X");
	CHECK(lData.getChunk(0, 0)[31] == 31.5);
	CHECK(lData.getChunk(0, 1)[0] == 32.5);
	CHECK(lData.getChunk(0, 1)[12] == 44.5);
	for(unsigned int k = 13; k < 32; ++k) CHECK(lData.getChunk(0, 1)[k] == 44.5);
	CHECK(lData.addColumn(lValues) == 1);
	CHECK(lData.getColumnName(1).empty());
	CHECK_THROWS_AS(lData.addColumn(std::vector<double>(44, 0.0)), Beagle::RunTimeException);
	CHECK_THROWS_AS(lData.addColumn(std::vector<double>()), Beagle::RunTimeException);

	// One full chunk: 32 cases.
	Beagle::GP::BatchDataT<B> lFull;
	lFull.addColumn(std::vector<double>(32, 1.0));
	CHECK(lFull.getNumberChunks() == 1);
	CHECK(lFull.getChunkSize(0) == 32);

	// Bits: 100 cases in 64-lane chunks, the last padded with the last case.
	std::vector<bool> lBits(100, false);
	lBits[99] = true;
	lBits[64] = true;
	Beagle::GP::BatchDataT<BB> lBitData;
	lBitData.addColumn(lBits, "A");
	CHECK(lBitData.getNumberChunks() == 2);
	CHECK(lBitData.getChunkSize(1) == 36);
	CHECK(lBitData.getChunk(0, 1).get(0));
	CHECK_FALSE(lBitData.getChunk(0, 1).get(1));
	for(unsigned int k = 35; k < 64; ++k) CHECK(lBitData.getChunk(0, 1).get(k));
}

TEST_CASE("Batch GP: the reductions skip the padding lanes")
{
	B lResult(1.0);
	B lTarget(3.0);
	lResult[5] = std::numeric_limits<double>::quiet_NaN();  // padding with any value
	CHECK(Beagle::GP::sumSquaredErrors(lResult, lTarget, 5) == 20.0);
	CHECK(std::isnan(Beagle::GP::sumSquaredErrors(lResult, lTarget, 6)));
	CHECK(Beagle::GP::sumSquaredErrors(lResult, lTarget, 0) == 0.0);

	Beagle::GP::BitBatchT<2> lA(true);
	Beagle::GP::BitBatchT<2> lB(true);
	lB.set(3, false);
	lB.set(70, false);
	lB.set(100, false);
	CHECK(Beagle::GP::countEqual(lA, lB, 128) == 125);
	CHECK(Beagle::GP::countEqual(lA, lB, 100) == 98);
	CHECK(Beagle::GP::countEqual(lA, lB, 64) == 63);
	CHECK(Beagle::GP::countEqual(lA, lB, 3) == 3);
	CHECK(Beagle::GP::countEqual(lA, lB, 0) == 0);
}

TEST_CASE("Batch GP: each arithmetic batch primitive equals its scalar version on every lane")
{
	// 300 random trees over ADD SUB MUL DIV SIN COS EXP LOG ABS IFTE X Y E, on
	// 45 cases (two chunks, the second padded) that reach the guards of DIV,
	// EXP and LOG; the sums of squared errors agree within the tolerance.
	Beagle::System::Handle lScalarSystem = makeSystem({makeScalarSet()});
	Beagle::System::Handle lBatchSystem = makeSystem({makeBatchSet()});
	std::vector<double>    lX;
	std::vector<double>    lY;
	makeInputs(45, lX, lY);
	Beagle::GP::BatchDataT<B> lData;
	lData.addColumn(lX, "X");
	lData.addColumn(lY, "Y");
	const unsigned int lTargets = lData.addColumn(lX);

	std::mt19937 lRandom(2026);
	unsigned int lExactLanes = 0;
	unsigned int lLanes = 0;
	for(unsigned int t = 0; t < 300; ++t) {
		std::vector<Token> lTokens;
		drawExpression(lRandom, 6, lTokens);
		Beagle::GP::Individual::Handle lScalar = new Beagle::GP::Individual;
		lScalar->push_back(buildTree(lTokens, setOf(*lScalarSystem), [](double inValue) {
			return Beagle::GP::Primitive::Handle(new Beagle::GP::EphemeralDouble(new Beagle::Double(inValue)));
		}));
		Beagle::GP::Individual::Handle lBatch = new Beagle::GP::Individual;
		lBatch->push_back(buildTree(lTokens, setOf(*lBatchSystem), [](double inValue) {
			return Beagle::GP::Primitive::Handle(new Beagle::GP::EphemeralBatchT<B>(new Beagle::Double(inValue)));
		}));
		const std::vector<double> lScalarValues = runScalar(lScalarSystem, lScalar, lX, lY);
		const std::vector<double> lBatchValues = runBatch(lBatchSystem, lBatch, lData);
		REQUIRE(lBatchValues.size() == lScalarValues.size());
		double lScalarSum = 0.0;
		for(std::size_t i = 0; i < lScalarValues.size(); ++i) {
			checkEquivalent(lBatchValues[i], lScalarValues[i]);
			if((lBatchValues[i] == lScalarValues[i]) || (std::isnan(lBatchValues[i]) && std::isnan(lScalarValues[i]))) ++lExactLanes;
			++lLanes;
			const double lError = lX[i] - lScalarValues[i];
			lScalarSum += lError * lError;
		}
		BatchTestOp                 lOp;
		Beagle::GP::Context::Handle lContext = makeContext(lBatchSystem, lBatch);
		double                      lBatchSum = 0.0;
		lOp.runChunks(*lBatch, *lContext, lData, [&](const B& inResult, unsigned int inChunk, unsigned int inCount) {
			lBatchSum += Beagle::GP::sumSquaredErrors(inResult, lData.getChunk(lTargets, inChunk), inCount);
		});
		checkEquivalent(lBatchSum, lScalarSum);
	}
	// Each lane runs the scalar operations: in practice they are equal.
	MESSAGE(lExactLanes << " of " << lLanes << " lanes bit-identical");
	CHECK(lLanes == 300 * 45);
}

TEST_CASE("Batch GP: the Boolean batch primitives equal their scalar versions on every lane")
{
	Beagle::GP::PrimitiveSet::Handle lScalarSet = new Beagle::GP::PrimitiveSet;
	lScalarSet->insert(new Beagle::GP::And);
	lScalarSet->insert(new Beagle::GP::Or);
	lScalarSet->insert(new Beagle::GP::Not);
	lScalarSet->insert(new Beagle::GP::Nand);
	lScalarSet->insert(new Beagle::GP::Nor);
	lScalarSet->insert(new Beagle::GP::Xor);
	lScalarSet->insert(new Beagle::GP::IfThenElseT<Beagle::Bool>("IFTEB"));
	lScalarSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("A"));
	lScalarSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("B"));
	lScalarSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("C"));
	Beagle::GP::PrimitiveSet::Handle lBatchSet = new Beagle::GP::PrimitiveSet;
	lBatchSet->insert(new Beagle::GP::AndBatchT<BB>);
	lBatchSet->insert(new Beagle::GP::OrBatchT<BB>);
	lBatchSet->insert(new Beagle::GP::NotBatchT<BB>);
	lBatchSet->insert(new Beagle::GP::NandBatchT<BB>);
	lBatchSet->insert(new Beagle::GP::NorBatchT<BB>);
	lBatchSet->insert(new Beagle::GP::XorBatchT<BB>);
	lBatchSet->insert(new Beagle::GP::IfThenElseT<BB>("IFTEB"));
	lBatchSet->insert(new Beagle::GP::TokenT<BB>("A"));
	lBatchSet->insert(new Beagle::GP::TokenT<BB>("B"));
	lBatchSet->insert(new Beagle::GP::TokenT<BB>("C"));
	Beagle::System::Handle lScalarSystem = makeSystem({lScalarSet});
	Beagle::System::Handle lBatchSystem = makeSystem({lBatchSet});

	// 100 random cases: two chunks of 64 lanes, the second with 36.
	std::mt19937      lRandom(7);
	std::vector<bool> lInputs[3];
	for(unsigned int j = 0; j < 3; ++j)
		for(unsigned int i = 0; i < 100; ++i) lInputs[j].push_back(std::uniform_int_distribution<int>(0, 1)(lRandom) == 1);
	Beagle::GP::BatchDataT<BB> lData;
	const char* const          lNames[3] = {"A", "B", "C"};
	for(unsigned int j = 0; j < 3; ++j) lData.addColumn(lInputs[j], lNames[j]);

	static const char* const                               lFunctions[] = {"AND", "OR", "NOT", "NAND", "NOR", "XOR", "IFTEB"};
	static const unsigned                                  lArity[] = {2, 2, 1, 2, 2, 2, 4};
	std::function<void(unsigned int, std::vector<Token>&)> lDraw = [&](unsigned int inDepth, std::vector<Token>& ioTokens) {
		if((inDepth <= 1) || (std::uniform_int_distribution<int>(0, 3)(lRandom) == 0)) {
			ioTokens.push_back({lNames[std::uniform_int_distribution<int>(0, 2)(lRandom)], 0.0});
			return;
		}
		const int lFunction = std::uniform_int_distribution<int>(0, 6)(lRandom);
		ioTokens.push_back({lFunctions[lFunction], 0.0});
		for(unsigned int i = 0; i < lArity[lFunction]; ++i) lDraw(inDepth - 1, ioTokens);
	};
	for(unsigned int t = 0; t < 200; ++t) {
		std::vector<Token> lTokens;
		lDraw(6, lTokens);
		Beagle::GP::Individual::Handle lScalar = new Beagle::GP::Individual;
		lScalar->push_back(buildTree(lTokens, setOf(*lScalarSystem), nullptr));
		Beagle::GP::Individual::Handle lBatch = new Beagle::GP::Individual;
		lBatch->push_back(buildTree(lTokens, setOf(*lBatchSystem), nullptr));

		BatchTestOp                 lOp;
		Beagle::GP::Context::Handle lScalarContext = makeContext(lScalarSystem, lScalar);
		std::vector<bool>           lExpected;
		for(unsigned int i = 0; i < 100; ++i) {
			for(unsigned int j = 0; j < 3; ++j) lOp.setValue(lNames[j], Beagle::Bool(lInputs[j][i]), *lScalarContext);
			Beagle::Bool lResult;
			lScalar->run(lResult, *lScalarContext);
			lExpected.push_back(lResult.getWrappedValue());
		}
		Beagle::GP::Context::Handle lBatchContext = makeContext(lBatchSystem, lBatch);
		unsigned int                lCases = 0;
		lOp.runChunks(*lBatch, *lBatchContext, lData, [&](const BB& inResult, unsigned int inChunk, unsigned int inCount) {
			for(unsigned int k = 0; k < inCount; ++k) CHECK(inResult.get(k) == lExpected[inChunk * 64 + k]);
			lCases += inCount;
		});
		CHECK(lCases == 100);
	}
}

TEST_CASE("Batch GP: ADF and module trees run on batches as on scalars")
{
	// Main tree ADD(ADF(X, MUL(X, Y)), Y), ADF tree SUB(MUL(ARG0, ARG1), ARG0)
	// with two arguments; and MUL(MODULE(X), Y) with module DIV(ARG0, Y).
	auto lMakeSets = [](bool inBatch) {
		Beagle::GP::PrimitiveSet::Handle lMain = inBatch ? makeBatchSet() : makeScalarSet();
		lMain->insert(new Beagle::GP::ADF);
		lMain->insert(new Beagle::GP::Module);
		if(inBatch)
			lMain->insert(new Beagle::GP::ArgumentT<B>);
		else
			lMain->insert(new Beagle::GP::ArgumentT<Beagle::Double>);
		Beagle::GP::PrimitiveSet::Handle lADF = inBatch ? makeBatchSet() : makeScalarSet();
		if(inBatch)
			lADF->insert(new Beagle::GP::ArgumentT<B>);
		else
			lADF->insert(new Beagle::GP::ArgumentT<Beagle::Double>);
		return std::vector<Beagle::GP::PrimitiveSet::Handle>{lMain, lADF};
	};
	std::vector<double> lX;
	std::vector<double> lY;
	makeInputs(45, lX, lY);
	Beagle::GP::BatchDataT<B> lData;
	lData.addColumn(lX, "X");
	lData.addColumn(lY, "Y");

	std::vector<double> lResults[2][2];  // [batch][adf or module]
	for(unsigned int lBatch = 0; lBatch < 2; ++lBatch) {
		Beagle::System::Handle          lSystem = makeSystem(lMakeSets(lBatch == 1));
		const Beagle::GP::PrimitiveSet& lMain = setOf(*lSystem, 0);
		const Beagle::GP::PrimitiveSet& lADFSet = setOf(*lSystem, 1);
		Beagle::GP::Argument::Handle    lArg = Beagle::castHandleT<Beagle::GP::Argument>(lADFSet.getPrimitiveByName("ARG"));
		Beagle::GP::Argument::Handle    lMainArg = Beagle::castHandleT<Beagle::GP::Argument>(lMain.getPrimitiveByName("ARG"));
		auto                            lNode = [&](const Beagle::GP::PrimitiveSet& inSet, const char* inName, unsigned int inSize) {
			return Beagle::GP::Node(inSet.getPrimitiveByName(inName), inSize);
		};

		Beagle::GP::Tree::Handle lTree0 = new Beagle::GP::Tree;
		lTree0->setPrimitiveSetIndex(0);
		for(const Beagle::GP::Node& lN : {lNode(lMain, "ADD", 7), Beagle::GP::Node(new Beagle::GP::ADF(1, 2), 5),
		                                  lNode(lMain, "X", 1), lNode(lMain, "MUL", 3), lNode(lMain, "X", 1),
		                                  lNode(lMain, "Y", 1), lNode(lMain, "Y", 1)})
			lTree0->push_back(lN);
		Beagle::GP::Tree::Handle lTree1 = new Beagle::GP::Tree;
		lTree1->setPrimitiveSetIndex(1);
		lTree1->setNumberArguments(2);
		for(const Beagle::GP::Node& lN : {lNode(lADFSet, "SUB", 5), lNode(lADFSet, "MUL", 3),
		                                  Beagle::GP::Node(lArg->generateArgument(0), 1),
		                                  Beagle::GP::Node(lArg->generateArgument(1), 1),
		                                  Beagle::GP::Node(lArg->generateArgument(0), 1)})
			lTree1->push_back(lN);
		Beagle::GP::Individual::Handle lADFIndividual = new Beagle::GP::Individual;
		lADFIndividual->push_back(lTree0);
		lADFIndividual->push_back(lTree1);

		Beagle::GP::ModuleVectorComponent::Handle lModules =
			Beagle::castHandleT<Beagle::GP::ModuleVectorComponent>(lSystem->getComponent("GP-ModuleVector"));
		REQUIRE(lModules.getPointer() != nullptr);
		Beagle::GP::Tree::Handle lModuleTree = new Beagle::GP::Tree;
		lModuleTree->setPrimitiveSetIndex(0);
		lModuleTree->setNumberArguments(1);
		lModuleTree->push_back(lNode(lMain, "DIV", 3));
		lModuleTree->push_back(Beagle::GP::Node(lMainArg->generateArgument(0), 1));
		lModuleTree->push_back(lNode(lMain, "Y", 1));
		lModules->add(lModuleTree);
		Beagle::GP::Tree::Handle lModuleCaller = new Beagle::GP::Tree;
		lModuleCaller->setPrimitiveSetIndex(0);
		for(const Beagle::GP::Node& lN : {lNode(lMain, "MUL", 4), Beagle::GP::Node(new Beagle::GP::Module(0, 1), 2),
		                                  lNode(lMain, "X", 1), lNode(lMain, "Y", 1)})
			lModuleCaller->push_back(lN);
		Beagle::GP::Individual::Handle lModuleIndividual = new Beagle::GP::Individual;
		lModuleIndividual->push_back(lModuleCaller);

		if(lBatch == 1) {
			lResults[1][0] = runBatch(lSystem, lADFIndividual, lData);
			lResults[1][1] = runBatch(lSystem, lModuleIndividual, lData);
		} else {
			lResults[0][0] = runScalar(lSystem, lADFIndividual, lX, lY);
			lResults[0][1] = runScalar(lSystem, lModuleIndividual, lX, lY);
		}
	}
	for(unsigned int lKind = 0; lKind < 2; ++lKind) {
		REQUIRE(lResults[1][lKind].size() == 45);
		REQUIRE(lResults[0][lKind].size() == 45);
		for(unsigned int i = 0; i < 45; ++i) checkEquivalent(lResults[1][lKind][i], lResults[0][lKind][i]);
	}
	// The ADF computes ADD(SUB(MUL(x, x*y), x), y).
	for(unsigned int i = 0; i < 45; ++i) checkEquivalent(lResults[1][0][i], lX[i] * (lX[i] * lY[i]) - lX[i] + lY[i]);
}

TEST_CASE("Batch GP: addBatchPrimitives puts batch primitives, ARG included, under the predefined names")
{
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSuperSet->addBatchPrimitives<B>();
	lSuperSet->addBatchPrimitives<BB>();
	Beagle::System::Handle      lSystem = makeSystem(lSuperSet);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, new Beagle::GP::Individual);
	for(const char* lName : {"ADD", "SUB", "MUL", "DIV", "ABS", "SIN", "COS", "EXP", "LOG", "IFTE", "E", "ARG"}) {
		Beagle::GP::Primitive::Handle lPrimitive = lSuperSet->getPrimitiveByName(lName);
		REQUIRE(lPrimitive.getPointer() != nullptr);
		CHECK(lPrimitive->getReturnType(*lContext) == &typeid(B));
	}
	for(const char* lName : {"AND", "OR", "NOT", "NAND", "NOR", "XOR", "IFTEB", "ARGB"}) {
		Beagle::GP::Primitive::Handle lPrimitive = lSuperSet->getPrimitiveByName(lName);
		REQUIRE(lPrimitive.getPointer() != nullptr);
		CHECK(lPrimitive->getReturnType(*lContext) == &typeid(BB));
	}
	// Int primitives are left alone.
	CHECK(lSuperSet->getPrimitiveByName("ARGI")->getReturnType(*lContext) == &typeid(Beagle::Int));
	// The batch ephemeral is a Double ephemeral: the Double ephemeral mutation finds it.
	CHECK(dynamic_cast<Beagle::GP::EphemeralT<Beagle::Double>*>(lSuperSet->getPrimitiveByName("E").getPointer()) != nullptr);
}

TEST_CASE("Batch GP: EphemeralBatchT draws and writes as EphemeralDouble and broadcasts its value")
{
	Beagle::System::Handle         lSystem = makeSystem({makeBatchSet()});
	Beagle::GP::Context::Handle    lContext = makeContext(lSystem, new Beagle::GP::Individual);
	Beagle::GP::EphemeralDouble    lScalarGenerator;
	Beagle::GP::EphemeralBatchT<B> lBatchGenerator;
	lSystem->getRandomizer().seed(17);
	Beagle::GP::Primitive::Handle lScalar = lScalarGenerator.giveReference(0, *lContext);
	lSystem->getRandomizer().seed(17);
	Beagle::GP::Primitive::Handle lBatch = lBatchGenerator.giveReference(0, *lContext);
	REQUIRE(dynamic_cast<Beagle::GP::EphemeralBatchT<B>*>(lBatch.getPointer()) != nullptr);
	Beagle::Double lScalarValue;
	Beagle::Double lBatchValue;
	lScalar->getValue(lScalarValue);
	lBatch->getValue(lBatchValue);
	CHECK(lBatchValue.getWrappedValue() == lScalarValue.getWrappedValue());
	std::ostringstream    lScalarXML;
	std::ostringstream    lBatchXML;
	Beagle::XML::Streamer lScalarStreamer(lScalarXML);
	Beagle::XML::Streamer lBatchStreamer(lBatchXML);
	lScalar->write(lScalarStreamer, false);
	lBatch->write(lBatchStreamer, false);
	CHECK(lScalarXML.str() == lBatchXML.str());
	CHECK(lBatch->getReturnType(*lContext) == &typeid(B));
	B lResult;
	lBatch->execute(lResult, *lContext);
	for(unsigned int k = 0; k < B::Width; ++k) CHECK(lResult[k] == lScalarValue.getWrappedValue());
	// A generator has no value to broadcast.
	CHECK_THROWS_AS(lBatchGenerator.execute(lResult, *lContext), Beagle::InternalException);
}

TEST_CASE("Batch GP: the execution limits apply to each chunk run, and IFTE counts both branches")
{
	Beagle::System::Handle          lSystem = makeSystem({makeBatchSet()});
	const Beagle::GP::PrimitiveSet& lSet = setOf(*lSystem);
	std::vector<double>             lX;
	std::vector<double>             lY;
	makeInputs(45, lX, lY);
	Beagle::GP::BatchDataT<B> lData;
	lData.addColumn(lX, "X");
	lData.addColumn(lY, "Y");
	BatchTestOp lOp;

	// ADD(X, Y): 3 nodes per run, 2 chunks.
	Beagle::GP::Individual::Handle lAdd = new Beagle::GP::Individual;
	Beagle::GP::Tree::Handle       lAddTree = new Beagle::GP::Tree;
	lAddTree->push_back(Beagle::GP::Node(lSet.getPrimitiveByName("ADD"), 3));
	lAddTree->push_back(Beagle::GP::Node(lSet.getPrimitiveByName("X"), 1));
	lAddTree->push_back(Beagle::GP::Node(lSet.getPrimitiveByName("Y"), 1));
	lAdd->push_back(lAddTree);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lAdd);
	unsigned int                lRuns = 0;
	lContext->setAllowedNodesExecution(3);
	CHECK_NOTHROW(lOp.runChunks(*lAdd, *lContext, lData, [&](const B&, unsigned int, unsigned int) { ++lRuns; }));
	CHECK(lRuns == 2);
	CHECK(lContext->getNodesExecutionCount() == 3);
	lContext->setAllowedNodesExecution(2);
	CHECK_THROWS_AS(lOp.runChunks(*lAdd, *lContext, lData, [&](const B&, unsigned int, unsigned int) { }),
	                Beagle::GP::MaxNodesExecutionException);

	// IFTE(X, Y, X, Y): a scalar run executes 4 nodes, a batch run all 5.
	Beagle::GP::Individual::Handle lIf = new Beagle::GP::Individual;
	Beagle::GP::Tree::Handle       lIfTree = new Beagle::GP::Tree;
	lIfTree->push_back(Beagle::GP::Node(lSet.getPrimitiveByName("IFTE"), 5));
	for(const char* lName : {"X", "Y", "X", "Y"}) lIfTree->push_back(Beagle::GP::Node(lSet.getPrimitiveByName(lName), 1));
	lIf->push_back(lIfTree);
	Beagle::GP::Context::Handle lIfContext = makeContext(lSystem, lIf);
	lIfContext->setAllowedNodesExecution(5);
	std::vector<double> lValues;
	CHECK_NOTHROW(lOp.runChunks(*lIf, *lIfContext, lData, [&](const B& inResult, unsigned int, unsigned int inCount) {
		for(unsigned int k = 0; k < inCount; ++k) lValues.push_back(inResult[k]);
	}));
	CHECK(lIfContext->getNodesExecutionCount() == 5);
	REQUIRE(lValues.size() == 45);
	for(unsigned int i = 0; i < 45; ++i) CHECK(lValues[i] == ((lX[i] < lY[i]) ? lX[i] : lY[i]));
	lIfContext->setAllowedNodesExecution(4);
	CHECK_THROWS_AS(lOp.runChunks(*lIf, *lIfContext, lData, [&](const B&, unsigned int, unsigned int) { }),
	                Beagle::GP::MaxNodesExecutionException);
}

namespace
{

// A batch primitive that declares no type, like a user primitive for plain GP.
class UntypedBatchNeg : public Beagle::GP::Primitive
{
public:
	UntypedBatchNeg() :
		Beagle::GP::Primitive(1, "NEG")
	{ }
	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext)
	{
		B& lResult = Beagle::castObjectT<B&>(outDatum);
		get1stArgument(lResult, ioContext);
		for(unsigned int k = 0; k < B::Width; ++k) lResult[k] = -lResult[k];
	}
};

// The super set of a configuration file naming ADD, X and ARG, read into inSystem.
void readConfSets(Beagle::System& ioSystem)
{
	std::istringstream    lISS("<GP-PrimitiveSuperSet><GP-PrimitiveSet>"
	                           "<GP-Primitive name=\"ADD\" bias=\"1\"/><GP-Primitive name=\"X\" bias=\"1\"/>"
	                           "<GP-Primitive name=\"ARG\" bias=\"1\"/></GP-PrimitiveSet></GP-PrimitiveSuperSet>");
	Beagle::XML::Document lDocument;
	lDocument.parse(lISS, "test");
	Beagle::castObjectT<Beagle::GP::PrimitiveSuperSet&>(*ioSystem.getComponent("GP-PrimitiveSuperSet"))
		.readWithSystem(lDocument.getFirstDataTag(), ioSystem);
}

} // namespace

TEST_CASE("Batch GP: runChunks refuses scalar primitives in the primitive sets")
{
#ifdef BEAGLE_HAVE_RTTI
	std::vector<double> lX;
	std::vector<double> lY;
	makeInputs(45, lX, lY);
	Beagle::GP::BatchDataT<B> lData;
	lData.addColumn(lX, "X");

	// Plain GP with a scalar ADD over a batch token: refused before any run.
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::Add);
	lSet->insert(new Beagle::GP::TokenT<B>("X"));
	Beagle::System::Handle         lSystem = makeSystem({lSet});
	Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
	Beagle::GP::Tree::Handle       lTree = new Beagle::GP::Tree;
	lTree->push_back(Beagle::GP::Node(setOf(*lSystem).getPrimitiveByName("ADD"), 3));
	lTree->push_back(Beagle::GP::Node(setOf(*lSystem).getPrimitiveByName("X"), 1));
	lTree->push_back(Beagle::GP::Node(setOf(*lSystem).getPrimitiveByName("X"), 1));
	lIndividual->push_back(lTree);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem, lIndividual);
	BatchTestOp                 lOp;
	unsigned int                lRuns = 0;
	try {
		lOp.runChunks(*lIndividual, *lContext, lData, [&](const B&, unsigned int, unsigned int) { ++lRuns; });
		FAIL("runChunks accepted a scalar ADD");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(std::string(inException.what()).find("The primitive 'ADD' of the 1st primitive set") != std::string::npos);
	}
	CHECK(lRuns == 0);

	// A set read from a configuration file without addBatchPrimitives(): the
	// predefined Double ADD and ARG are refused.
	Beagle::GP::PrimitiveSuperSet::Handle lPlain = new Beagle::GP::PrimitiveSuperSet;
	lPlain->insert(makeBatchSet());
	Beagle::System::Handle lPlainSystem = makeSystem(lPlain);
	readConfSets(*lPlainSystem);
	CHECK_THROWS_AS(lPlain->checkBatchPrimitives<B>(*makeContext(lPlainSystem, lIndividual)), Beagle::RunTimeException);

	// With addBatchPrimitives(), the same file gives batch primitives, ARG included.
	Beagle::GP::PrimitiveSuperSet::Handle lBatch = new Beagle::GP::PrimitiveSuperSet;
	lBatch->addBatchPrimitives<B>();
	lBatch->insert(makeBatchSet());
	Beagle::System::Handle lBatchSystem = makeSystem(lBatch);
	readConfSets(*lBatchSystem);
	CHECK_NOTHROW(lBatch->checkBatchPrimitives<B>(*makeContext(lBatchSystem, lIndividual)));
	CHECK(setOf(*lBatchSystem).getPrimitiveByName("ARG")->getReturnType(*makeContext(lBatchSystem, lIndividual)) == &typeid(B));

	// A primitive that declares no type cannot be checked and passes; the run works.
	Beagle::GP::PrimitiveSet::Handle lUntypedSet = makeBatchSet();
	lUntypedSet->insert(new UntypedBatchNeg);
	Beagle::System::Handle         lUntypedSystem = makeSystem({lUntypedSet});
	Beagle::GP::Individual::Handle lNeg = new Beagle::GP::Individual;
	Beagle::GP::Tree::Handle       lNegTree = new Beagle::GP::Tree;
	lNegTree->push_back(Beagle::GP::Node(setOf(*lUntypedSystem).getPrimitiveByName("NEG"), 2));
	lNegTree->push_back(Beagle::GP::Node(setOf(*lUntypedSystem).getPrimitiveByName("X"), 1));
	lNeg->push_back(lNegTree);
	Beagle::GP::Context::Handle lNegContext = makeContext(lUntypedSystem, lNeg);
	std::vector<double>         lValues;
	CHECK_NOTHROW(lOp.runChunks(*lNeg, *lNegContext, lData, [&](const B& inResult, unsigned int, unsigned int inCount) {
		for(unsigned int k = 0; k < inCount; ++k) lValues.push_back(inResult[k]);
	}));
	REQUIRE(lValues.size() == 45);
	for(unsigned int i = 0; i < 45; ++i) CHECK(lValues[i] == -lX[i]);
#endif // BEAGLE_HAVE_RTTI
}
