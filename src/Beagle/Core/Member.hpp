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
 *  \file   Beagle/Core/Member.hpp
 *  \brief  Definition of the class Member.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Member, the abstract base of the parts of individuals, demes
 *  and vivaria that are copied, read and written with them.
 */

#ifndef Beagle_Core_Member_hpp
#define Beagle_Core_Member_hpp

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


namespace Beagle
{

// Forward declarations
class Context;
class System;


/*!
 *  \class Member Beagle/Core/Member.hpp "Beagle/Core/Member.hpp"
 *  \brief Abstract base of the named parts of the population: fitness, genotypes, statistics, hall of fame.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A member is an object that belongs to the population structure and travels
 *  with it: Beagle::Fitness and Beagle::Genotype inside an individual,
 *  Beagle::Stats, Beagle::HallOfFame, Beagle::EC::MigrationBuffer and
 *  Beagle::HistoryID held by name in the Beagle::MemberMap of a deme, a vivarium
 *  or an individual. A member has two names:
 *  - getName(), the role it plays, which is the key in the member map and the
 *    XML tag (for example `HallOfFame` or `Stats`);
 *  - getType(), the exact class, as known to the Beagle::Factory (for example
 *    `FitnessSimple` for a member named `Fitness`), written as the `type`
 *    attribute.
 *
 *  \par Copy and reading protocol
 *  Members are copied and read through the system, because their exact type and
 *  their parameters are only known there. A container copying its members
 *  (Beagle::Deme::copy(), Beagle::Vivarium::copy()) asks the factory for the
 *  allocator of the original's getType(), allocates an empty member and calls its
 *  copy() with the original. A container reading its members from XML allocates
 *  each one from its `type` attribute (or, when the attribute is missing, from
 *  the factory concept named after the tag) and calls readWithContext().
 *  Member::read() throws; a subclass that can be read without a context overrides
 *  it (Beagle::Fitness does).
 *
 *  \par XML
 *  write() writes an element named getName() with a `type` attribute, and the
 *  content given by writeContent(), for example in a milestone:
 *  \code{.xml}
 *  <HallOfFame type="HallOfFame" size="1">
 *    ...
 *  </HallOfFame>
 *  \endcode
 *  Subclasses override writeContent() for the content and readWithContext() to
 *  read it, after the checks done by Member::readWithContext().
 *
 *  \sa Beagle::MemberMap, Beagle::Individual, Beagle::Deme, Beagle::Vivarium
 */
class Member : public Object
{

public:

	//! Member allocator type.
	typedef AbstractAllocT<Member, Object::Alloc> Alloc;
	//! Member handle type.
	typedef PointerT<Member, Object::Handle> Handle;
	//! Member bag type.
	typedef ContainerT<Member, Object::Bag> Bag;

	//! Constructs a member.
	Member()
	{ }
	//! Destructor.
	virtual ~Member()
	{ }

	/*!
	 *  \brief Makes this member a deep copy of another member of the same type.
	 *  \param inOriginal Member to copy; it has the same getType() as this one.
	 *  \param ioSystem Evolutionary system, whose factory allocates the parts that
	 *    the copy needs (for example the individuals of a hall of fame).
	 */
	virtual void copy(const Member& inOriginal, System& ioSystem) = 0;

	/*!
	 *  \brief Tells whether an existing member of this type may be the
	 *    destination of a copy, instead of a newly allocated one.
	 *  \return True here.
	 *
	 *  Beagle::Individual::copy() copies the fitness and the genotypes of the
	 *  original into those of the destination individual, when they have the
	 *  same type, are held by nothing else and answer true, rather than
	 *  allocating new ones; the breeding loops reuse replaced individuals that
	 *  way (Beagle::Individual::isRecyclable()). This relies on the contract of
	 *  copy(): it overwrites the whole state of this member with that of the
	 *  original, so that the result does not depend on what the member held
	 *  before. Every fitness and genotype of the library honours it. A subclass
	 *  whose copy() leaves some state as it was (a cache, a counter, a buffer
	 *  whose contents matter) must either overwrite it in copy() or override this
	 *  method to return false; the copies are then allocated as in 4.0.0.
	 */
	virtual bool canCopyInPlace() const
	{
		return true;
	}

	/*!
	 *  \brief Returns the name of the member: its key in a member map and its XML tag.
	 *  \return Name of the member, such as "HallOfFame" or "Stats".
	 */
	virtual const std::string& getName() const = 0;

	/*!
	 *  \brief Returns the exact type of the member, as registered in the factory.
	 *  \return Type name, written as the `type` attribute and used to allocate copies.
	 */
	virtual const std::string& getType() const = 0;

	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}

#endif // Beagle_Core_Member_hpp
