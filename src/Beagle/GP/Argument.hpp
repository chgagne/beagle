/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/Argument.hpp
 *  \brief  Definition of the class GP::Argument.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Argument, the terminal that stands for an argument of a
 *  tree called as a function (ADF or module).
 */

#ifndef Beagle_GP_Argument_hpp
#define Beagle_GP_Argument_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/PerThreadT.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \class Argument Beagle/GP/Argument.hpp "Beagle/GP/Argument.hpp"
 *  \brief Terminal giving the value of one argument of the tree it is in, when
 *    that tree is called by an invoker (ADF or module).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *
 *  A tree called through a Beagle::GP::Invoker (Beagle::GP::ADF, Beagle::GP::Module)
 *  is a function of as many arguments as its number of arguments
 *  (Beagle::GP::Tree::getNumberArguments()). Inside it, an argument terminal with
 *  index \e i evaluates to the value of the \e i-th child of the invoker node that
 *  made the call. Use the typed form Beagle::GP::ArgumentT, which gives the type of
 *  the values; this class holds the mechanism.
 *
 *  \par Generator, instances and shared data
 *  The argument put in a primitive set is a generator (index eGenerator). When an
 *  operator places it in a tree, giveReference() draws an index uniformly among
 *  the tree's arguments and generateArgument() creates an instance with that
 *  index. All the instances made by one generator share one SharedData object
 *  with it: the allocator of the value type, the evaluation mode and the
 *  per-thread stacks described below. The invoker finds the generator by name in
 *  the called tree's primitive set (the invoker's argument name), and works on the
 *  shared data through it; the instances in the tree read the same data. An
 *  instance is written with its index, for example `<ARG id="1"/>`.
 *
 *  \par Where arguments may appear
 *  Arguments are terminals. Their selection weight (getSelectionWeight()) is 0 in
 *  tree 0, the main program, in trees without arguments, and when a branch is
 *  requested; elsewhere it is the tree's number of arguments, so that a tree of three arguments draws an
 *  argument terminal three times as often as a terminal of weight 1. validate()
 *  rejects an argument in tree 0 or with an index beyond the tree's arguments.
 *
 *  \par Evaluation modes
 *  The mode, given to the constructor and shared by the instances, decides when
 *  the children of the invoker node are evaluated:
 *  | Mode | Evaluation of argument \e i | Use |
 *  |---|---|---|
 *  | eCaching (default) | At its first use in the call, then reused from a cache for the rest of the call. | Children without side effects: each is evaluated at most once, and not at all if unused. |
 *  | eJustInTime | At every use. | Children with side effects that must take place at each use. |
 *  | ePreCompute | All arguments, once, before the called tree runs, used or not. | Children that must run exactly once, in order. |
 *
 *  \par The per-thread frame stacks
 *  Calls nest: the called tree can itself call another tree, and an argument's
 *  expression, which belongs to the caller, can contain argument terminals of the
 *  caller's own call. The shared data therefore keeps, for each thread, a stack of
 *  frames, one per active call that uses this argument set:
 *  - an evaluation context stack (eCaching, eJustInTime): a clone of the caller's
 *    Beagle::GP::Context, taken when the call starts, whose genotype is the caller's
 *    tree and whose call stack ends at the invoker node;
 *  - a value stack (eCaching, ePreCompute): one bag of values per call, with one
 *    slot per argument, NULL until computed in eCaching mode.
 *
 *  \par
 *  The protocol is driven by Beagle::GP::Invoker::execute():
 *  -# pushExecutionContext() pushes the frames of the new call; in ePreCompute
 *     mode it evaluates every child of the invoker node first, in the caller's
 *     context.
 *  -# The called tree runs. When it executes an argument terminal, execute()
 *     reads the value in the top frame, or evaluates the child: the top frames are
 *     taken off the stacks (the value frame by execute() in eCaching mode, the
 *     context frame by forceEvaluation()), so that argument terminals inside the
 *     child's expression see the frames of the caller's own call; child \e i of
 *     the invoker node is evaluated in the saved context, and the frames are put
 *     back.
 *  -# popExecutionContext() removes the frames.
 *
 *  \par
 *  The node counter, its limit, the time limit and the execution timer are copied
 *  into the saved context before the child is evaluated and copied back after,
 *  so that the limits of Beagle::GP::Context cover the nodes executed for the
 *  arguments.
 *
 *  \par Threading
 *  The frame stacks are Beagle::PerThreadT objects, so that several threads can
 *  execute trees that use the same argument set. Their number of slots is set by
 *  setNumberOfThreads(), which Beagle::GP::EvaluationOp::operate() calls through the
 *  primitive super set before it evaluates a deme, outside the parallel region. An
 *  exception thrown during a call (a node or time limit, for example) skips
 *  popExecutionContext(): the frames of the interrupted calls stay at the bottom
 *  of the thread's stacks. Later calls push and use their own frames above them,
 *  so results are not affected, but the stacks are not emptied.
 *
 *  \sa Beagle::GP::ArgumentT, Beagle::GP::Invoker, Beagle::GP::ADF, Beagle::GP::Module
 */
class Argument : public Primitive
{

public:

	//! Special argument index.
	enum ArgumentKind
	{
		eGenerator = UINT_MAX  //!< Index of a generator, which draws an index when placed in a tree.
	};

	//! When the arguments of a call are evaluated (see the class description).
	enum ArgumentsEvaluationMode
	{
		eCaching = 0,        //!< Evaluated at first use, then cached for the rest of the call.
		eJustInTime = 1,     //!< Evaluated at every use, never cached.
		ePreCompute = 2      //!< All evaluated before the called tree runs.
	};

	//! GP::Argument allocator type.
	typedef AllocatorT<Argument, Primitive::Alloc>
		Alloc;
	//! GP::Argument handle type.
	typedef PointerT<Argument, Primitive::Handle>
		Handle;
	//! GP::Argument bag type.
	typedef ContainerT<Argument, Primitive::Bag>
		Bag;

	explicit Argument(Object::Alloc::Handle inValueAlloc,
	                  unsigned int          inEvalMode = eCaching,
	                  unsigned int          inIndex = eGenerator,
	                  std::string           inName = "ARG");
	//! Destructor.
	virtual ~Argument()
	{ }

	virtual Handle generateArgument(unsigned int inIndex) const;

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual double                getSelectionWeight(unsigned int inNumberArguments,
	                                                 GP::Context& ioContext) const;
	virtual GP::Primitive::Handle giveReference(unsigned int inNumberArguments,
	                                            GP::Context& ioContext);
	virtual void                  execute(GP::Datum& outResult, GP::Context& ioContext);
	virtual void                  forceEvaluation(GP::Datum& outResult, GP::Context& ioContext);
	virtual bool                  isSelectionWeightStable(unsigned int inNumberArguments) const;
	virtual void                  readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext);
	virtual void                  pushExecutionContext(unsigned int inNumberArguments, GP::Context& ioContext);
	virtual void                  popExecutionContext();
	virtual void                  setNumberOfThreads(unsigned int inCount);
	virtual bool                  validate(GP::Context& ioContext) const;
	virtual void                  writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the evaluation mode shared by the generator and its instances.
	 *  \return One of the values of ArgumentsEvaluationMode.
	 */
	inline unsigned int getEvalMode() const
	{
		Beagle_StackTraceBeginM();
		return mSharedData->mEvalMode;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the index of the argument the terminal stands for.
	 *  \return Index from 0 to the tree's number of arguments minus 1; eGenerator
	 *    for a generator.
	 */
	inline unsigned int getIndex() const
	{
		Beagle_StackTraceBeginM();
		return mIndex;
		Beagle_StackTraceEndM();
	}

protected:

	/*!
	 *  \brief Data shared by an argument generator and the instances it creates:
	 *    value allocator, evaluation mode and per-thread frame stacks.
	 *
	 *  See the class description of Beagle::GP::Argument for the frame stacks and
	 *  their protocol.
	 */
	class SharedData : public Beagle::Object
	{
	public:
		//! SharedData allocator type.
		typedef AllocatorT<SharedData, Beagle::Object::Alloc>
			Alloc;
		//! SharedData handle type.
		typedef PointerT<SharedData, Beagle::Object::Handle>
			Handle;
		//! SharedData bag type.
		typedef ContainerT<SharedData, Beagle::Object::Bag>
			Bag;

		/*!
		 *  \brief Constructs the shared data, with no thread slot.
		 *  \param inCacheAlloc Allocator of the argument values (for example
		 *    `Double::Alloc`), used to allocate, copy and clone them.
		 *  \param inEvalMode Evaluation mode (ArgumentsEvaluationMode).
		 */
		explicit SharedData(Object::Alloc::Handle inCacheAlloc,
		                    unsigned int          inEvalMode = GP::Argument::eJustInTime) :
			mTypeAllocator(inCacheAlloc),
			mEvalMode(inEvalMode)
		{
			clear();
		}

		//! Destructor.
		virtual ~SharedData()
		{ }

		/*!
		 *  \brief Empties the frame stacks of every thread slot, keeping the slots.
		 */
		void clear()
		{
			for(unsigned int i = 0; i < mEvalContext.size(); ++i) mEvalContext[i].clear();
			for(unsigned int i = 0; i < mCaches.size(); ++i) mCaches[i].clear();
		}

		/*!
		 *  \brief Sets the number of thread slots of the frame stacks. Call only
		 *    outside parallel regions.
		 *  \param inCount Number of threads of the coming parallel evaluations.
		 */
		void resize(unsigned int inCount)
		{
			mEvalContext.resize(inCount);
			mCaches.resize(inCount);
		}

		Object::Alloc::Handle        mTypeAllocator; //!< Allocator of the argument values.
		PerThreadT<GP::Context::Bag> mEvalContext;   //!< Per thread stack of saved caller contexts, one per active call.
		PerThreadT<Container::Bag>   mCaches;        //!< Per thread stack of value bags, one per active call.
		unsigned int                 mEvalMode;      //!< Evaluation mode (ArgumentsEvaluationMode).
	};

	SharedData::Handle mSharedData;    //!< Data shared with the generator and the other instances.
	unsigned int       mIndex;         //!< Index of the argument, or eGenerator.

	friend class AllocatorT<Argument, Primitive::Alloc>;

	//! Default constructor, for the allocator only; leaves the shared data NULL.
	Argument()
	{ }
	explicit Argument(SharedData::Handle inSharedData, unsigned int inIndex, std::string inName);
};

}
}

#endif // Beagle_GP_Argument_hpp
