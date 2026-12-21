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
 *  \file   Beagle/Core/Vivarium.hpp
 *  \brief  Definition of the class Vivarium.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Vivarium, the whole population of an evolution, and the
 *  documentation group Pop of the population classes.
 */

/*!
 *  \defgroup Pop Population
 *  \ingroup Core
 *  \brief Components of the population, part of the Core library.
 *
 *  The population of an evolution is organized in four nested layers, each a
 *  bag (a vector of handles, Beagle::ContainerT) of the layer below:
 *  \verbatim
    Vivarium              the whole population: a bag of demes
      Deme                a sub-population: a bag of individuals
        Individual        a solution: a bag of genotypes
          Genotype        one part of the genome (bit string, tree, vector...)
    \endverbatim
 *
 *  Beagle::Vivarium holds the whole population of one evolution. Its demes,
 *  Beagle::Deme, are sub-populations that evolve separately: the evolver applies
 *  its operators to each deme in turn, and individuals move between demes only
 *  through migration operators. The number of demes and their sizes come from
 *  the register key `ec.pop.size`, an array with one size per deme.
 *
 *  A Beagle::Individual is a bag of genotypes plus a fitness. The genotype,
 *  derived from the abstract Beagle::Genotype, is the representation that the
 *  EC library in use defines: a bit string, an integer or float vector, a GP
 *  tree. Most individuals hold one genotype; GP individuals hold one tree for
 *  the main program and one per automatically defined function.
 *
 *  The vivarium, the demes and the individuals also hold **members**,
 *  Beagle::Member objects stored by name for the data that belong to the layer as
 *  a whole: the statistics (Beagle::Stats), the hall-of-fame of the best
 *  individuals found so far (Beagle::HallOfFame), migration buffers on demes.
 *  The members and the population are written together in milestones and read
 *  back on a restart.
 *
 *  \sa Beagle::Vivarium, Beagle::Deme, Beagle::Individual, Beagle::Genotype,
 *      Beagle::Member
 */


#ifndef Beagle_Core_Vivarium_hpp
#define Beagle_Core_Vivarium_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Deme.hpp"
#include "Beagle/Core/Member.hpp"
#include "Beagle/Core/MemberMap.hpp"
#include "Beagle/Core/HallOfFame.hpp"


namespace Beagle
{

/*!
 *  \class Vivarium Beagle/Core/Vivarium.hpp "Beagle/Core/Vivarium.hpp"
 *  \brief The whole population of an evolution: a bag of demes and a map of named members.
 *  \ingroup Core
 *  \ingroup Pop
 *
 *  The vivarium is the top layer of the population (see the group Pop). It is a
 *  Beagle::Deme::Bag, so its demes are accessed as the elements of a vector of
 *  Beagle::Deme handles, and it holds a map of **members**, Beagle::Member
 *  objects stored under their name, for the data that cover all demes. The
 *  members in the shipped code are:
 *  | Name | Class | Added by |
 *  |---|---|---|
 *  | `Stats` | Beagle::Stats | the evaluation operators, on deme 0, to count the evaluations, and Beagle::EC::StatsCalculateOp, once the statistics of every deme are computed |
 *  | `HallOfFame` | Beagle::HallOfFame | the evaluation operators, when `ec.hof.vivasize` is not 0 (default 1); replaced by a Beagle::EMO::ParetoFrontHOF by Beagle::EMO::ParetoFrontCalculateOp |
 *  getStats(), getHallOfFame() and getMember() look a member up by name and
 *  return a NULL handle when it is absent; addMember() and removeMember() change
 *  the map. Member names are unique.
 *
 *  \par Life cycle
 *  The program creates the vivarium, empty, and gives it to
 *  Beagle::Evolver::evolve(). The evolver then either fills it with one deme per
 *  entry of `ec.pop.size`, each allocated by the factory under the concept
 *  `Deme`, or, on a restart (`-OBrestart=`), reads it from the milestone with
 *  readWithContext(). The context gives operators the vivarium
 *  (Beagle::Context::getVivarium()) together with the deme being processed.
 *
 *  \par XML
 *  A vivarium is written as a `<Vivarium>` element with a `type` attribute,
 *  its members, each in an element named after the member and carrying the
 *  member's `type`, in alphabetical order of the names, then a `<Population>`
 *  element with a `size` attribute (the number of demes) and one `<Deme>`
 *  element per deme:
 *  \code{.xml}
 *  <Vivarium type="Vivarium">
 *    <HallOfFame type="HallOfFame" size="1">...</HallOfFame>
 *    <Stats type="Stats" id="vivarium" generation="5" popsize="100">...</Stats>
 *    <Population size="1">
 *      <Deme type="Deme">...</Deme>
 *    </Population>
 *  </Vivarium>
 *  \endcode
 *  readWithContext() replaces the whole member map by the members found in the
 *  element, then the demes by those of `<Population>`. A missing `type`
 *  attribute makes the reader use the factory's concept allocator (the member's
 *  name, or `Deme`). The `size` attribute of `<Population>` is not checked on
 *  reading. The context-free read() is not available and throws.
 *
 *  \sa Beagle::Deme, Beagle::Evolver, Beagle::Member, Beagle::Stats,
 *      Beagle::HallOfFame
 */
class Vivarium : public Beagle::Deme::Bag
{

public:

	//! Vivarium allocator type.
	typedef AllocatorT<Vivarium, Beagle::Deme::Bag::Alloc> Alloc;
	//! Vivarium handle type.
	typedef PointerT<Vivarium, Beagle::Deme::Bag::Handle> Handle;
	//! Vivarium bag type.
	typedef ContainerT<Vivarium, Beagle::Deme::Bag::Bag> Bag;

	explicit Vivarium(unsigned int inN = 0, Deme::Handle inModel = NULL);
	//! Destructor.
	virtual ~Vivarium()
	{ }

	virtual void               addMember(Member::Handle inMember);
	virtual void               copy(const Vivarium& inOriginal, System& ioSystem);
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
	 *  \brief Returns the vivarium's hall-of-fame, the member named `HallOfFame`.
	 *  \return Handle to the hall-of-fame, or a NULL handle if the vivarium has none.
	 */
	inline const HallOfFame::Handle getHallOfFame() const
	{
		Beagle_StackTraceBeginM();
		static const std::string  lKey("HallOfFame");
		MemberMap::const_iterator lIterMap = mMemberMap.find(lKey);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<HallOfFame>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the vivarium's hall-of-fame, the member named `HallOfFame`.
	 *  \return Handle to the hall-of-fame, or a NULL handle if the vivarium has none.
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
	 *  \brief Returns the member stored under a name.
	 *  \param inName Name of the member.
	 *  \return Handle to the member, or a NULL handle if there is no member of that name.
	 */
	inline const Member::Handle getMember(const std::string& inName) const
	{
		Beagle_StackTraceBeginM();
		MemberMap::const_iterator lIterMap = mMemberMap.find(inName);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Member>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the member stored under a name.
	 *  \param inName Name of the member.
	 *  \return Handle to the member, or a NULL handle if there is no member of that name.
	 */
	inline Member::Handle getMember(const std::string& inName)
	{
		Beagle_StackTraceBeginM();
		MemberMap::iterator lIterMap = mMemberMap.find(inName);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Member>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the vivarium's statistics, the member named `Stats`.
	 *  \return Handle to the statistics, or a NULL handle if the vivarium has none.
	 */
	inline const Stats::Handle getStats() const
	{
		Beagle_StackTraceBeginM();
		static const std::string  lKey("Stats");
		MemberMap::const_iterator lIterMap = mMemberMap.find(lKey);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Stats>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the vivarium's statistics, the member named `Stats`.
	 *  \return Handle to the statistics, or a NULL handle if the vivarium has none.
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

	MemberMap mMemberMap;     //!< Members of the vivarium, by name.

public:

	virtual void read(Beagle::XML::ConstIterator inIter);    // Undefined!
};

}

#endif // Beagle_Core_Vivarium_hpp
