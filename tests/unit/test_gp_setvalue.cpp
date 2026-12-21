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

// GP::EvaluationOp::setValue (4.1.0 Wave 1, GP1): during an evaluation the
// primitives are found through a table of the GP context, built anew for each
// individual. These tests pin the 4.0.0 behaviour that the table must keep:
// the exception for an unknown name, every primitive set reached, primitive
// sets replaced after initialization (as a milestone restart does), and
// per-thread token values under OpenMP.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

#include <functional>
#include <sstream>
#include <string>
#include <vector>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif

namespace
{

const char* const gUnknownMessage =
	"The primitive named 'Z' was not found in any of the primitive sets. Maybe the primitive was not "
	"properly inserted or the name is mispelled.";

Beagle::XML::ConstIterator parseText(Beagle::XML::Document& ioDocument, const std::string& inText)
{
	std::istringstream lISS(inText);
	ioDocument.parse(lISS, "test");
	return ioDocument.getFirstDataTag();
}

template <class T>
T& entry(Beagle::Register& ioRegister, const std::string& inKey)
{
	Beagle::Object::Handle lEntry = ioRegister[inKey];
	REQUIRE(lEntry.getPointer() != nullptr);
	return Beagle::castObjectT<T&>(*lEntry);
}

// A set with ADD and the variables X and Y.
Beagle::GP::PrimitiveSet::Handle makeSet()
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::Add);
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0)));
	lSet->insert(new Beagle::GP::TokenT<Beagle::Double>("Y", Beagle::Double(0.0)));
	return lSet;
}

// An initialized system with the GP package on the given sets (silent logger).
Beagle::System::Handle makeSystem(const std::vector<Beagle::GP::PrimitiveSet::Handle>& inSets)
{
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	for(const Beagle::GP::PrimitiveSet::Handle& lSet : inSets) lSuperSet->insert(lSet);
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

Beagle::GP::PrimitiveSuperSet& superSet(Beagle::System& ioSystem)
{
	return Beagle::castObjectT<Beagle::GP::PrimitiveSuperSet&>(*ioSystem.getComponent("GP-PrimitiveSuperSet"));
}

Beagle::GP::Context::Handle makeContext(Beagle::System::Handle ioSystem)
{
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		ioSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(ioSystem);
	return lContext;
}

double tokenValue(Beagle::GP::Primitive& ioPrimitive)
{
	Beagle::Double lValue;
	ioPrimitive.getValue(lValue);
	return lValue.getWrappedValue();
}

// A GP evaluation operator that runs a test function as its evaluate().
class FunctionEvalOp : public Beagle::GP::EvaluationOp
{
public:
	typedef std::function<void(FunctionEvalOp&, Beagle::GP::Context&)> Function;

	explicit FunctionEvalOp(Function inFunction) :
		Beagle::GP::EvaluationOp("FunctionEvalOp"),
		mFunction(inFunction)
	{ }

	using Beagle::GP::EvaluationOp::evaluate;
	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual&, Beagle::GP::Context& ioContext)
	{
		mFunction(*this, ioContext);
		return new Beagle::EC::FitnessSimple(0.0);
	}

private:
	Function mFunction;
};

// Runs inFunction as the evaluate() of a GP evaluation operator, through the
// generic evaluate(Beagle::Individual&, Beagle::Context&) that the evaluation
// loop and the breeder call.
void runEvaluation(Beagle::GP::Context& ioContext, FunctionEvalOp::Function inFunction)
{
	FunctionEvalOp         lOp(inFunction);
	Beagle::GP::Individual lIndividual;
	Beagle::EvaluationOp&  lBase = lOp;
	lBase.evaluate(lIndividual, ioContext);
}

std::string setValueError(Beagle::GP::EvaluationOp& inOp, const std::string& inName, Beagle::GP::Context& ioContext)
{
	try {
		inOp.setValue(inName, Beagle::Double(1.0), ioContext);
	} catch(Beagle::RunTimeException& inException) {
		return inException.getMessage();
	}
	return "";
}

} // namespace

TEST_CASE("GP::EvaluationOp::setValue of an unknown name throws the 4.0.0 message, in and out of an evaluation")
{
	Beagle::System::Handle      lSystem = makeSystem({makeSet()});
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	std::string                 lInside, lInsideAgain;
	runEvaluation(*lContext, [&](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		ioOp.setValue("X", Beagle::Double(2.0), ioContext);
		lInside = setValueError(ioOp, "Z", ioContext);
		// A second miss, after the table has seen the name.
		lInsideAgain = setValueError(ioOp, "Z", ioContext);
	});
	CHECK(lInside == gUnknownMessage);
	CHECK(lInsideAgain == gUnknownMessage);
	FunctionEvalOp lOp([](FunctionEvalOp&, Beagle::GP::Context&) { });
	CHECK(setValueError(lOp, "Z", *lContext) == gUnknownMessage);
}

TEST_CASE("GP::EvaluationOp::setValue sets the primitives of that name in every primitive set")
{
	Beagle::GP::PrimitiveSet::Handle lMain = makeSet();
	Beagle::GP::PrimitiveSet::Handle lADF = makeSet();
	Beagle::System::Handle           lSystem = makeSystem({lMain, lADF});
	Beagle::GP::Context::Handle      lContext = makeContext(lSystem);
	for(int lRound = 0; lRound < 2; ++lRound) {
		const double lValue = 3.0 + lRound;
		runEvaluation(*lContext, [&](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
			ioOp.setValue("Y", Beagle::Double(lValue - 10.0), ioContext);
			ioOp.setValue("X", Beagle::Double(lValue), ioContext);
		});
		CHECK(tokenValue(*lMain->getPrimitiveByName("X")) == lValue);
		CHECK(tokenValue(*lADF->getPrimitiveByName("X")) == lValue);
		CHECK(tokenValue(*lMain->getPrimitiveByName("Y")) == lValue - 10.0);
		CHECK(tokenValue(*lADF->getPrimitiveByName("Y")) == lValue - 10.0);
	}
	// Outside an evaluation too.
	FunctionEvalOp lOp([](FunctionEvalOp&, Beagle::GP::Context&) { });
	lOp.setValue("X", Beagle::Double(9.0), *lContext);
	CHECK(tokenValue(*lMain->getPrimitiveByName("X")) == 9.0);
	CHECK(tokenValue(*lADF->getPrimitiveByName("X")) == 9.0);
}

TEST_CASE("GP::EvaluationOp::setValue reaches the primitive sets read after initialization, not the replaced ones")
{
	Beagle::System::Handle        lSystem = makeSystem({makeSet()});
	Beagle::GP::Context::Handle   lContext = makeContext(lSystem);
	Beagle::GP::Primitive::Handle lOldX = superSet(*lSystem)[0]->getPrimitiveByName("X");
	runEvaluation(*lContext, [](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		ioOp.setValue("X", Beagle::Double(1.0), ioContext);
	});
	CHECK(tokenValue(*lOldX) == 1.0);

	// A new X object in the super set's primitive map: the set read below holds
	// it instead of the old one, as when a milestone is read into new sets.
	Beagle::GP::Primitive::Handle lNewX = new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0));
	superSet(*lSystem).getPrimitiveMap()["X"] = lNewX;
	Beagle::XML::Document lDocument;
	superSet(*lSystem).readWithSystem(
		parseText(lDocument,
		          "<GP-PrimitiveSuperSet><GP-PrimitiveSet><GP-Primitive name=\"ADD\"/><GP-Primitive name=\"X\"/>"
		          "</GP-PrimitiveSet></GP-PrimitiveSuperSet>"),
		*lSystem);
	REQUIRE(superSet(*lSystem)[0]->getPrimitiveByName("X") == lNewX);
	runEvaluation(*lContext, [](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		ioOp.setValue("X", Beagle::Double(2.0), ioContext);
	});
	CHECK(tokenValue(*lNewX) == 2.0);
	CHECK(tokenValue(*lOldX) == 1.0);

	// A set read without Y: Y is unknown from then on.
	std::string lMessage;
	runEvaluation(*lContext, [&](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		ioOp.setValue("X", Beagle::Double(3.0), ioContext);
		try {
			ioOp.setValue("Y", Beagle::Double(3.0), ioContext);
		} catch(Beagle::RunTimeException& inException) {
			lMessage = inException.getMessage();
		}
	});
	CHECK(tokenValue(*lNewX) == 3.0);
	CHECK(lMessage.find("The primitive named 'Y' was not found") == 0);
}

TEST_CASE("GP::EvaluationOp::setValue after an evaluation that threw reaches the current primitive sets")
{
	Beagle::System::Handle      lSystem = makeSystem({makeSet()});
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	CHECK_THROWS_AS(runEvaluation(*lContext,
	                              [](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
									  ioOp.setValue("X", Beagle::Double(1.0), ioContext);
									  throw Beagle_RunTimeExceptionM("evaluation failed on purpose");
								  }),
	                Beagle::RunTimeException);
	Beagle::GP::Primitive::Handle lNewX = new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0));
	superSet(*lSystem).getPrimitiveMap()["X"] = lNewX;
	Beagle::XML::Document lDocument;
	superSet(*lSystem).readWithSystem(
		parseText(lDocument, "<GP-PrimitiveSuperSet><GP-PrimitiveSet><GP-Primitive name=\"X\"/></GP-PrimitiveSet></GP-PrimitiveSuperSet>"),
		*lSystem);
	runEvaluation(*lContext, [](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		ioOp.setValue("X", Beagle::Double(4.0), ioContext);
	});
	CHECK(tokenValue(*lNewX) == 4.0);
	// Outside an evaluation as well.
	FunctionEvalOp lOp([](FunctionEvalOp&, Beagle::GP::Context&) { });
	lOp.setValue("X", Beagle::Double(5.0), *lContext);
	CHECK(tokenValue(*lNewX) == 5.0);
}

#ifdef BEAGLE_HAVE_OPENMP
TEST_CASE("GP::EvaluationOp::setValue under OpenMP: each thread sees its own token values")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeSet();
	Beagle::System::Handle           lSystem = makeSystem({lSet});
	superSet(*lSystem).setNumberOfThreads(2);
	Beagle::GP::Context::Handle   lBase = makeContext(lSystem);
	Beagle::GP::Primitive::Handle lX = lSet->getPrimitiveByName("X");
	FunctionEvalOp                lOp([&](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		const double lOffset = 1000.0 * omp_get_thread_num();
		unsigned int lWrong = 0;
		for(unsigned int i = 0; i < 2000; ++i) {
			ioOp.setValue("X", Beagle::Double(lOffset + i), ioContext);
			if(tokenValue(*lX) != lOffset + i) ++lWrong;
		}
		ioContext.setGenotypeIndex(lWrong);
	});
	std::vector<unsigned int>     lWrong(2, 1);
	std::vector<int>              lThreads(2, -1);
#pragma omp parallel num_threads(2)
	{
		const int lThread = omp_get_thread_num();
		// A context per thread, cloned from the base one as the evaluation loop does.
		Beagle::GP::Context    lContext(*lBase);
		Beagle::GP::Individual lIndividual;
		for(int lRound = 0; lRound < 5; ++lRound) {
			Beagle::EvaluationOp& lBaseOp = lOp;
			lBaseOp.evaluate(lIndividual, lContext);
		}
		lWrong[lThread] = lContext.getGenotypeIndex();
		lThreads[lThread] = lThread;
	}
	REQUIRE(lThreads[1] == 1);
	CHECK(lWrong[0] == 0);
	CHECK(lWrong[1] == 0);
}
#endif // BEAGLE_HAVE_OPENMP

TEST_CASE("GP::EvaluationOp::bindInput: a bound slot sets every primitive set, in and out of an evaluation")
{
	Beagle::GP::PrimitiveSet::Handle lMain = makeSet();
	Beagle::GP::PrimitiveSet::Handle lADF = makeSet();
	Beagle::System::Handle           lSystem = makeSystem({lMain, lADF});
	Beagle::GP::Context::Handle      lContext = makeContext(lSystem);
	std::string                      lMessage;
	runEvaluation(*lContext, [&](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		const Beagle::GP::InputSlot lX = ioOp.bindInput("X", ioContext);
		CHECK(lX.getPrimitives().size() == 2);
		for(int i = 0; i < 3; ++i) ioOp.setValue(lX, Beagle::Double(7.0 + i), ioContext);
		try {
			ioOp.bindInput("Z", ioContext);
		} catch(Beagle::RunTimeException& inException) {
			lMessage = inException.getMessage();
		}
	});
	CHECK(tokenValue(*lMain->getPrimitiveByName("X")) == 9.0);
	CHECK(tokenValue(*lADF->getPrimitiveByName("X")) == 9.0);
	CHECK(lMessage == gUnknownMessage);
	FunctionEvalOp              lOp([](FunctionEvalOp&, Beagle::GP::Context&) { });
	const Beagle::GP::InputSlot lY = lOp.bindInput("Y", *lContext);
	lOp.setValue(lY, Beagle::Double(-1.0), *lContext);
	CHECK(tokenValue(*lMain->getPrimitiveByName("Y")) == -1.0);
	CHECK(tokenValue(*lADF->getPrimitiveByName("Y")) == -1.0);
	CHECK_THROWS_AS(lOp.bindInput("Z", *lContext), Beagle::RunTimeException);
}

TEST_CASE("GP::EvaluationOp::bindInput at each evaluation reaches the primitive sets read after initialization")
{
	Beagle::System::Handle        lSystem = makeSystem({makeSet()});
	Beagle::GP::Context::Handle   lContext = makeContext(lSystem);
	Beagle::GP::Primitive::Handle lOldX = superSet(*lSystem)[0]->getPrimitiveByName("X");
	runEvaluation(*lContext, [](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		ioOp.setValue(ioOp.bindInput("X", ioContext), Beagle::Double(1.0), ioContext);
	});
	CHECK(tokenValue(*lOldX) == 1.0);
	Beagle::GP::Primitive::Handle lNewX = new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0));
	superSet(*lSystem).getPrimitiveMap()["X"] = lNewX;
	Beagle::XML::Document lDocument;
	superSet(*lSystem).readWithSystem(
		parseText(lDocument, "<GP-PrimitiveSuperSet><GP-PrimitiveSet><GP-Primitive name=\"X\"/></GP-PrimitiveSet></GP-PrimitiveSuperSet>"),
		*lSystem);
	runEvaluation(*lContext, [](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		ioOp.setValue(ioOp.bindInput("X", ioContext), Beagle::Double(2.0), ioContext);
	});
	CHECK(tokenValue(*lNewX) == 2.0);
	CHECK(tokenValue(*lOldX) == 1.0);
}

#ifdef BEAGLE_HAVE_OPENMP
TEST_CASE("GP::TokenT with a context bound to a thread: its slot only; an unbound context outside a region: every slot")
{
	Beagle::GP::PrimitiveSet::Handle lSet = makeSet();
	Beagle::System::Handle           lSystem = makeSystem({lSet});
	superSet(*lSystem).setNumberOfThreads(2);
	Beagle::GP::Context::Handle   lBase = makeContext(lSystem);
	Beagle::GP::Primitive::Handle lX = lSet->getPrimitiveByName("X");
	FunctionEvalOp                lOp([](FunctionEvalOp&, Beagle::GP::Context&) { });
	// Outside a parallel region, an unbound context reaches every thread.
	REQUIRE(lBase->getThreadIndex() == Beagle::ThreadIndex::None);
	lOp.setValue(lOp.bindInput("X", *lBase), Beagle::Double(5.0), *lBase);
	std::vector<double> lSeen(2, -1.0);
#pragma omp parallel num_threads(2)
	{
		Beagle::Double lValue;
		lX->getValue(lValue);
		lSeen[omp_get_thread_num()] = lValue.getWrappedValue();
	}
	CHECK(lSeen[0] == 5.0);
	CHECK(lSeen[1] == 5.0);
	// A context bound to thread 1 writes and reads slot 1 only, from any thread.
	Beagle::GP::Context lBound(*lBase);
	lBound.setThreadIndex(1);
	lOp.setValue(lOp.bindInput("X", lBound), Beagle::Double(6.0), lBound);
	Beagle::Double lRead;
	lX->execute(lRead, lBound);
	CHECK(lRead.getWrappedValue() == 6.0);
	lX->execute(lRead, *lBase);
	CHECK(lRead.getWrappedValue() == 5.0);
}
#endif // BEAGLE_HAVE_OPENMP

TEST_CASE("GP::InputSlot: bound per evaluation; Debug builds reject a slot used outside it")
{
	Beagle::System::Handle      lSystem = makeSystem({makeSet()});
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	Beagle::GP::Context::Handle lOther = makeContext(lSystem);
	FunctionEvalOp              lOp([](FunctionEvalOp&, Beagle::GP::Context&) { });
	Beagle::GP::InputSlot       lKept;
	CHECK_FALSE(lKept.isBound());
	CHECK(lKept.getPrimitives().empty());
	runEvaluation(*lContext, [&](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		lKept = ioOp.bindInput("X", ioContext);
		CHECK(lKept.isBound());
		CHECK_NOTHROW(ioOp.setValue(lKept, Beagle::Double(1.0), ioContext));
	});
	CHECK(tokenValue(*superSet(*lSystem)[0]->getPrimitiveByName("X")) == 1.0);
	// Bound outside an evaluation: valid with its context until the next evaluation starts.
	const Beagle::GP::InputSlot lOutside = lOp.bindInput("Y", *lContext);
	CHECK_NOTHROW(lOp.setValue(lOutside, Beagle::Double(2.0), *lContext));
	CHECK(tokenValue(*superSet(*lSystem)[0]->getPrimitiveByName("Y")) == 2.0);
#ifndef BEAGLE_NDEBUG
	// After its evaluation, in the next one, with another context, or never bound.
	CHECK_THROWS_AS(lOp.setValue(lKept, Beagle::Double(3.0), *lContext), Beagle::RunTimeException);
	runEvaluation(*lContext, [&](FunctionEvalOp& ioOp, Beagle::GP::Context& ioContext) {
		CHECK_THROWS_AS(ioOp.setValue(lKept, Beagle::Double(3.0), ioContext), Beagle::RunTimeException);
		CHECK_THROWS_AS(ioOp.setValue(lOutside, Beagle::Double(3.0), ioContext), Beagle::RunTimeException);
	});
	CHECK_THROWS_AS(lOp.setValue(lOp.bindInput("X", *lContext), Beagle::Double(3.0), *lOther), Beagle::RunTimeException);
	CHECK_THROWS_AS(lOp.setValue(Beagle::GP::InputSlot(), Beagle::Double(3.0), *lContext), Beagle::RunTimeException);
	CHECK(tokenValue(*superSet(*lSystem)[0]->getPrimitiveByName("X")) == 1.0);
#endif // BEAGLE_NDEBUG
}
