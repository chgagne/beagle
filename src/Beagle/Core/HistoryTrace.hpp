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
 *  \file   Beagle/Core/HistoryTrace.hpp
 *  \brief  Definition of the class HistoryTrace.
 *  \author Alexandre Devert
 *
 *  Declares Beagle::HistoryTrace, the history entries of one individual ID.
 */

#ifndef Beagle_Core_HistoryTrace_hpp
#define Beagle_Core_HistoryTrace_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/HistoryEntry.hpp"


namespace Beagle
{

/*!
 *  \class HistoryTrace Beagle/Core/HistoryTrace.hpp "Beagle/Core/HistoryTrace.hpp"
 *  \brief The recorded states of one history ID: a bag of Beagle::HistoryEntry indexed by variation.
 *  \ingroup Core
 *  \ingroup Sys
 *  \ingroup History
 *
 *  Beagle::History keeps one trace per ID, in ID order. The entry at index \e v
 *  of a trace describes variation \e v of the ID (see the \ref History group).
 *  The trace also records the ID and the index of the deme the individual was
 *  in when the ID was first traced.
 *
 *  Beagle::History::trace() also builds a one-entry trace for each operation, which
 *  it logs at the trace level before storing it or merging it into the stored
 *  trace of the ID.
 *
 *  \par XML
 *  \code{.xml}
 *  <Trace deme="0" id="12">
 *    <Entry var="0" generation="2">...</Entry>
 *    <Entry var="1" generation="3">...</Entry>
 *  </Trace>
 *  \endcode
 *  `deme` is required when reading; `id` is written only when the ID is set (not
 *  Beagle::HistoryID::eDummyID). Each element child is read as an `Entry`, in
 *  order.
 *
 *  \sa Beagle::History, Beagle::HistoryEntry
 */
class HistoryTrace : public Beagle::HistoryEntry::Bag
{

public:

	//! HistoryTrace allocator type.
	typedef AllocatorT<HistoryTrace, Beagle::HistoryEntry::Bag::Alloc> Alloc;
	//! HistoryTrace handle type.
	typedef PointerT<HistoryTrace, Beagle::HistoryEntry::Bag::Handle> Handle;
	//! HistoryTrace bag type.
	typedef ContainerT<HistoryTrace, Beagle::HistoryEntry::Bag::Bag> Bag;

	explicit HistoryTrace(unsigned int inN = 0, HistoryEntry::Handle inModel = NULL);
	//! Destructor.
	virtual ~HistoryTrace()
	{ }

	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the index of the deme the individual was in when its ID was first traced.
	 *  \return Deme index.
	 */
	inline unsigned int getDemeID() const
	{
		Beagle_StackTraceBeginM();
		return mDemeID;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the deme index of the trace.
	 *  \param inDemeID Deme index.
	 */
	inline void setDemeID(unsigned int inDemeID)
	{
		Beagle_StackTraceBeginM();
		mDemeID = inDemeID;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the history ID that the trace describes.
	 *  \return History ID, or Beagle::HistoryID::eDummyID if none was set.
	 */
	inline unsigned int getIndividualID() const
	{
		Beagle_StackTraceBeginM();
		return mIndividualID;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the history ID that the trace describes.
	 *  \param inIndividualID History ID.
	 */
	inline void setIndividualID(unsigned int inIndividualID)
	{
		Beagle_StackTraceBeginM();
		mIndividualID = inIndividualID;
		Beagle_StackTraceEndM();
	}

protected:

	unsigned int mDemeID;        //!< Index of the deme when the ID was first traced.
	unsigned int mIndividualID;  //!< History ID described, or HistoryID::eDummyID.
};

}

#endif // Beagle_Core_HistoryTrace_hpp
