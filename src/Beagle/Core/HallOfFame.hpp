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
 *  \file   Beagle/Core/HallOfFame.hpp
 *  \brief  Definition of the class HallOfFame.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::HallOfFame, the copies of the best individuals of a run.
 */

#ifndef Beagle_Core_HallOfFame_hpp
#define Beagle_Core_HallOfFame_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/Member.hpp"
#include "Beagle/Core/Logger.hpp"


namespace Beagle
{

/*!
 *  \class HallOfFame Beagle/Core/HallOfFame.hpp "Beagle/Core/HallOfFame.hpp"
 *  \brief Hall-of-fame: copies of the best distinct individuals seen during a run.
 *  \ingroup Core
 *  \ingroup Pop
 *
 *  A hall-of-fame keeps copies of the best individuals met so far, each with the
 *  generation and the deme index at which it entered. It does not take part in
 *  the evolution: selection and replacement never see it. It is a member of a
 *  deme or of the vivarium (named `HallOfFame`, Beagle::Deme::getHallOfFame(),
 *  Beagle::Vivarium::getHallOfFame()), created by Beagle::EvaluationOp the first
 *  time it updates it, and written in milestones and in the log at the end of the
 *  run.
 *
 *  \par Algorithm
 *  Entries are compared by the fitness of their individuals
 *  (Beagle::Individual::isLess()). Each update first rearranges the entries
 *  into a binary heap whose top, operator[](0), is the worst entry, so that it
 *  can be replaced quickly, and leaves them as such a heap. After readWithContext()
 *  or copy() they are in the order read or copied (best first for a file written
 *  by writeContent()). Call sort() first to read them from best to worst. An
 *  update with a target size \e n:
 *  1. with \e n = 0, empties the hall-of-fame;
 *  2. removes the worst entries while there are more than \e n
 *     (updateWithIndividual() removes them after considering its candidate);
 *  3. takes candidates from best to worst (updateWithDeme(): every individual of
 *     the deme; updateWithIndividual(): the one individual) and adds a copy of each
 *     one that is not identical to an entry (Beagle::Individual::isIdentical(): same
 *     fitness and equal genotypes), while there are fewer than \e n entries;
 *  4. once full, replaces the worst entry with each next candidate that is strictly
 *     better and not identical to an entry, and stops at the first candidate that
 *     is not better than the worst entry.
 *
 *  The update returns whether the hall-of-fame changed. An individual without
 *  fitness is never better than another.
 *
 *  \par Register parameters
 *  The sizes are registered by Beagle::EvaluationOp: `ec.hof.vivasize` (UInt,
 *  default 1) for the vivarium's hall-of-fame and `ec.hof.demesize` (UInt,
 *  default 0: no deme hall-of-fame) for one per deme.
 *
 *  \par XML
 *  The element has the member's name and type, the attribute `size`, and one
 *  `Member` element per entry, written from best to worst, each with its
 *  generation and deme index and the individual:
 *  \code{.xml}
 *  <HallOfFame type="HallOfFame" size="1">
 *    <Member generation="49" deme="0">
 *      <Individual type="Individual">...</Individual>
 *    </Member>
 *  </HallOfFame>
 *  \endcode
 *  When reading, `generation` and `deme` default to 0, `size` is ignored, and a
 *  `Member` without an `Individual` first child is skipped.
 *
 *  \par Threading and life cycle
 *  The hall-of-fame has no lock. Beagle::EvaluationOp updates it from one
 *  thread: with updateWithDeme() after the (possibly parallel) evaluation of a
 *  deme in operate(), or with updateWithIndividual() after each individual it
 *  evaluates as a breeder.
 *
 *  \sa Beagle::EvaluationOp, Beagle::EMO::ParetoFrontHOF
 */
class HallOfFame : public Member
{

public:

	/*!
	 *  \struct Entry Beagle/Core/HallOfFame.hpp "Beagle/Core/HallOfFame.hpp"
	 *  \brief One entry of a hall-of-fame: a copy of an individual, with when and where it entered.
	 *  \ingroup Core
	 *  \ingroup Pop
	 *
	 *  The comparison operators compare the fitness of the individuals; both handles
	 *  must be non-NULL (checked in Debug builds).
	 */
	struct Entry
	{
		Individual::Handle mIndividual;    //!< Copy of the individual.
		unsigned int       mGeneration;    //!< Generation at which it entered the hall-of-fame.
		unsigned int       mDemeIndex;     //!< Index of the deme it came from.

		Entry(Individual::Handle inIndividual = NULL,
		      unsigned int       inGeneration = 0,
		      unsigned int       inDemeIndex = 0);
		bool operator==(const HallOfFame::Entry& inRightEntry) const;
		bool operator<(const HallOfFame::Entry& inRightEntry) const;
		bool operator>(const HallOfFame::Entry& inRightEntry) const;
	};

	//! HallOfFame allocator type.
	typedef AllocatorT<HallOfFame, Member::Alloc> Alloc;
	//! HallOfFame handle type.
	typedef PointerT<HallOfFame, Member::Handle> Handle;
	//! HallOfFame bag type.
	typedef ContainerT<HallOfFame, Member::Bag> Bag;

	explicit HallOfFame(unsigned int inN = 0);
	explicit HallOfFame(unsigned int inN, const HallOfFame::Entry& inModel);
	//! Destructor.
	virtual ~HallOfFame()
	{ }

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual const std::string& getName() const;
	virtual const std::string& getType() const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	void                       sort();
	virtual bool               updateWithDeme(unsigned int inSizeHOF, const Deme& inDeme, Context& ioContext);
	virtual bool               updateWithIndividual(unsigned int inSizeHOF, const Individual& inIndividual, Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the entry at index \p inN.
	 *  \param inN Index of the entry, smaller than size() (checked in Debug builds).
	 *  \return Constant reference to the entry.
	 *
	 *  After an update, index 0 holds the worst entry and the others have no
	 *  particular order; call sort() first to read the entries from best to worst.
	 */
	inline const HallOfFame::Entry& operator[](unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(mEntries.size()) - 1);
		return mEntries[inN];
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the entry at index \p inN.
	 *  \param inN Index of the entry, smaller than size() (checked in Debug builds).
	 *  \return Reference to the entry; see the const version for the order.
	 */
	inline HallOfFame::Entry& operator[](unsigned int inN)
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(mEntries.size()) - 1);
		return mEntries[inN];
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Removes every entry.
	 */
	inline void clear()
	{
		Beagle_StackTraceBeginM();
		mEntries.clear();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of entries.
	 *  \return Number of entries.
	 */
	inline unsigned int size() const
	{
		Beagle_StackTraceBeginM();
		return mEntries.size();
		Beagle_StackTraceEndM();
	}

protected:

	std::vector<HallOfFame::Entry> mEntries;   //!< Entries; a heap with the worst on top after each update (see the class description).
};

}


#endif // Beagle_Core_HallOfFame_hpp
