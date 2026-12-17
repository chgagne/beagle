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
 *  \file   Beagle/EC/MigrationBuffer.hpp
 *  \brief  Definition of the class MigrationBuffer.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::MigrationBuffer, the deme member that holds the
 *  individuals in transit between demes.
 */

#ifndef Beagle_EC_MigrationBuffer_hpp
#define Beagle_EC_MigrationBuffer_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{


/*!
 *  \class MigrationBuffer Beagle/EC/MigrationBuffer.hpp "Beagle/EC/MigrationBuffer.hpp"
 *  \brief Deme member holding the emigrants, immigrants and replacement slots of a deme.
 *  \ingroup EC
 *  \ingroup Pop
 *
 *  Migration between the demes of a vivarium (Beagle::EC::MigrationMapOp and
 *  its subclasses) does not move individuals directly from one deme to
 *  another: each deme has a MigrationBuffer, stored as a deme member under the
 *  name `MigrationBuffer`, and the individuals go through the buffers. The
 *  buffers let a deme receive immigrants before or after it has chosen which of
 *  its individuals they replace, and they are saved in milestones, so that a
 *  run restarted from a milestone written in the middle of a migration ends it
 *  like the uninterrupted run.
 *
 *  \par Data layout
 *  A buffer holds three first-in, first-out queues:
 *  | Queue | Content | Filled by | Emptied by |
 *  |---|---|---|---|
 *  | #mEmigrants | Copies of individuals of this deme, waiting to leave. | insertEmigrants() | moveMigrants() |
 *  | #mImmigrants | Individuals that arrived from other demes, waiting for a slot. | moveMigrants() of the source deme's buffer | mergeImmigrantsToDeme() |
 *  | #mReplacedIndices | Indices in this deme of the individuals the next immigrants replace. | insertReplaced() | mergeImmigrantsToDeme() |
 *  The invariant kept by mergeImmigrantsToDeme() is that, after each call on a
 *  non-empty deme, at least one of #mImmigrants and #mReplacedIndices is
 *  empty: an immigrant and a free slot are matched as soon as both exist, in
 *  arrival order.
 *
 *  \par Protocol
 *  When deme \e d migrates, MigrationMapOp::migrate():
 *  -# selects the emigrants and the individuals to replace, two lists of
 *     indices of the same length;
 *  -# calls insertEmigrants() on the buffer of \e d, which appends copies of the
 *     emigrants to #mEmigrants (the originals stay in the deme);
 *  -# calls insertReplaced(), which appends the slots to #mReplacedIndices and
 *     then merges the immigrants already waiting into those slots;
 *  -# calls moveMigrants() once for each destination deme, which moves the
 *     first emigrants of the queue to the destination's #mImmigrants and merges
 *     them at once if the destination has free slots.
 *
 *  Worked example: three demes in a ring (0 to 1, 1 to 2, 2 to 0), two migrants.
 *  The demes are processed in order within a generation; each row shows the
 *  buffers once the deme of the first column has migrated, with \e xk, \e yk
 *  the emigrants of deme \e k and \e ak, \e bk the slots it chose:
 *  \verbatim
    step        deme 0 buffer            deme 1 buffer            deme 2 buffer
    deme 0      slots {a0,b0}            immigrants {x0,y0}       -
    deme 1      slots {a0,b0}            (x0,y0 placed in a1,b1)  immigrants {x1,y1}
    deme 2      (x2,y2 placed in a0,b0)  -                        (x1,y1 placed in a2,b2)
    \endverbatim
 *  Deme 1 receives its immigrants before it chooses its slots, so they wait in
 *  its buffer; deme 0 chooses its slots first, so they wait for the immigrants
 *  of deme 2. Since a migration map must send out as many individuals as each
 *  deme receives (MigrationMapOp::validateMap()), every buffer is empty again
 *  once all the demes have migrated. A milestone written in between, for
 *  example after deme 0 with `ms.write.perdeme`, holds the waiting slots and
 *  immigrants, and readWithContext() reads them back.
 *
 *  The selection operators may choose an index more than once (the default
 *  Beagle::EC::SelectionOp::selectManyIndividuals() draws with replacement), so
 *  the same individual can leave more than once, and the same slot can be
 *  listed twice: the second immigrant placed there then overwrites the first.
 *
 *  \par XML
 *  The buffer is written within its deme's members:
 *  \code{.xml}
 *  <MigrationBuffer type="MigrationBuffer">
 *    <Emigrants/>
 *    <Immigrants>
 *      <Individual type="...">...</Individual>
 *      <Individual type="...">...</Individual>
 *    </Immigrants>
 *    <ReplacedIndices/>
 *  </MigrationBuffer>
 *  \endcode
 *  `ReplacedIndices` holds the indices as comma-separated text, for example
 *  `<ReplacedIndices>4,17</ReplacedIndices>`.
 *
 *  \sa Beagle::EC::MigrationMapOp, Beagle::EC::MigrationOp
 */
class MigrationBuffer : public Beagle::Member
{

public:

	//! MigrationBuffer allocator type.
	typedef Beagle::AllocatorT<MigrationBuffer, Beagle::Member::Alloc> Alloc;
	//! MigrationBuffer handle type.
	typedef Beagle::PointerT<MigrationBuffer, Beagle::Member::Handle> Handle;
	//! MigrationBuffer bag type.
	typedef Beagle::ContainerT<MigrationBuffer, Beagle::Member::Bag> Bag;

	//! Constructs an empty migration buffer.
	MigrationBuffer()
	{ }
	//! Destructor.
	virtual ~MigrationBuffer()
	{ }

	void                       clear();
	virtual void               copy(const Beagle::Member& inOriginal, Beagle::System& ioSystem);
	virtual const std::string& getName() const;
	virtual const std::string& getType() const;
	void                       insertEmigrants(const std::vector<unsigned int>& inEmigrantIndices, Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	void                       insertReplaced(const std::vector<unsigned int>& inReplacedIndices, Beagle::Deme& ioDeme);
	void                       mergeImmigrantsToDeme(Beagle::Deme& ioDeme);
	void                       moveMigrants(unsigned int inNbMigrants, Beagle::Deme& ioDestDeme, Beagle::Context& ioContext);
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Beagle::Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the number of emigrants waiting to leave.
	 *  \return Size of the emigrant queue.
	 */
	inline unsigned int getNumberOfEmigrants() const
	{
		Beagle_StackTraceBeginM();
		return mEmigrants.size();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of immigrants waiting for a slot.
	 *  \return Size of the immigrant queue.
	 */
	inline unsigned int getNumberOfImmigrants() const
	{
		Beagle_StackTraceBeginM();
		return mImmigrants.size();
		Beagle_StackTraceEndM();
	}

protected:

	std::deque<Beagle::Individual::Handle> mEmigrants;         //!< Copies of this deme's individuals waiting to leave, in order.
	std::deque<Beagle::Individual::Handle> mImmigrants;        //!< Individuals from other demes waiting for a slot, in arrival order.
	std::deque<unsigned int>               mReplacedIndices;   //!< Indices in this deme of the slots waiting for an immigrant.
};

}

}

#endif // Beagle_EC_MigrationBuffer_hpp
