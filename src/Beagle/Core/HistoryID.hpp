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
 *  \file   Beagle/Core/HistoryID.hpp
 *  \brief  Definition of the class HistoryID.
 *  \author Christian Gagne
 *
 *  Declares Beagle::HistoryID, the member that names an individual in the history.
 */

#ifndef Beagle_Core_HistoryID_hpp
#define Beagle_Core_HistoryID_hpp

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


namespace Beagle
{

/*!
 *  \class HistoryID Beagle/Core/HistoryID.hpp "Beagle/Core/HistoryID.hpp"
 *  \brief Member of an individual that names it in the history: an ID and a variation number.
 *  \ingroup Core
 *  \ingroup History
 *
 *  When a Beagle::History component is installed, each recorded individual holds
 *  a HistoryID in its member map, under the name `HistoryID`. The ID is drawn from
 *  the counter of the History component; the variation number counts the changes
 *  made to the individual since it received that ID, and indexes the
 *  Beagle::HistoryEntry of its trace. The pair is written `ID.var` in the
 *  \ref History group, which explains how operators update it. HistoryID values are
 *  also used on their own, as the parents recorded in a Beagle::HistoryEntry.
 *
 *  A copy of an individual copies this member, so a copy carries the pair of its
 *  original until an operator increments the variation or gives a new ID.
 *
 *  \par XML
 *  Written as a member of the individual, empty, with both attributes required
 *  when reading:
 *  \code{.xml}
 *  <HistoryID type="HistoryID" id="12" var="1"/>
 *  \endcode
 *
 *  \sa Beagle::History, Beagle::Individual::getMember()
 */
class HistoryID : public Member
{

public:

	//! Special history ID values.
	enum ID
	{
		eDummyID = UINT_MAX  //!< No ID: the default of a new HistoryID and of a trace without ID.
	};

	//! HistoryID allocator type.
	typedef AllocatorT<HistoryID, Member::Alloc> Alloc;
	//! HistoryID handle type.
	typedef PointerT<HistoryID, Member::Handle> Handle;
	//! HistoryID bag type.
	typedef ContainerT<HistoryID, Member::Bag> Bag;

	explicit HistoryID(unsigned int inID = eDummyID, unsigned int inVar = 0);
	//! Destructor.
	virtual ~HistoryID()
	{ }

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual const std::string& getName() const;
	virtual const std::string& getType() const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the history ID.
	 *  \return ID, or eDummyID if none was given.
	 */
	inline unsigned int getID() const
	{
		Beagle_StackTraceBeginM();
		return mID;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the history ID and resets the variation number to 0.
	 *  \param inID New ID.
	 */
	inline void setID(unsigned int inID)
	{
		Beagle_StackTraceBeginM();
		mID = inID;
		mVar = 0;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the variation number.
	 *  \return Number of changes recorded since the ID was given.
	 */
	inline unsigned int getVar() const
	{
		Beagle_StackTraceBeginM();
		return mVar;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Adds 1 to the variation number.
	 */
	inline void incrementVar()
	{
		Beagle_StackTraceBeginM();
		++mVar;
		Beagle_StackTraceEndM();
	}


protected:

	unsigned int mID;     //!< History ID, or eDummyID.
	unsigned int mVar;    //!< Changes recorded since the ID was given.
};

}


#endif // Beagle_Core_HistoryID_hpp
