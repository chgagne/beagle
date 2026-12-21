/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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

/*!
 *  \file   Beagle/GP/EvaluationOp.hpp
 *  \brief  Definition of the class GP::EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::EvaluationOp, the base class of the evaluation operators
 *  of GP programs.
 */

#ifndef Beagle_GP_EvaluationOp_hpp
#define Beagle_GP_EvaluationOp_hpp

#include <atomic>
#include <string>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/EvaluationOp.hpp"
#include "Beagle/GP/Individual.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/BatchDataT.hpp"
#include "Beagle/GP/PrimitiveSuperSet.hpp"
#include "Beagle/GP/BatchPrimitives.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class EvaluationOp Beagle/GP/EvaluationOp.hpp "Beagle/GP/EvaluationOp.hpp"
 *  \brief Base class of the GP evaluation operators: computes the fitness of a
 *    program, usually by running it on a set of fitness cases.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  A GP application derives its evaluation operator from this class and defines
 *  evaluate(GP::Individual&, GP::Context&). The class adapts the generic
 *  Beagle::EvaluationOp to GP: it casts the individual and the context to their
 *  GP types, gives the primitives one slot of per-thread state for each thread
 *  before a deme is evaluated, and offers setValue() to set the input variables
 *  of the programs.
 *
 *  \par Writing an evaluation
 *  The usual evaluate() loops over the fitness cases. For each case it sets the
 *  terminals that stand for the inputs with setValue(), runs the individual
 *  (Beagle::GP::Individual::run(), which interprets tree 0), and compares the
 *  result with the expected output. The symbreg example does, for each sample
 *  \f$(x_i, y_i)\f$ (simplified):
 *  \code
 *  const Double lX(xi);
 *  setValue("X", lX, ioContext);
 *  Double lResult;
 *  inIndividual.run(lResult, ioContext);
 *  \endcode
 *  then accumulates \f$(y_i - \mathrm{lResult})^2\f$ and returns
 *  `new EC::FitnessSimple(1 / (1 + RMSE))`. The input terminals are
 *  usually Beagle::GP::TokenT primitives (the `X` of symbreg, the `IN0`, ... of
 *  parity), whose value is held per thread.
 *
 *  \par Batch evaluation
 *  Since 4.1.0, a program can also run once per chunk of fitness cases on a batch
 *  datum (see the group BatchGP): the evaluation operator cuts its data set into
 *  a Beagle::GP::BatchDataT in init(), and evaluate() calls runChunks(), which
 *  sets the input columns of each chunk, runs the individual and hands the
 *  result to a reduction. The symbreg-batch example does:
 *  \code
 *  double lSquareError = 0.;
 *  runChunks(inIndividual, ioContext, mData,
 *            [&](const GP::BatchDouble& inResult, unsigned int inChunk, unsigned int inCount) {
 *              lSquareError += GP::sumSquaredErrors(inResult, mData.getChunk(mTargets, inChunk), inCount);
 *            });
 *  \endcode
 *  with a primitive set of batch primitives on GP::BatchDouble, and the same
 *  fitness formula as symbreg.
 *
 *  \par Threading and life cycle
 *  operate() is the generational entry point: it evaluates the individuals of
 *  the deme whose fitness is missing or invalid, in parallel under OpenMP
 *  (Beagle::EvaluationOp::operate()), each thread with its own context. Before
 *  that, it calls setNumberOfThreads() on the primitive super set (which forwards
 *  it to every primitive) and on itself, outside any parallel region; this is
 *  what lets Beagle::GP::TokenT, Beagle::GP::Argument and user primitives keep
 *  one value per thread. An evaluation operator whose own state is written
 *  during evaluation (a simulator, a buffer) keeps it in a Beagle::PerThreadT
 *  and overrides setNumberOfThreads() to resize it, as the ant example does.
 *  When the operator is used as a breeder, Beagle::EvaluationOp::breed() runs,
 *  one individual at a time per thread; a replacement strategy that breeds in
 *  parallel first calls prepareParallelBreeding(), which calls
 *  setNumberOfThreads() the same way, outside the parallel region. A serial
 *  breeding (steady-state evolution, OpenMP NONE) does not call it.
 *
 *  \sa Beagle::EvaluationOp, Beagle::GP::Individual, Beagle::GP::TokenT,
 *      Beagle::PerThreadT
 */
class EvaluationOp : public Beagle::EvaluationOp
{

public:

	//! GP::EvaluationOp allocator type.
	typedef AbstractAllocT<EvaluationOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! GP::EvaluationOp handle type.
	typedef PointerT<EvaluationOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! GP::EvaluationOp bag type.
	typedef ContainerT<EvaluationOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit EvaluationOp(std::string inName = "GP-EvaluationOp");
	//! Destructor.
	virtual ~EvaluationOp()
	{ }

	virtual Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context& ioContext);
	virtual void            operate(Deme& ioDeme, Beagle::Context& ioContext);
	virtual void            setNumberOfThreads(unsigned int inCount);
	virtual void            prepareParallelBreeding(unsigned int inNumThreads, Beagle::Context& ioContext);

	void setValue(const std::string& inName, const Object& inValue, GP::Context& ioContext) const;

	/*!
	 *  \brief Resolves an input variable once, for the evaluation in progress.
	 *  \param inName Name of the primitives (for example `X`).
	 *  \param ioContext Context of the evaluation.
	 *  \return The slot to give to setValue(const GP::InputSlot&, const Object&, GP::Context&),
	 *    valid in this evaluation only: bind again at each evaluation (see
	 *    Beagle::GP::InputSlot).
	 *  \throw Beagle::RunTimeException If no primitive set holds \p inName.
	 *
	 *  Since 4.1.0. Calls Beagle::GP::Context::bindInput().
	 */
	inline GP::InputSlot bindInput(const std::string& inName, GP::Context& ioContext) const
	{
		return ioContext.bindInput(inName);
	}

	/*!
	 *  \brief Sets the value of the primitives of a bound input.
	 *  \param inSlot Slot returned by bindInput() with the same context, in the same
	 *    evaluation.
	 *  \param inValue New value, passed to Beagle::GP::Primitive::setInputValue(); its
	 *    type must be the one the primitives hold.
	 *  \param ioContext Context of the evaluation; its thread index selects the
	 *    thread's value of a Beagle::GP::TokenT, as for setValue() by name.
	 *  \throw Beagle::RunTimeException In a Debug build, if \p inSlot was not bound
	 *    by \p ioContext in its current evaluation (Beagle::GP::Context::checkInputSlot()).
	 *
	 *  Since 4.1.0. Same effect as setValue() by name, without the lookup of the
	 *  name; no log message is written.
	 */
	inline void setValue(const GP::InputSlot& inSlot, const Object& inValue, GP::Context& ioContext) const
	{
#ifndef BEAGLE_NDEBUG
		ioContext.checkInputSlot(inSlot);
#endif // BEAGLE_NDEBUG
		const std::vector<GP::Primitive*>& lPrimitives = inSlot.getPrimitives();
		for(std::size_t i = 0; i < lPrimitives.size(); ++i) lPrimitives[i]->setInputValue(inValue, ioContext);
	}

	/*!
	 *  \brief Runs an individual once per chunk of batch data and reduces each result.
	 *  \tparam B Batch type of the data and of the program's value (a
	 *    Beagle::GP::BatchT or a Beagle::GP::BitBatchT).
	 *  \tparam Reduce Callable as `inReduce(const B& inResult, unsigned int inChunk,
	 *    unsigned int inCount)`.
	 *  \param inIndividual Individual to run; its tree 0 must return a \p B.
	 *  \param ioContext Context of the evaluation (the one evaluate() received).
	 *  \param inData Data cut into chunks; each named column is the input of the
	 *    primitives of that name (Beagle::GP::TokenT on \p B).
	 *  \param inReduce Called once per chunk, in chunk order, with the value of the
	 *    program on the chunk, the chunk index and its number of valid lanes
	 *    (Beagle::GP::BatchDataT::getChunkSize()); it accumulates the fitness
	 *    terms, for example with Beagle::GP::sumSquaredErrors() or
	 *    Beagle::GP::countEqual().
	 *  \throw Beagle::RunTimeException If no primitive set holds the name of a
	 *    named column, or, at the first call, if a primitive of a set does not
	 *    return \p B (Beagle::GP::PrimitiveSuperSet::checkBatchPrimitives()).
	 *  \throw Beagle::GP::MaxNodesExecutionException,
	 *    Beagle::GP::MaxTimeExecutionException If a run exceeds a limit of the
	 *    context; the limits apply to each run, that is to each chunk (see the group
	 *    BatchGP, Execution limits).
	 *
	 *  Since 4.1.0. At its first call on this operator (and on each copy of it),
	 *  checks the primitive sets of the context's System with
	 *  Beagle::GP::PrimitiveSuperSet::checkBatchPrimitives(): a scalar primitive in
	 *  a batch tree would write a batch into a scalar datum. Then, for each chunk,
	 *  sets every named column with setValue(), runs the individual
	 *  (Beagle::GP::Individual::run()) into a \p B on the stack and calls
	 *  \p inReduce. With one chunk, the inputs are set by name; with several, they
	 *  are bound once with bindInput() (one allocation per call for the slots).
	 *  Data without cases runs nothing.
	 *
	 *  \warning The check is done once: primitive sets replaced after the first
	 *  evaluation are not checked again.
	 */
	template <class B, class Reduce>
	void runChunks(GP::Individual& inIndividual, GP::Context& ioContext, const GP::BatchDataT<B>& inData,
	               Reduce&& inReduce) const
	{
		Beagle_StackTraceBeginM();
		if(!mBatchPrimitivesChecked.isSet()) {
			const GP::PrimitiveSuperSet& lSuperSet =
				castObjectT<const GP::PrimitiveSuperSet&>(*ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
			lSuperSet.template checkBatchPrimitives<B>(ioContext);
			mBatchPrimitivesChecked.set();
		}
		const unsigned int lChunks = inData.getNumberChunks();
		const unsigned int lColumns = inData.getNumberColumns();
		if(lChunks == 1) {
			for(unsigned int j = 0; j < lColumns; ++j) {
				if(!inData.getColumnName(j).empty()) setValue(inData.getColumnName(j), inData.getChunk(j, 0), ioContext);
			}
			B lResult;
			inIndividual.run(lResult, ioContext);
			inReduce(static_cast<const B&>(lResult), 0u, inData.getChunkSize(0));
			return;
		}
		std::vector<GP::InputSlot> lSlots(lColumns);
		for(unsigned int j = 0; j < lColumns; ++j) {
			if(!inData.getColumnName(j).empty()) lSlots[j] = bindInput(inData.getColumnName(j), ioContext);
		}
		for(unsigned int c = 0; c < lChunks; ++c) {
			for(unsigned int j = 0; j < lColumns; ++j) {
				if(lSlots[j].isBound()) setValue(lSlots[j], inData.getChunk(j, c), ioContext);
			}
			B lResult;
			inIndividual.run(lResult, ioContext);
			inReduce(static_cast<const B&>(lResult), c, inData.getChunkSize(c));
		}
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Computes the fitness of a GP individual; defined by the application.
	 *  \param inIndividual Individual to evaluate.
	 *  \param ioContext GP context, already set to the individual and its deme;
	 *    under OpenMP, the calling thread's context.
	 *  \return Handle to a new fitness object, valid, of the type the application
	 *    uses (for example Beagle::EC::FitnessSimple or Beagle::GP::FitnessKoza).
	 *
	 *  See the class description for the usual structure.
	 */
	virtual Fitness::Handle evaluate(GP::Individual& inIndividual, GP::Context& ioContext) = 0;

private:

	/*!
	 *  \brief A flag set once by any thread; a copy starts unset.
	 *
	 *  Keeps runChunks() const and the operator copyable (its allocator's clone()
	 *  copies it): the copy checks the primitive sets again at its first call.
	 */
	class CheckFlag
	{
	public:
		//! Constructs an unset flag.
		CheckFlag() :
			mSet(false)
		{ }

		//! Constructs an unset flag (the state is not copied).
		CheckFlag(const CheckFlag&) :
			mSet(false)
		{ }

		/*!
		 *  \brief Unsets the flag (the state is not copied).
		 *  \return This flag.
		 */
		CheckFlag& operator=(const CheckFlag&)
		{
			mSet.store(false, std::memory_order_relaxed);
			return *this;
		}

		/*!
		 *  \brief Tells whether the flag was set.
		 *  \return True after set().
		 */
		bool isSet() const
		{
			return mSet.load(std::memory_order_acquire);
		}

		//! Sets the flag; several threads may set it at once.
		void set() const
		{
			mSet.store(true, std::memory_order_release);
		}

	private:
		mutable std::atomic<bool> mSet;  //!< True once the check passed.
	};

	CheckFlag mBatchPrimitivesChecked;  //!< Set once runChunks() checked the primitive sets.
};

}
}

#endif // Beagle_GP_EvaluationOp_hpp
