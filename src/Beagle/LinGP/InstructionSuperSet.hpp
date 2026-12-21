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
 *  \file   Beagle/LinGP/InstructionSuperSet.hpp
 *  \brief  Definition of the type LinGP::InstructionSuperSet.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::InstructionSuperSet, the system component that holds
 *  the instruction sets of linear GP.
 */


#ifndef Beagle_LinGP_InstructionSuperSet_hpp
#define Beagle_LinGP_InstructionSuperSet_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/LinGP/InstructionSet.hpp"


namespace Beagle
{
namespace LinGP
{

/*!
 *  \class InstructionSuperSet Beagle/LinGP/InstructionSuperSet.hpp "Beagle/LinGP/InstructionSuperSet.hpp"
 *  \brief System component holding the instruction sets, one per program of an
 *    individual.
 *  \ingroup LinGPF
 *  \ingroup Instructions
 *  \ingroup LinGPSys
 *
 *  The super set is an ordered bag of Beagle::LinGP::InstructionSet: set \e i
 *  provides the instructions of program \e i of every individual. The
 *  initialization operator, the mutation operator and
 *  Beagle::LinGP::Program::readWithContext() fetch it from the system with
 *  `getComponent("LinGP-InstructionSuperSet")` and index its sets by program
 *  number, so the super set must hold at least as many sets as there are
 *  programs (the number of values of `lingp.init.minsize`), none of them empty.
 *  The operators check this with checkInstructionSets() and the read stops with
 *  a message on a program that has no set.
 *
 *  \par Life cycle
 *  Beagle::LinGP::Package::configure() adds an empty super set to the system
 *  unless a component named `LinGP-InstructionSuperSet` is already there. The
 *  program then inserts its instruction sets, in program order, before the
 *  system is initialized; registerParams(), called by the system for each of
 *  its components, registers the parameters of every instruction.
 *
 *  \par Ownership of the instructions
 *  Since 4.1.0, the instructions of the sets are owned for the System:
 *  ownSetInstructions(), called by init(), records each of them in the
 *  System's owner (Beagle::System::getUncountedOwner()), which marks it
 *  (Beagle::Object::addUncountedOwner()), so that the programs, whose elements
 *  are Beagle::UncountedPointerT handles, do not count their references to
 *  them. The owner keeps every instruction it marked, also those of sets
 *  removed later; when the System is destroyed, after its components, it
 *  removes its marks and deletes the instructions that no counted handle
 *  holds. Rule: **programs and individuals must be destroyed before the
 *  System** that built them. An instruction inserted in a set after init()
 *  stays counted until the next call to ownSetInstructions().
 *
 *  \par XML
 *  write() writes a `LinGP-InstructionSuperSet` element, named after the
 *  component, holding the element of each set (see
 *  Beagle::LinGP::InstructionSet), for example
 *  \code{.xml}
 *  <LinGP-InstructionSuperSet>
 *    <InstructionSet><Load/><Add/><Const/></InstructionSet>
 *  </LinGP-InstructionSuperSet>
 *  \endcode
 *  Beagle::System::write() writes it with the other components, in the
 *  `<System>` of milestones, and Beagle::System::read() gives it back to
 *  readWithSystem(), which hands the \e k-th `InstructionSet` child to the
 *  \e k-th set. Only the state of the instructions is read: the sets and their
 *  instructions are built by the program.
 *
 *  \sa Beagle::LinGP::InstructionSet, Beagle::LinGP::Package
 */
class InstructionSuperSet : public Component
{

public:

	//! LinGP::InstructionSuperSet allocator type.
	typedef AllocatorT<InstructionSuperSet, Component::Alloc> Alloc;
	//! LinGP::InstructionSuperSet handle type.
	typedef PointerT<InstructionSuperSet, Component::Handle> Handle;
	//! LinGP::InstructionSuperSet bag type.
	typedef ContainerT<InstructionSuperSet, Component::Bag> Bag;

	//! Constructs an empty super set, named `LinGP-InstructionSuperSet`.
	InstructionSuperSet() :
		Component("LinGP-InstructionSuperSet")
	{ }
	//! Destructor.
	virtual ~InstructionSuperSet()
	{ }

	virtual void init(System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void insert(InstructionSet::Handle inInstructionSet);
	void         ownSetInstructions(System& ioSystem);
	void         checkInstructionSets(unsigned int inNumberPrograms) const;
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the instruction sets, in program order.
	 *  \return Constant reference to the bag of instruction sets.
	 */
	inline const InstructionSet::Bag& getInstructionSets() const
	{
		Beagle_StackTraceBeginM();
		return mInstructionSets;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the instruction sets, in program order.
	 *  \return Reference to the bag of instruction sets.
	 */
	inline InstructionSet::Bag& getInstructionSets()
	{
		Beagle_StackTraceBeginM();
		return mInstructionSets;
		Beagle_StackTraceEndM();
	}

protected:

	InstructionSet::Bag mInstructionSets;  //!< Instruction sets; set i serves program i.
};

}
}

#endif // Beagle_LinGP_InstructionSuperSet_hpp
