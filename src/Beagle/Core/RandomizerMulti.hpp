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

#ifndef Beagle_Core_RandomizerMulti_hpp
#define Beagle_Core_RandomizerMulti_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ULong.hpp"
#include "Beagle/Core/Randomizer.hpp"

/*!
 *  \file   Beagle/Core/RandomizerMulti.hpp
 *  \brief  Definition of the class RandomizerMulti.
 *	\author Felix-Antoine Fortin
 *	\author Francois-Michel De Rainville
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::RandomizerMulti, the component that holds one randomizer per
 *  OpenMP thread. It is included (by Beagle/Core.hpp) and installed only when
 *  the library is built with OpenMP.
 */

namespace Beagle
{

/*!
 *  \class RandomizerMulti Beagle/Core/RandomizerMulti.hpp "Beagle/Core/RandomizerMulti.hpp"
 *  \brief One Beagle::Randomizer per OpenMP thread, seeded from `ec.rand.seed`.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  In a build with OpenMP (BEAGLE_OMP_MODE STATIC or DYNAMIC), the system's
 *  randomizer component is a RandomizerMulti, named "RandomizerMulti", in
 *  place of a plain Randomizer. It holds a bag of randomizers, one per thread
 *  of the parallel regions, and Beagle::System::getRandomizer() returns
 *  \c (*this)[thread number], so that each thread draws from its own
 *  generator and no draw needs a lock. The thread count is
 *  Beagle::OpenMP::getMaxNumThreads().
 *
 *  \par Seeding
 *  `ec.rand.seed` holds either one value or one value per thread:
 *  - One value \f$s\f$: thread 0 gets \f$s\f$ and thread \f$i > 0\f$ gets
 *    Beagle::deriveThreadSeed(\f$s\f$, \f$i\f$), a SplitMix64 hash of
 *    \f$s + i \gamma\f$ (\f$\gamma\f$ = 0x9E3779B97F4A7C15) cut to 32 bits. One
 *    seed thus fixes every thread's sequence, and a one-thread run draws the
 *    same numbers as a build without OpenMP. If \f$s\f$ is 0, one seed is drawn
 *    first (Randomizer::drawSeed()) and written back to the register.
 *  - One value per thread: thread \f$i\f$ gets value \f$i\f$ as given; each 0 is
 *    replaced by a drawn seed, written back.
 *  Any other number of values stops the run. For example, with
 *  `-OBec.rand.seed=5` and 4 threads, the log shows "Randomizer seeds used: 5,
 *  2743714650, 2476160760, 275497287"; a run given those four values as a list
 *  draws the same numbers. Thread 0 uses only the low 32 bits
 *  of its seed, while the derivation mixes all 64. Runs are reproducible for a
 *  given seed and thread count in STATIC mode only; see Beagle::OpenMP.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.rand.seed` | ULongArray | 0 (one value) | One seed, from which every thread's seed is derived, or one seed per thread; 0 draws a seed. |
 *  The per-thread randomizers do not register anything.
 *
 *  \par XML
 *  Once initialized, the component writes the randomizer of each thread, in
 *  thread order (see Beagle::Randomizer for their format); before init() it
 *  writes an empty element.
 *  \code{.xml}
 *  <RandomizerMulti>
 *    <Randomizer seed="5">...</Randomizer>
 *    <Randomizer seed="2743714650">...</Randomizer>
 *  </RandomizerMulti>
 *  \endcode
 *
 *  \par Restarts
 *  Reading the element from a milestone (`-OBrestart`) restores every
 *  thread's randomizer, seed and state. The milestone must have as many
 *  randomizers as the run has threads: readWithSystem() checks it against the
 *  thread count at that moment, and init() checks it again, since a thread
 *  count given on the command line after `-OBrestart` is applied after the
 *  milestone is read. Both stop the run with a message that names the count
 *  to use. init() then computes the seeds as above; each restored randomizer
 *  whose seed matches keeps its state (Randomizer::initWithSeed()), so the run
 *  continues each thread's sequence.
 *
 *  \par Threading and life cycle
 *  registerParams(), readWithSystem(), init() and write() run in the main
 *  thread, outside parallel regions; init() is called by
 *  Beagle::System::initComponents() after Beagle::OpenMP::init(). Inside a
 *  parallel region, each thread uses only the randomizer of its own index.
 *
 *  \sa Beagle::Randomizer, Beagle::OpenMP, Beagle::deriveThreadSeed
 */
class RandomizerMulti : public Beagle::Component
{
public:
	//! RandomizerMulti allocator type.
	typedef AllocatorT<RandomizerMulti, Component::Alloc>
		Alloc;
	//! RandomizerMulti handle type.
	typedef PointerT<RandomizerMulti, Component::Handle>
		Handle;
	//! RandomizerMulti bag type.
	typedef ContainerT<RandomizerMulti, Component::Bag>
		Bag;

	RandomizerMulti(Randomizer::Bag::Handle inRandomizers = 0);
	//! Destructor.
	virtual ~RandomizerMulti() { }

	/*!
	 *  \brief Returns the randomizer of a thread.
	 *  \param inIndex Thread number; not checked.
	 *  \return Handle to the randomizer of thread \p inIndex.
	 */
	inline Randomizer::Handle operator[](unsigned int inIndex)
	{
		return (*mRandomizers)[inIndex];
	}

	/*!
	 *  \brief Returns the randomizer of a thread (const version).
	 *  \param inIndex Thread number; not checked.
	 *  \return Constant handle to the randomizer of thread \p inIndex.
	 */
	inline const Randomizer::Handle operator[](unsigned int inIndex) const
	{
		return (*mRandomizers)[inIndex];
	}

	/*!
	 *  \brief Returns the number of randomizers (one per thread once init() has run).
	 *  \return The number of randomizers; 0 before init() when none were given.
	 */
	inline unsigned int size() const
	{
		return (mRandomizers.getPointer() == NULL) ? 0 : mRandomizers->size();
	}

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:
	ULongArray::Handle      mRegisteredSeed;   //!< Value of `ec.rand.seed`: one seed, or one per thread.
	Randomizer::Bag::Handle mRandomizers;   //!< Randomizers, one per thread once init() has run.
	unsigned int            mRestoredCount;            //!< Number of randomizers read from a milestone (0: none read).
};

}

#endif // Beagle_Core_RandomizerMulti
