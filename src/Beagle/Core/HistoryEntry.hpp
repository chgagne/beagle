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
 *  \file   Beagle/Core/HistoryEntry.hpp
 *  \brief  Definition of the class HistoryEntry.
 *  \author Alexandre Devert
 *
 *  Declares Beagle::HistoryEntry, one recorded state of an individual in the history.
 */

#ifndef Beagle_Core_HistoryEntry_hpp
#define Beagle_Core_HistoryEntry_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/HistoryID.hpp"


namespace Beagle
{

/*!
 *  \class HistoryEntry Beagle/Core/HistoryEntry.hpp "Beagle/Core/HistoryEntry.hpp"
 *  \brief One recorded state of an individual: how variation \e v of an ID was made.
 *  \ingroup Core
 *  \ingroup Sys
 *  \ingroup History
 *
 *  An entry belongs to the Beagle::HistoryTrace of one ID, at the index of its
 *  variation number (see the \ref History group). It holds:
 *  - the generation of the first operation recorded for that state;
 *  - the variation number it describes;
 *  - the `ID.var` pairs of the parents given by that first operation;
 *  - one (operator name, action) pair per operation recorded for that state, in
 *    order: Beagle::History::trace() appends later operations on the same pair,
 *    such as the evaluation that follows a crossover, without changing the
 *    generation or the parents;
 *  - optionally a copy of the individual, stored when the state is traced with a
 *    missing or invalid fitness (the last such trace), and completed with the
 *    fitness later.
 *
 *  \par XML
 *  \code{.xml}
 *  <Entry var="1" generation="3">
 *    <Parent id="12" var="0"/>
 *    <Parent id="7" var="2"/>
 *    <Operations action="crossover" opname="CxOp"/>
 *    <Operations action="evaluation" opname="EvalOp"/>
 *  </Entry>
 *  \endcode
 *  `var` and `generation` are required when reading, and so are the `id` and
 *  `var` of each `Parent`. The copy of the individual
 *  is not part of the element; Beagle::History writes it after the traces.
 *
 *  \sa Beagle::History, Beagle::HistoryTrace, Beagle::HistoryID
 */
class HistoryEntry : public Object
{

public:

	//! HistoryEntry allocator type.
	typedef AllocatorT<HistoryEntry, Object::Alloc> Alloc;
	//! HistoryEntry handle type.
	typedef PointerT<HistoryEntry, Object::Handle> Handle;
	//! HistoryEntry bag type.
	typedef ContainerT<HistoryEntry, Object::Bag> Bag;

	explicit HistoryEntry();

	HistoryEntry(const std::vector<HistoryID>& inParents,
	             const std::string&            inOpName,
	             const std::string&            inAction);
	//! Destructor.
	virtual ~HistoryEntry()
	{ }

	void                            addAction(const std::string& inAction);
	void                            addOpName(const std::string& inOpName);
	const std::vector<HistoryID>&   getParents() const;
	const std::vector<std::string>& getActions() const;
	const std::vector<std::string>& getOpNames() const;
	unsigned int                    getGeneration() const;
	unsigned int                    getIndividualVar() const;
	Individual::Handle              getIndividual();
	virtual void                    read(Beagle::XML::ConstIterator inIter);
	void                            setGeneration(unsigned int inGeneration);
	void                            setIndividualVar(unsigned int inIndividualVar);
	void                            setIndividual(Individual::Handle inIndividual);
	virtual void                    write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	std::vector<HistoryID>   mParents;        //!< History pairs of the parents.
	std::vector<std::string> mActions;        //!< Actions recorded, paired with mOpNames.
	std::vector<std::string> mOpNames;        //!< Operator names recorded, paired with mActions.
	unsigned int             mGeneration;     //!< Generation of the first operation recorded.
	unsigned int             mIndividualVar;  //!< Variation number described by the entry.
	Individual::Handle       mIndividual;     //!< Stored copy of the individual, or NULL.
};

}


/*!
 *  \brief Appends an action to the entry.
 *  \param inAction Action name, such as "evaluation".
 *
 *  Call it together with addOpName(), so that the two lists stay paired.
 */
inline void Beagle::HistoryEntry::addAction(const std::string& inAction)
{
	Beagle_StackTraceBeginM();
	mActions.push_back(inAction);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends an operator name to the entry.
 *  \param inOpName Operator name, paired with the action added by addAction().
 */
inline void Beagle::HistoryEntry::addOpName(const std::string& inOpName)
{
	Beagle_StackTraceBeginM();
	mOpNames.push_back(inOpName);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the actions recorded for this state, in order.
 *  \return Actions, paired index by index with getOpNames().
 */
inline const std::vector<std::string>& Beagle::HistoryEntry::getActions() const
{
	Beagle_StackTraceBeginM();
	return mActions;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the generation of the first operation recorded for this state.
 *  \return Generation number.
 */
inline unsigned int Beagle::HistoryEntry::getGeneration() const
{
	Beagle_StackTraceBeginM();
	return mGeneration;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the stored copy of the individual.
 *  \return Handle to the copy, or NULL if none was stored.
 */
inline Beagle::Individual::Handle Beagle::HistoryEntry::getIndividual()
{
	Beagle_StackTraceBeginM();
	return mIndividual;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the variation number that this entry describes.
 *  \return Variation number, equal to the entry's index in its trace.
 */
inline unsigned int Beagle::HistoryEntry::getIndividualVar() const
{
	Beagle_StackTraceBeginM();
	return mIndividualVar;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the operator names recorded for this state, in order.
 *  \return Operator names, paired index by index with getActions().
 */
inline const std::vector<std::string>& Beagle::HistoryEntry::getOpNames() const
{
	Beagle_StackTraceBeginM();
	return mOpNames;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the history pairs (ID and variation) of the parents.
 *  \return Parents given by the first operation recorded; empty for an initialization.
 */
inline const std::vector<Beagle::HistoryID>& Beagle::HistoryEntry::getParents() const
{
	Beagle_StackTraceBeginM();
	return mParents;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the generation of the entry.
 *  \param inGeneration Generation number.
 */
inline void Beagle::HistoryEntry::setGeneration(unsigned int inGeneration)
{
	Beagle_StackTraceBeginM();
	mGeneration = inGeneration;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the stored copy of the individual.
 *  \param inIndividual Handle to the copy; NULL removes it.
 */
inline void Beagle::HistoryEntry::setIndividual(Individual::Handle inIndividual)
{
	Beagle_StackTraceBeginM();
	mIndividual = inIndividual;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the variation number that the entry describes.
 *  \param inIndividualVar Variation number.
 */
inline void Beagle::HistoryEntry::setIndividualVar(unsigned int inIndividualVar)
{
	Beagle_StackTraceBeginM();
	mIndividualVar = inIndividualVar;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_HistoryEntry_hpp
