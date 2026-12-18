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
 *  \file   Beagle/Core/History.hpp
 *  \brief  Definition of the class History.
 *  \author Alexandre Devert
 *
 *  Declares Beagle::History, the system component that records the genealogy
 *  of the individuals, and defines the History group of the manual.
 */

/*!
 *  \defgroup History History Storage Mechanism
 *  \ingroup Core
 *  \brief Optional record of the operations that made each individual: its
 *    parents, the operators applied and the generation, from which a genealogy
 *    can be rebuilt.
 *
 *  The history is off unless the program adds a Beagle::History component to
 *  its system before the evolver initializes it:
 *  \code
 *  Beagle::System::Handle lSystem = new Beagle::System;
 *  lSystem->addComponent(new Beagle::History);
 *  \endcode
 *  The operators that create or change individuals look the component up with
 *  `haveComponent("History")` and, when it is there, record what they did:
 *  initialization (Beagle::EC::InitializationOp, Beagle::CMA::InitCMAFltVecOp),
 *  selection (Beagle::EC::SelectionOp), crossover, mutation and recombination
 *  (Beagle::EC::CrossoverOp, Beagle::EC::MutationOp, Beagle::EC::RecombinationOp),
 *  evaluation (Beagle::EvaluationOp, Beagle::EC::EvaluationMultipleOp), elitism
 *  (Beagle::EC::GenerationalOp, Beagle::EC::SteadyStateOp,
 *  Beagle::EC::MuCommaLambdaOp, Beagle::CMA::MuWCommaLambdaCMAFltVecOp),
 *  migration (Beagle::EC::MigrationBuffer, Beagle::Island::TransportReceiveOp),
 *  and the two history operators Beagle::EC::HistoryMarkOp and
 *  Beagle::EC::HistoryFlushOp. Without the component these operators skip the
 *  record and nothing is added to the individuals.
 *
 *  \par Names of individuals: ID and variation
 *  Each recorded individual carries a Beagle::HistoryID member, named
 *  `HistoryID` in its member map: an \e ID, drawn from a counter of the
 *  History component, and a \e variation number, which counts the changes
 *  made to the individual since it received its ID. The pair is written
 *  `ID.var` below. Operators keep these numbers through four calls:
 *  - History::allocateID() gives a new ID (variation 0) to an individual that
 *    has none, and leaves the others unchanged (evaluation);
 *  - History::allocateNewID() always gives a new ID and resets the variation to
 *    0 (selection, elitism, migration, flush: the individual is a new copy whose
 *    parent is the old pair);
 *  - History::incrementHistoryVar() adds 1 to the variation, or gives a new ID
 *    to an individual that has none (crossover, mutation, recombination,
 *    initialization);
 *  - History::trace() records the operation, see below.
 *
 *  \par
 *  Copying an individual copies its members, so a copy first carries the pair
 *  of its original. Selection (Beagle::EC::SelectionOp) then gives every
 *  selected individual, whether copied or kept in place, a new ID whose parent
 *  is the pair it came from, so that an individual selected twice becomes two
 *  IDs before crossover and mutation change them.
 *
 *  \par Storage: traces and entries
 *  The component holds a vector of Beagle::HistoryTrace, one per ID, in ID
 *  order: the trace of ID \e i is at index \e i - getFirstID(). A trace is a
 *  vector of Beagle::HistoryEntry, one per variation, at the index of its
 *  variation number. An entry holds the generation, the parents (a list of
 *  `ID.var` pairs), the list of (operator name, action) pairs that produced
 *  this state, and possibly a copy of the individual. After two generations of
 *  a run of two individuals, where selection picks individual 1 twice and the
 *  two copies are mated, for example:
 *  \verbatim
    first ID = 0, ID counter = 4
    trace ID 0  [0] gen 0  parents -          InitOp/initialization, EvalOp/evaluation
    trace ID 1  [0] gen 0  parents -          InitOp/initialization, EvalOp/evaluation
    trace ID 2  [0] gen 1  parents 1.0        SelOp/selection
                [1] gen 1  parents 2.0, 3.0   CxOp/crossover, EvalOp/evaluation
    trace ID 3  [0] gen 1  parents 1.0        SelOp/selection
                [1] gen 1  parents 2.0, 3.0   CxOp/crossover, EvalOp/evaluation
    \endverbatim
 *  History::trace() adds a new trace when the individual's ID is the next one
 *  (ID = first ID + number of traces), a new entry when its variation is the
 *  next one of its trace, and otherwise appends the operator and the action to
 *  the existing entry: this is how the evaluation of a new individual joins the
 *  entry of the crossover or mutation that made it. When the individual's
 *  fitness is missing or invalid, that is just after a change, the entry
 *  receives a copy of the individual (replacing an earlier copy); when a later
 *  trace comes with a valid fitness, the fitness is copied into the stored
 *  individual if it has none yet. trace() therefore needs IDs and variations to
 *  be traced in order, each one when it is allocated, and refuses a gap; the
 *  library operators do so, and those that
 *  run in OpenMP parallel regions make the allocation and the trace together
 *  in a critical section named `Beagle_History`.
 *
 *  \par Register parameter and log
 *  `hs.record.activated` (Bool, default 1) switches the storage off: with 0,
 *  trace() stores nothing, but IDs are still allocated and every trace is
 *  still logged at the trace level (`lg.console.level` or `lg.file.level` 5 or
 *  more). Switch it off for the whole run: turning it on during a run leaves
 *  IDs without traces, which the storage cannot hold.
 *
 *  \par Milestones and flushing
 *  The component is written in each milestone, inside the `<System>` element,
 *  and read back on a restart:
 *  \code{.xml}
 *  <History idfirst="0" idcounter="4">
 *    <Trace deme="0" id="0">
 *      <Entry var="0" generation="0">
 *        <Operations action="initialization" opname="InitOp"/>
 *        <Operations action="evaluation" opname="EvalOp"/>
 *      </Entry>
 *    </Trace>
 *    ...
 *    <Trace deme="0" id="2">
 *      <Entry var="0" generation="1">
 *        <Parent id="1" var="0"/>
 *        <Operations action="selection" opname="SelOp"/>
 *      </Entry>
 *      <Entry var="1" generation="1">
 *        <Parent id="2" var="0"/><Parent id="3" var="0"/>
 *        <Operations action="crossover" opname="CxOp"/>
 *        <Operations action="evaluation" opname="EvalOp"/>
 *      </Entry>
 *    </Trace>
 *    ...
 *    <Individual type="...">...</Individual>
 *  </History>
 *  \endcode
 *  The stored copies follow the traces, as `<Individual>` elements identified
 *  by their own `HistoryID` member. The record grows with every generation;
 *  Beagle::EC::HistoryFlushOp, placed after the milestone writer, calls
 *  History::flush() to drop the traces already written and gives the
 *  individuals of the deme it processes new IDs whose parent is their old pair
 *  (traced as "flush"), so that the files of consecutive milestones link up
 *  through the IDs.
 *
 *  \par Adding the history to a new operator
 *  An operator that changes an individual reads its current pair (its parent),
 *  calls incrementHistoryVar() (or allocateNewID() if the result is a new
 *  individual) and then trace() with the parents, its name and a short action
 *  name; see Beagle::EC::MutationOp::breed() for the pattern.
 */

#ifndef Beagle_Core_History_hpp
#define Beagle_Core_History_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/Core/HistoryTrace.hpp"


namespace Beagle
{

// Forward declaration
class System;

/*!
 *  \class History Beagle/Core/History.hpp "Beagle/Core/History.hpp"
 *  \brief System component that records the genealogy of the individuals.
 *  \ingroup Core
 *  \ingroup Sys
 *  \ingroup History
 *
 *  The component is the store and the interface of the history mechanism; its
 *  names (`ID.var` pairs), its storage (one Beagle::HistoryTrace per ID, one
 *  Beagle::HistoryEntry per variation) and the rules by which trace() fills it
 *  are described in the \ref History group. Operators reach it with
 *  `ioContext.getSystem().haveComponent("History")`, which returns NULL when no
 *  history is kept.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `hs.record.activated` | Bool | 1 | Whether trace() stores the traces; with 0 they are only logged. |
 *
 *  \par XML
 *  A `History` element (Beagle::Component::write() names it after the component)
 *  with the attributes `idfirst` (first ID held, getFirstID()) and `idcounter`
 *  (next ID to allocate), the `Trace` elements in ID order, then one `Individual`
 *  element per stored copy; see the \ref History group for an example. Both
 *  attributes are required when reading.
 *
 *  \par Threading and life cycle
 *  registerParams() registers the key and empties the record (ID counter and first
 *  ID back to 0); init() only logs. The record has no lock. Where the library
 *  changes individuals in OpenMP parallel regions (the operate() methods of
 *  Beagle::EvaluationOp, Beagle::EC::CrossoverOp and Beagle::EC::MutationOp),
 *  the ID call and the matching trace() run together in a critical section named
 *  `Beagle_History`; a new operator that runs in a parallel region must do the
 *  same. The ID counter is restored from the milestone on a restart.
 *
 *  \sa Beagle::HistoryID, Beagle::HistoryTrace, Beagle::HistoryEntry,
 *      Beagle::EC::HistoryFlushOp, Beagle::EC::HistoryMarkOp
 */
class History : public Component
{

public:

	//! History allocator type.
	typedef AllocatorT<History, Component::Alloc> Alloc;
	//! History handle type.
	typedef PointerT<History, Component::Handle> Handle;
	//! History bag type.
	typedef ContainerT<History, Component::Bag> Bag;

	explicit History();
	//! Destructor.
	virtual ~History()
	{ }

	void                     allocateID(Beagle::Individual& ioIndividual);
	void                     allocateNewID(Beagle::Individual& ioIndividual);
	void                     flush();
	unsigned int             getFirstID() const;
	const HistoryTrace::Bag& getTraces() const;
	void                     incrementHistoryVar(Beagle::Individual& ioIndividual);
	virtual void             init(System& ioSystem);
	virtual void             registerParams(System& ioSystem);
	virtual void             readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	void                     trace(Context&                      ioContext,
	                               const std::vector<HistoryID>& inParents,
	                               const Individual::Handle      inIndividual,
	                               const std::string&            inOpName,
	                               const std::string&            inAction);
	virtual void             writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	HistoryTrace::Bag mTraces;            //!< Traces held, one per ID from mTracesFirst on.
	Bool::Handle      mRecordActivated;   //!< Value of `hs.record.activated`.
	unsigned int      mTracesFirst;       //!< ID of the trace at index 0 of mTraces.
	unsigned int      mTracesCount;       //!< ID counter: the next ID to allocate.
};

}


/*!
 *  \brief Gives a new history ID to an individual that has none.
 *  \param ioIndividual Individual that receives a Beagle::HistoryID member if it has none.
 *
 *  The new member has the next ID of the counter and variation 0. An
 *  individual that already has a HistoryID is left unchanged. No trace is
 *  recorded: call trace() next.
 */
inline void Beagle::History::allocateID(Beagle::Individual& ioIndividual)
{
	Beagle_StackTraceBeginM();
	if(ioIndividual.getMember("HistoryID") == NULL) {
		ioIndividual.addMember(new HistoryID(mTracesCount++, 0));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Gives a new history ID to an individual, whether it has one or not.
 *  \param ioIndividual Individual whose HistoryID member is set to the next ID of the
 *    counter, with variation 0 (the member is added if missing).
 *
 *  Used when an individual is a new copy of another (elitism, migration, flush):
 *  the caller first saves the old pair as the parent to pass to trace().
 */
inline void Beagle::History::allocateNewID(Beagle::Individual& ioIndividual)
{
	Beagle_StackTraceBeginM();
	HistoryID::Handle lHID = castHandleT<HistoryID>(ioIndividual.getMember("HistoryID"));
	if(lHID == NULL)
		ioIndividual.addMember(new HistoryID(mTracesCount++, 0));
	else
		lHID->setID(mTracesCount++);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds 1 to the variation number of an individual.
 *  \param ioIndividual Individual whose HistoryID variation is incremented.
 *
 *  An individual without a HistoryID member receives one instead, with the next
 *  ID of the counter and variation 0 (not 1), as for a new individual.
 */
inline void Beagle::History::incrementHistoryVar(Beagle::Individual& ioIndividual)
{
	Beagle_StackTraceBeginM();
	HistoryID::Handle lHID = castHandleT<HistoryID>(ioIndividual.getMember("HistoryID"));
	if(lHID == NULL)
		ioIndividual.addMember(new HistoryID(mTracesCount++, 0));
	else
		lHID->incrementVar();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the traces held, one per ID from getFirstID() on.
 *  \return Traces in ID order: the trace of ID \e i is at index \e i - getFirstID().
 */
inline const Beagle::HistoryTrace::Bag& Beagle::History::getTraces() const
{
	Beagle_StackTraceBeginM();
	return mTraces;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the ID of the first trace held.
 *  \return ID of the trace at index 0 of getTraces(); IDs below it were flushed.
 */
inline unsigned int Beagle::History::getFirstID() const
{
	Beagle_StackTraceBeginM();
	return mTracesFirst;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_History_hpp
