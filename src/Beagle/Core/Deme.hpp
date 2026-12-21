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
 *  \file   Beagle/Core/Deme.hpp
 *  \brief  Definition of the class Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Deme, a sub-population: a bag of individuals with named
 *  members such as its statistics and hall-of-fame.
 */

#ifndef Beagle_Core_Deme_hpp
#define Beagle_Core_Deme_hpp

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Genotype.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/Member.hpp"
#include "Beagle/Core/MemberMap.hpp"
#include "Beagle/Core/HallOfFame.hpp"
#include "Beagle/Core/IndividualBag.hpp"


namespace Beagle
{

/*!
 *  \class Deme Beagle/Core/Deme.hpp "Beagle/Core/Deme.hpp"
 *  \brief Sub-population: a bag of individuals and a map of named members.
 *  \ingroup Core
 *  \ingroup Pop
 *
 *  The population of an evolution, Beagle::Vivarium, is a bag of demes. Each
 *  deme evolves as a separate sub-population: the evolver applies its operators
 *  to each deme in turn, with the context's deme handle and index set to that
 *  deme, and individuals move between demes only through migration operators.
 *  A run with one deme (the default `ec.pop.size`) has a vivarium of one deme.
 *
 *  A Deme is a Beagle::IndividualBag, so its individuals are accessed as the
 *  elements of a vector of Beagle::Individual handles. In addition it holds a
 *  map of **members**, Beagle::Member objects stored under their name, for the
 *  data that belong to the deme as a whole. The members in the shipped code are:
 *  | Name | Class | Added by |
 *  |---|---|---|
 *  | `Stats` | Beagle::Stats | the evaluation operators (which keep the evaluation counts in it) and the statistics operators, whichever runs first |
 *  | `HallOfFame` | Beagle::HallOfFame | the evaluation operators, when `ec.hof.demesize` is not 0 |
 *  | `MigrationBuffer` | Beagle::EC::MigrationBuffer | the migration operators, on the demes that send and on those that receive migrants |
 *  getStats(), getHallOfFame() and getMember() look a member up by name and
 *  return a NULL handle when it is absent; addMember() and removeMember() change
 *  the map. Member names are unique within a deme.
 *
 *  Demes are allocated by the Beagle::Factory under the concept `Deme` (the
 *  evolver does this when it creates the vivarium), empty; the initialization
 *  operator then fills them with individuals.
 *
 *  \par XML
 *  A deme is written as a `<Deme>` element with a `type` attribute (the
 *  allocator name, `Deme`), its members, each in an element named after the
 *  member and carrying the member's `type`, in alphabetical order of the names,
 *  then a `<Population>` element with a `size` attribute and one
 *  `<Individual>` element per individual:
 *  \code{.xml}
 *  <Deme type="Deme">
 *    <Stats type="Stats" id="deme0" generation="5" popsize="100">...</Stats>
 *    <Population size="100">
 *      <Individual type="Individual">...</Individual>
 *      ...
 *    </Population>
 *  </Deme>
 *  \endcode
 *  Reading (readWithContext()) replaces the whole member map by the members
 *  found in the element, then the individuals by those of `<Population>`. In
 *  both cases a missing `type` attribute makes the reader use the factory's
 *  concept allocator (the member's name, or `Individual`). The `size`
 *  attribute of `<Population>` is not checked on reading.
 *
 *  \sa Beagle::Vivarium, Beagle::Individual, Beagle::Member, Beagle::Stats,
 *      Beagle::HallOfFame
 */
class Deme : public Beagle::Individual::Bag
{

public:

	//! Deme allocator type.
	typedef AllocatorT<Deme, Individual::Bag::Alloc> Alloc;
	//! Deme handle type.
	typedef PointerT<Deme, Individual::Bag::Handle> Handle;
	//! Deme mixed bag type.
	typedef ContainerT<Deme, Individual::Bag::Bag> Bag;

	explicit Deme(unsigned int inN = 0, Individual::Handle inModel = NULL);
	//! Destructor.
	virtual ~Deme()
	{ }

	virtual void               addMember(Member::Handle inMember);
	virtual void               copy(const Deme& inOriginal, System& ioSystem);
	virtual const std::string& getName() const;
	virtual const std::string& getType() const;
	virtual void               readMembers(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               readPopulation(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual Member::Handle     removeMember(const std::string& inName);
	virtual void               write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writeMembers(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writePopulation(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the deme's hall-of-fame, the member named `HallOfFame`.
	 *  \return Reference to the deme's handle to the hall-of-fame, or to a NULL
	 *    handle if the deme has none; valid until the member is removed or
	 *    replaced. A reference rather than a copy, so that the breeding threads
	 *    that read it do not write its reference count.
	 */
	inline const HallOfFame::Handle& getHallOfFame() const
	{
		Beagle_StackTraceBeginM();
		static const HallOfFame::Handle lNull;
		static const std::string        lKey("HallOfFame");
		MemberMap::const_iterator       lIterMap = mMemberMap.find(lKey);
		return (lIterMap == mMemberMap.end()) ? lNull : castHandleT<HallOfFame>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the deme's hall-of-fame, the member named `HallOfFame`.
	 *  \return Handle to the hall-of-fame, a NULL handle if the deme has none.
	 */
	inline HallOfFame::Handle getHallOfFame()
	{
		Beagle_StackTraceBeginM();
		static const std::string  lKey("HallOfFame");
		MemberMap::const_iterator lIterMap = mMemberMap.find(lKey);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<HallOfFame>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the member of a given name.
	 *  \param inName Name of the member.
	 *  \return Handle to the member, a NULL handle if the deme has no member of
	 *    that name.
	 */
	inline const Member::Handle getMember(const std::string& inName) const
	{
		Beagle_StackTraceBeginM();
		MemberMap::const_iterator lIterMap = mMemberMap.find(inName);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Member>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the member of a given name.
	 *  \param inName Name of the member.
	 *  \return Handle to the member, a NULL handle if the deme has no member of
	 *    that name.
	 */
	inline Member::Handle getMember(const std::string& inName)
	{
		Beagle_StackTraceBeginM();
		MemberMap::iterator lIterMap = mMemberMap.find(inName);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Member>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the deme's statistics, the member named `Stats`.
	 *  \return Reference to the deme's handle to the statistics, or to a NULL
	 *    handle if the deme has none; valid until the member is removed or
	 *    replaced. A reference rather than a copy, so that the breeding threads
	 *    that read it do not write its reference count.
	 */
	inline const Stats::Handle& getStats() const
	{
		Beagle_StackTraceBeginM();
		static const Stats::Handle lNull;
		static const std::string   lKey("Stats");
		MemberMap::const_iterator  lIterMap = mMemberMap.find(lKey);
		return (lIterMap == mMemberMap.end()) ? lNull : castHandleT<Stats>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the deme's statistics, the member named `Stats`.
	 *  \return Handle to the statistics, a NULL handle if the deme has none.
	 */
	inline Stats::Handle getStats()
	{
		Beagle_StackTraceBeginM();
		static const std::string lKey("Stats");
		MemberMap::iterator      lIterMap = mMemberMap.find(lKey);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Stats>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

protected:

	MemberMap mMemberMap;     //!< Members of the deme, by name.

private:

	/*!
	 *  \brief Spare individuals of the deme: individuals replaced by a
	 *    replacement strategy, kept to be overwritten by the copies of a later
	 *    breeding loop (see "Recycled individuals" in
	 *    Beagle::ReplacementStrategyOp).
	 *
	 *  Not part of the deme's value: never read or written, not copied (a copy or
	 *  an assignment of a deme starts with no spares). Every spare is held by
	 *  this store only.
	 */
	struct SpareIndividuals
	{
		Individual::Bag mIndividuals;  //!< The spares, each held by nothing else.
		unsigned int    mDemand = 0;   //!< Number of spares the last breeding loop of the deme asked for; recycling keeps at most that many.

		//! Constructs an empty store.
		SpareIndividuals() = default;
		//! Constructs an empty store: spares are not copied with the deme.
		SpareIndividuals(const SpareIndividuals&)
		{ }
		/*!
		 *  \brief Frees the spares above mDemand, so that the store never holds
		 *    more than its last breeding loop asked for.
		 */
		void trim()
		{
			if(mIndividuals.size() > mDemand) mIndividuals.resize(mDemand);
		}
		/*!
		 *  \brief Empties the store: spares are not copied with the deme.
		 *  \return This store.
		 */
		SpareIndividuals& operator=(const SpareIndividuals&)
		{
			mIndividuals.clear();
			mDemand = 0;
			return *this;
		}
	};

	SpareIndividuals mSpares;  //!< Spare individuals of the breeding loops; see SpareIndividuals.

	// The breeding loops and replacement strategies feed and use the spares.
	friend class BreederOp;
	friend class ReplacementStrategyOp;

public:

	virtual void read(Beagle::XML::ConstIterator inIter);   // Undefined!
};

}

#endif // Beagle_Core_Deme_hpp
