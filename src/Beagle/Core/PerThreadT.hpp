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
 *  \file   Beagle/Core/PerThreadT.hpp
 *  \brief  Definition of the class template PerThreadT.
 *
 *  Declares Beagle::PerThreadT, a container that keeps one value per OpenMP
 *  thread.
 */

#ifndef Beagle_Core_PerThreadT_hpp
#define Beagle_Core_PerThreadT_hpp

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/AssertException.hpp"
#include "Beagle/Core/ThreadIndex.hpp"


namespace Beagle
{

/*!
 *  \class PerThreadT Beagle/Core/PerThreadT.hpp "Beagle/Core/PerThreadT.hpp"
 *  \brief One value per OpenMP thread, for state that threads write during a parallel region.
 *  \tparam T Type of the values held; default-constructible and copyable.
 *  \ingroup Core
 *
 *  Objects shared by the threads of a parallel evaluation, such as the GP
 *  primitives (the value of a terminal, the argument stacks of an ADF) or an
 *  evaluation operator with a simulator, cannot keep their mutable state in one
 *  member: the threads would overwrite each other's. They keep it in a
 *  PerThreadT instead, and each thread reads and writes its own slot with
 *  local().
 *
 *  \par Layout
 *  The slots are a std::vector of cache-line-sized (64-byte aligned) cells, so
 *  that two threads writing their own slots never write the same cache line:
 *  \verbatim
    mSlots:  | slot 0 (thread 0) | slot 1 (thread 1) | ... | slot n-1 |
               64-byte aligned, padded to a multiple of 64 bytes
    \endverbatim
 *  local() returns the slot of the calling thread, Beagle::ThreadIndex::current()
 *  (omp_get_thread_num(), or the block's thread number in a block that
 *  Beagle::ParallelLoop runs serially); local(unsigned int) returns the slot of a thread index
 *  the caller already knows, normally read from its context
 *  (Beagle::Context::getThreadIndex()), which spares the call into the OpenMP
 *  runtime. Without OpenMP, both always return slot 0.
 *
 *  \par Protocol
 *  A PerThreadT starts with one slot. Before a parallel region that uses it,
 *  outside any parallel region, its owner calls resize() with the number of
 *  threads of the region; GP::EvaluationOp::operate() does it before each
 *  evaluation, through the \c setNumberOfThreads() methods of the primitives
 *  and of the evaluation operator. resize() keeps the existing slots and fills
 *  new ones with copies of slot 0; it does nothing when the count is unchanged.
 *  If \c T is a handle (a Beagle::Pointer), those copies point to one shared
 *  object: an owner whose per-thread state is an object overrides
 *  \c setNumberOfThreads() to put a clone in each new slot (see
 *  \c AntEvalOp::setNumberOfThreads() in the ant example). setAll() writes one
 *  value into every slot, also outside parallel regions.
 *
 *  A thread whose number has no slot makes local() abort the program with a
 *  message, in every build: an exception cannot leave a parallel region.
 *
 *  \sa Beagle::OpenMP, GP::TokenT, GP::Argument
 */
template <class T>
class PerThreadT
{

public:

	//! Constructs one slot holding a default-constructed value.
	PerThreadT() :
		mSlots(1)
	{ }

	/*!
	 *  \brief Constructs one slot holding a copy of a value.
	 *  \param inValue Value of slot 0; resize() copies it into the new slots.
	 */
	explicit PerThreadT(const T& inValue) :
		mSlots(1, Slot(inValue))
	{ }

	/*!
	 *  \brief Sets the number of slots; call only outside parallel regions.
	 *  \param inCount Number of slots, normally the thread count of the coming
	 *    parallel regions. 0 fails an assertion in Debug builds and is taken as 1
	 *    in Release builds.
	 *
	 *  Existing slots are kept (extra ones are dropped when the count shrinks);
	 *  new slots receive a copy of slot 0. Nothing changes if the count is the
	 *  same.
	 */
	void resize(unsigned int inCount)
	{
		Beagle_AssertM(inCount > 0);
		if(inCount == 0) inCount = 1;
		if(inCount == mSlots.size()) return;
		const Slot lFirst = mSlots.front();
		mSlots.resize(inCount, lFirst);
	}

	/*!
	 *  \brief Assigns a value to every slot; call only outside parallel regions.
	 *  \param inValue Value copied into all the slots.
	 */
	void setAll(const T& inValue)
	{
		for(typename std::vector<Slot>::iterator lIter = mSlots.begin(); lIter != mSlots.end(); ++lIter)
			lIter->mValue = inValue;
	}

	/*!
	 *  \brief Returns the number of slots.
	 *  \return Number of slots, at least 1.
	 */
	unsigned int size() const
	{
		return mSlots.size();
	}

	/*!
	 *  \brief Returns the value of the calling thread.
	 *  \return Slot Beagle::ThreadIndex::current() (slot 0 without OpenMP).
	 *
	 *  The range check is done in every build: a thread without a slot aborts the
	 *  program with a message (an exception could not leave a parallel region).
	 */
	T& local()
	{
		const unsigned int lIndex = getThreadIndex();
		if(lIndex >= mSlots.size()) abortOutOfRange(lIndex, mSlots.size());
		return mSlots[lIndex].mValue;
	}

	/*!
	 *  \brief Returns the value of the calling thread (const version), range checked as the other local().
	 *  \return Slot Beagle::ThreadIndex::current() (slot 0 without OpenMP).
	 */
	const T& local() const
	{
		const unsigned int lIndex = getThreadIndex();
		if(lIndex >= mSlots.size()) abortOutOfRange(lIndex, mSlots.size());
		return mSlots[lIndex].mValue;
	}

	/*!
	 *  \brief Returns the value of a thread whose index the caller already knows.
	 *  \param inThreadIndex Index of the calling thread, normally
	 *    Beagle::Context::getThreadIndex() of the context it works with;
	 *    Beagle::ThreadIndex::None for an unknown index, which is then
	 *    Beagle::ThreadIndex::resolve(): omp_get_thread_num(), as with local()
	 *    except in a block run serially by Beagle::ParallelLoop, where it is 0
	 *    (see Beagle::ThreadIndex).
	 *  \return Slot \p inThreadIndex (slot 0 without OpenMP, whatever the index).
	 *
	 *  The range check is done in every build, as in local(): an index without a
	 *  slot aborts the program with a message.
	 */
	T& local(unsigned int inThreadIndex)
	{
#ifdef BEAGLE_HAVE_OPENMP
		const unsigned int lIndex = ThreadIndex::resolve(inThreadIndex);
		if(lIndex >= mSlots.size()) abortOutOfRange(lIndex, mSlots.size());
		return mSlots[lIndex].mValue;
#else  // BEAGLE_HAVE_OPENMP
		(void)inThreadIndex;
		return mSlots.front().mValue;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Returns the value of a given slot.
	 *  \param inIndex Slot index; checked in Debug builds only.
	 *  \return Slot \p inIndex.
	 */
	T& operator[](unsigned int inIndex)
	{
		Beagle_AssertM(inIndex < mSlots.size());
		return mSlots[inIndex].mValue;
	}

	/*!
	 *  \brief Returns the value of a given slot (const version).
	 *  \param inIndex Slot index; checked in Debug builds only.
	 *  \return Slot \p inIndex.
	 */
	const T& operator[](unsigned int inIndex) const
	{
		Beagle_AssertM(inIndex < mSlots.size());
		return mSlots[inIndex].mValue;
	}

private:

	[[noreturn]] static void abortOutOfRange(unsigned int inIndex, std::size_t inSize)
	{
		std::fprintf(stderr,
		             "Open BEAGLE: PerThreadT::local() called by thread %u, but there are only %u "
		             "slot(s). Per-thread state must be resized with setNumberOfThreads() before a "
		             "parallel region uses it (GP::EvaluationOp::operate does it for GP primitives "
		             "and evaluation operators).\n",
		             inIndex, static_cast<unsigned int>(inSize));
		std::abort();
	}

	/*!
	 *  \brief Returns the index of the calling thread.
	 *  \return Beagle::ThreadIndex::current().
	 */
	static unsigned int getThreadIndex()
	{
		return ThreadIndex::current();
	}

	/*!
	 *  \brief One slot, padded and aligned to a cache line.
	 *
	 *  Slots of adjacent threads written concurrently would otherwise share a cache
	 *  line (false sharing). 64 bytes is the line size of x86-64 and of most ARM
	 *  cores; std::hardware_destructive_interference_size is not used because it is
	 *  not reliable across compilers.
	 */
	struct alignas(64) Slot
	{
		Slot() :
			mValue()
		{ }
		explicit Slot(const T& inValue) :
			mValue(inValue)
		{ }
		T mValue;
	};

	std::vector<Slot> mSlots;  //!< One value per thread.
};

}

#endif // Beagle_Core_PerThreadT_hpp
