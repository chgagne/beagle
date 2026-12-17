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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/PerThreadT.hpp
 *  \brief  Definition of the class template PerThreadT.
 */

#ifndef Beagle_Core_PerThreadT_hpp
#define Beagle_Core_PerThreadT_hpp

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/AssertException.hpp"

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif // BEAGLE_HAVE_OPENMP


namespace Beagle
{

/*!
 *  \class PerThreadT Beagle/Core/PerThreadT.hpp "Beagle/Core/PerThreadT.hpp"
 *  \brief One value per OpenMP thread.
 *  \param T Type of the values held.
 *  \ingroup Core
 *
 *  A PerThreadT holds one slot by default. local() returns the slot of the calling
 *  thread (omp_get_thread_num() with OpenMP, slot 0 without). Call resize() only
 *  outside parallel regions, with the number of threads of the coming parallel
 *  regions; it keeps slot 0 and fills new slots with copies of slot 0, and it does
 *  nothing when the count is unchanged. If T is a handle (a Pointer), the copies
 *  share one object: an owner of such state overrides its setNumberOfThreads() to
 *  assign a clone to each new slot (see AntEvalOp::setNumberOfThreads in the ant
 *  example). setAll() assigns every slot, outside parallel regions.
 */
template <class T>
class PerThreadT
{

public:

	//! Construct with one default-constructed slot.
	PerThreadT() :
		mSlots(1)
	{ }

	//! Construct with one slot holding \c inValue.
	explicit PerThreadT(const T& inValue) :
		mSlots(1, Slot(inValue))
	{ }

	/*!
	 *  \brief Set the number of slots. Call only outside parallel regions.
	 *  \param inCount Number of slots (at least 1). Slot 0 is kept, new slots copy it.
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
	 *  \brief Assign \c inValue to every slot. Call only outside parallel regions.
	 *  \param inValue Value written to all slots.
	 */
	void setAll(const T& inValue)
	{
		for(typename std::vector<Slot>::iterator lIter = mSlots.begin(); lIter != mSlots.end(); ++lIter)
			lIter->mValue = inValue;
	}

	//! \return Number of slots.
	unsigned int size() const
	{
		return mSlots.size();
	}

	/*!
	 *  \return Slot of the calling thread.
	 *
	 *  The range check is done in every build: a thread without a slot aborts with a
	 *  message (an exception could not leave a parallel region).
	 */
	T& local()
	{
		const unsigned int lIndex = getThreadIndex();
		if(lIndex >= mSlots.size()) abortOutOfRange(lIndex, mSlots.size());
		return mSlots[lIndex].mValue;
	}

	//! \return Slot of the calling thread (const version), range checked as local().
	const T& local() const
	{
		const unsigned int lIndex = getThreadIndex();
		if(lIndex >= mSlots.size()) abortOutOfRange(lIndex, mSlots.size());
		return mSlots[lIndex].mValue;
	}

	//! \return Slot \c inIndex.
	T& operator[](unsigned int inIndex)
	{
		Beagle_AssertM(inIndex < mSlots.size());
		return mSlots[inIndex].mValue;
	}

	//! \return Slot \c inIndex (const version).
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

	static unsigned int getThreadIndex()
	{
#ifdef BEAGLE_HAVE_OPENMP
		return omp_get_thread_num();
#else // BEAGLE_HAVE_OPENMP
		return 0;
#endif // BEAGLE_HAVE_OPENMP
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
