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
 *  \file   Beagle/Core/Individual.hpp
 *  \brief  Definition of the class Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Individual, a bag of genotypes with a fitness and named members.
 */

#ifndef Beagle_Core_Individual_hpp
#define Beagle_Core_Individual_hpp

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
#include "Beagle/Core/Fitness.hpp"
#include "Beagle/Core/Member.hpp"
#include "Beagle/Core/MemberMap.hpp"


namespace Beagle
{

// Forward declaration
class IndividualBag;
class System;

/*!
 *  \class Individual Beagle/Core/Individual.hpp "Beagle/Core/Individual.hpp"
 *  \brief An individual: a bag of genotypes, a fitness and a map of named members.
 *  \ingroup Core
 *  \ingroup Pop
 *
 *  An individual is a candidate solution. It is a container of
 *  Beagle::Genotype handles (most representations use one genotype; GP uses one
 *  tree per program and ADF), together with:
 *  - a fitness (Beagle::Fitness), NULL until the individual is first evaluated,
 *    and marked invalid by the variation operators that change it;
 *  - a map of named members (Beagle::Member) that other components attach to it,
 *    for example the Beagle::HistoryID of the history mechanism.
 *
 *  Demes (Beagle::Deme) are bags of individuals; the GP library derives
 *  Beagle::GP::Individual from this class.
 *
 *  \par Comparison
 *  isLess() and isEqual(), and through them the operators `<` and `==` of
 *  Beagle::Object, compare the fitnesses only. An individual without fitness is
 *  never less than another, and equal only to another without fitness.
 *  isIdentical() also requires equal genotypes; the hall-of-fame uses it to keep
 *  distinct individuals.
 *
 *  \par Copy
 *  copy() makes a deep copy: each member, the fitness and each genotype of the
 *  original is copied into a part of this individual. A part is allocated anew
 *  through the factory, by the type name of the original part, unless this
 *  individual already has a part at that place of the same type, held by
 *  nothing else, whose Beagle::Member::canCopyInPlace() is true: that part is
 *  then overwritten in place (a genotype keeps the capacity of its storage).
 *  The members are always allocated anew. The members are copied as they are,
 *  so a copy keeps the Beagle::HistoryID of its original.
 *
 *  \par Recycling
 *  The replacement strategies keep the individuals they replace, when nothing
 *  else holds them, and the breeding loops copy selected individuals into
 *  them instead of allocating new ones (see "Recycled individuals" in
 *  Beagle::ReplacementStrategyOp). isRecyclable() tells whether an individual
 *  may be reused that way.
 *
 *  \par XML
 *  An `Individual` element whose `type` attribute is getType(), holding the
 *  members, then the fitness, then the genotypes:
 *  \code{.xml}
 *  <Individual type="Individual">
 *    <HistoryID type="HistoryID" id="12" var="1"/>
 *    <Fitness type="FitnessSimple" valid="yes">39</Fitness>
 *    <Genotype type="BitStr-BitString" size="4">0110</Genotype>
 *  </Individual>
 *  \endcode
 *  A NULL fitness is written `<Fitness valid="no"/>`. When reading, the children
 *  are dispatched by tag name: `Fitness` and `Genotype` elements as described in
 *  readFitness() and readGenotypes(), and every other element as a member named
 *  after its tag (readMembers()); a missing `type` attribute is resolved through
 *  the factory concept of the same name (`Fitness`, `Genotype`, or the member's
 *  name). read() is not available: individuals are read with a context.
 *
 *  \sa Beagle::Genotype, Beagle::Fitness, Beagle::Member, Beagle::IndividualBag,
 *      Beagle::Deme
 */
class Individual : public Beagle::Genotype::Bag
{

public:

	//! Individual allocator type.
	typedef AllocatorT<Individual, Beagle::Genotype::Bag::Alloc> Alloc;
	//! Individual handle type.
	typedef PointerT<Individual, Beagle::Genotype::Bag::Handle> Handle;
	//! Individual bag type.
	typedef IndividualBag Bag;

	explicit Individual(unsigned int inN = 0, Genotype::Handle inModel = NULL);
	//! Destructor.
	virtual ~Individual()
	{ }

	virtual void               addMember(Member::Handle inMember);
	virtual void               copy(const Individual& inOriginal, System& ioSystem);
	virtual double             getDistanceGenotype(const Individual& inRightIndividual) const;
	virtual double             getDistancePhenotype(const Individual& inRightIndividual) const;
	virtual const std::string& getName() const;
	virtual unsigned int       getSize() const;
	virtual const std::string& getType() const;
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual bool               isIdentical(const Individual& inRightIndividual) const;
	virtual bool               isLess(const Object& inRightObj) const;
	virtual bool               isRecyclable() const;
	virtual bool               readFromFile(std::string inFileName, System& ioSystem);
	virtual void               readFitness(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               readGenotypes(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               readMembers(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual Member::Handle     removeMember(const std::string& inName);
	virtual void               write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writeFitness(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writeGenotypes(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writeMembers(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the fitness of the individual.
	 *  \return Fitness handle, NULL if the individual was never evaluated.
	 */
	inline const Fitness::Handle getFitness() const
	{
		Beagle_StackTraceBeginM();
		return mFitness;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the fitness of the individual.
	 *  \return Fitness handle, NULL if the individual was never evaluated.
	 */
	inline Fitness::Handle getFitness()
	{
		Beagle_StackTraceBeginM();
		return mFitness;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the fitness of the individual without copying its handle.
	 *  \return Fitness object, NULL if the individual was never evaluated.
	 *
	 *  getFitness() returns a copy of the handle, which updates the fitness's
	 *  reference count twice (atomic operations). Loops that only read the
	 *  fitness of many individuals use this instead (since 4.1.0). The pointer is
	 *  valid while the individual keeps that fitness.
	 */
	inline const Fitness* getFitnessPointer() const
	{
		return mFitness.getPointer();
	}

	/*!
	 *  \brief Returns a member of the individual by name.
	 *  \param inName Name of the member, such as "HistoryID".
	 *  \return Handle to the member, or NULL if the individual has no member of that name.
	 */
	inline const Member::Handle getMember(const std::string& inName) const
	{
		Beagle_StackTraceBeginM();
		MemberMap::const_iterator lIterMap = mMemberMap.find(inName);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Member>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns a member of the individual by name.
	 *  \param inName Name of the member, such as "HistoryID".
	 *  \return Handle to the member, or NULL if the individual has no member of that name.
	 */
	inline Member::Handle getMember(const std::string& inName)
	{
		Beagle_StackTraceBeginM();
		MemberMap::const_iterator lIterMap = mMemberMap.find(inName);
		return (lIterMap == mMemberMap.end()) ? NULL : castHandleT<Member>(lIterMap->second);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the fitness of the individual.
	 *  \param inFitness Fitness handle, kept as is (not copied); NULL is allowed.
	 */
	inline void setFitness(Fitness::Handle inFitness)
	{
		Beagle_StackTraceBeginM();
		mFitness = inFitness;
		Beagle_StackTraceEndM();
	}

protected:

	MemberMap       mMemberMap;     //!< Named members of the individual, by name.
	Fitness::Handle mFitness;       //!< Fitness, or NULL before the first evaluation.

public:

	virtual void read(Beagle::XML::ConstIterator inIter);   // Undefined!
};

}

#endif // Beagle_Core_Individual_hpp
