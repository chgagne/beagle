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
 *  \file   Beagle/Core/Factory.hpp
 *  \brief  Definition of the class Factory.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Factory, the System component that allocates objects by
 *  type name and maps concepts to the types that implement them.
 */

#ifndef Beagle_Core_Factory_hpp
#define Beagle_Core_Factory_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/HashString.hpp"

#ifdef BEAGLE_HAVE_STDTR1_UNORDEREDMAP
#include <tr1/unordered_map>
#else
#ifdef BEAGLE_HAVE_STD_UNORDEREDMAP
#include <unordered_map>
#endif // BEAGLE_HAVE_STD_UNORDEREDMAP
#endif //BEAGLE_HAVE_STDTR1_UNORDEREDMAP


namespace Beagle
{

/*!
 *  \class Factory Beagle/Core/Factory.hpp "Beagle/Core/Factory.hpp"
 *  \brief Allocates objects by type name, and maps concepts to the types that
 *    implement them.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  Open BEAGLE builds most of its objects from names found in configuration
 *  files and milestones: the operators of an evolver, the type of a fitness,
 *  a genotype or a deme. The factory makes this possible. It holds three tables:
 *  - the **allocators**, by type name: each name maps to a Beagle::Allocator
 *    that can allocate, clone and copy objects of one class. A class is
 *    usually inserted under its full name and aliased to a short one, both
 *    names sharing the same allocator object:
 *    \code
 *    lFactory.insertAllocator("Beagle::EC::SelectTournamentOp", new EC::SelectTournamentOp::Alloc);
 *    lFactory.aliasAllocator("Beagle::EC::SelectTournamentOp", "SelectTournamentOp");
 *    \endcode
 *  - the **concepts**: a concept is a role (`Fitness`, `Individual`, `Deme`,
 *    `Context`, `EvaluationOp`, `Algorithm`...) mapped to the name of the type
 *    that fills it in this run. Code that needs, say, a new fitness asks for
 *    getConceptAllocator("Fitness") instead of naming a class, so the same code
 *    works with Beagle::FitnessSimple or a multiobjective fitness depending on
 *    the packages added and the configuration;
 *  - the **legacy and removed names**: names used before Open BEAGLE 4.0. A
 *    legacy name (aliasLegacyAllocator()) resolves to its current name, with a
 *    deprecation message logged once per process; a removed name (markRemoved())
 *    makes any lookup throw an exception that gives the reason.
 *
 *  The tables are filled by the packages (their
 *  Beagle::PackageAbstract::configure(), called when a package is added to the
 *  System with Beagle::System::addPackage()) and by the program (for example
 *  Beagle::System::setEvaluationOp() inserts the evaluation operator and sets
 *  the `EvaluationOp` concept). The configuration file can change the concepts,
 *  but not the allocators.
 *
 *  \par Name lookup
 *  getAllocator() looks a name up in the allocator table first; a name not
 *  found there goes through resolveTypeName(), which translates a legacy name
 *  into its current name, throws Beagle::RunTimeException for a removed name and
 *  returns any other name unchanged; the allocator of the translated name, or
 *  NULL, is returned. setConcept() stores the translated name, so a concept
 *  never refers to a legacy name.
 *  findAllocator() gives the same allocator as a plain pointer, through a small
 *  per-thread cache, for the loops that copy individuals: it writes no
 *  reference count. The cache is keyed on a version of the tables (the stamp)
 *  that every change to them renews; a subclass that writes the protected
 *  tables directly calls invalidateLookups().
 *
 *  \par XML
 *  The factory is the `Factory` component of the System, so it is the
 *  `<Factory>` element inside `<System>` in configuration files and milestones.
 *  Only the concepts are read and written, one `<Concept>` element each, with
 *  the required attributes `name` and `type`; they are written in alphabetical
 *  order of the concept names:
 *  \code{.xml}
 *  <System>
 *    <Factory>
 *      <Concept name="Algorithm" type="AlgoSequential"/>
 *      <Concept name="Fitness" type="FitnessSimple"/>
 *      ...
 *    </Factory>
 *  </System>
 *  \endcode
 *  Reading sets each concept found and leaves the others as they are.
 *
 *  \par Threading and life cycle
 *  The tables are filled while the System is built and configured, before the
 *  evolution starts; during the run they are only read, which several threads
 *  may do at once. The only shared state written during lookups is the set of
 *  legacy names already reported, which is protected by a mutex.
 *
 *  \sa Beagle::Allocator, Beagle::System, Beagle::PackageAbstract
 */
class Factory : public Component
{

public:

	//! Factory allocator type.
	typedef AllocatorT<Factory, Component::Alloc>
		Alloc;
	//! Factory handle type.
	typedef PointerT<Factory, Component::Handle>
		Handle;
	//! Factory bag type.
	typedef ContainerT<Factory, Component::Bag>
		Bag;

	Factory();
	Factory(const Factory& inOriginal);
	Factory& operator=(const Factory& inRightHand);
	//! Destructor.
	virtual ~Factory()
	{ }

	void              aliasAllocator(const std::string& inTypeName, const std::string& inAlias);
	void              aliasLegacyAllocator(const std::string& inName, const std::string& inLegacyName);
	void              insertAllocator(const std::string& inTypeName, Allocator::Handle inAllocator);
	void              markRemoved(const std::string& inLegacyName, const std::string& inReason);
	virtual void      read(Beagle::XML::ConstIterator inIter);
	virtual void      readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	Allocator::Handle removeAllocator(const std::string& inTypeName);
	std::string       removeConcept(const std::string& inConcept);
	std::string       resolveTypeName(const std::string& inTypeName) const;
	void              setConcept(const std::string& inConcept, const std::string& inTypeName);
	virtual void      write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the system whose logger receives the factory's messages.
	 *  \return System set with setSystem(), NULL if none.
	 */
	inline System* getSystem() const
	{
		return mSystem;
	}

	/*!
	 *  \brief Sets the system whose logger receives the factory's messages.
	 *  \param inSystem System owning this factory, NULL to detach it.
	 *
	 *  Called by the System constructors; the factory does not own the system.
	 */
	inline void setSystem(System* inSystem)
	{
		mSystem = inSystem;
	}

	/*!
	 *  \brief Returns the allocator of a type name.
	 *  \param inTypeName Type name, alias or legacy name.
	 *  \return The allocator, a NULL handle if the name is unknown.
	 *  \throw Beagle::RunTimeException If the name was marked removed in Open
	 *    BEAGLE 4.0 (markRemoved()).
	 *
	 *  A legacy name resolves to the allocator of its current name (see
	 *  aliasLegacyAllocator() and the class description).
	 */
	inline Allocator::Handle getAllocator(const std::string& inTypeName) const
	{
		Beagle_StackTraceBeginM();
		Factory::AllocatorMap::const_iterator lIterAllocMap = mAllocatorMap.find(inTypeName);
		if(lIterAllocMap == mAllocatorMap.end()) return getLegacyAllocator(inTypeName);
		return lIterAllocMap->second;
		Beagle_StackTraceEndM();
	}

	const Allocator* findAllocator(const std::string& inTypeName) const;

	/*!
	 *  \brief Returns the allocator of the type that fills a concept.
	 *  \param inConcept Concept name, for example `Fitness`.
	 *  \return The allocator, a NULL handle if the concept is not set.
	 *  \throw Beagle::RunTimeException If the concept's type is no longer in the
	 *    allocator table (removed with removeAllocator() after setConcept()).
	 */
	inline Allocator::Handle getConceptAllocator(const std::string& inConcept) const
	{
		Beagle_StackTraceBeginM();
		Factory::ConceptMap::const_iterator lIterConceptMap = mConceptMap.find(inConcept);
		if(lIterConceptMap == mConceptMap.end()) return NULL;
		Factory::AllocatorMap::const_iterator lIterAllocMap =
			mAllocatorMap.find(lIterConceptMap->second);
		if(lIterAllocMap == mAllocatorMap.end()) {
			std::ostringstream lOSS;
			lOSS << "Type named '" << lIterConceptMap->second << "', associated to concept '";
			lOSS << inConcept << "', does not exists in the factory's allocator map; ";
			lOSS << "could not retrieve allocator of the type.";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		return lIterAllocMap->second;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the name of the type that fills a concept.
	 *  \param inConcept Concept name.
	 *  \return The type name, an empty string if the concept is not set.
	 */
	inline std::string getConceptTypeName(const std::string& inConcept) const
	{
		Beagle_StackTraceBeginM();
		Factory::ConceptMap::const_iterator lIterConceptMap = mConceptMap.find(inConcept);
		if(lIterConceptMap == mConceptMap.end()) return std::string();
		return lIterConceptMap->second;
		Beagle_StackTraceEndM();
	}


protected:

	Allocator::Handle getLegacyAllocator(const std::string& inLegacyName) const;
	void              invalidateLookups();

#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP)
	typedef std::tr1::unordered_map<std::string, Allocator::Handle, HashString> AllocatorMap;  //!< Allocators by type name.
	typedef std::tr1::unordered_map<std::string, std::string, HashString>       ConceptMap;  //!< Concept name to type name.
#elif defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	typedef std::unordered_map<std::string, Allocator::Handle, HashString> AllocatorMap;  //!< Allocators by type name.
	typedef std::unordered_map<std::string, std::string, HashString>       ConceptMap;  //!< Concept name to type name.
#else // No hash_map found
	typedef std::map<std::string, Allocator::Handle> AllocatorMap;  //!< Allocators by type name.
	typedef std::map<std::string, std::string>       ConceptMap;  //!< Concept name to type name.
#endif
	AllocatorMap                       mAllocatorMap;  //!< Allocators by type name (aliases included).
	ConceptMap                         mConceptMap;    //!< Concept name to type name.
	std::map<std::string, std::string> mLegacyNames;  //!< Legacy name to current name.
	std::map<std::string, std::string> mRemovedNames; //!< Removed name to reason of removal.
	unsigned long long                 mStamp;         //!< Version of the allocator, legacy and removed name tables, unique in the process; renewed by invalidateLookups() at every change, and given anew to a copy. Part of the key of the findAllocator() cache.
	System*                            mSystem;        //!< System whose logger is used. Non-owning (a handle would make a System/Factory ownership cycle), may be NULL; NULL in copies, and assignment keeps the target's.
};

}

#endif // Beagle_Core_Factory_hpp
