/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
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
 *  number; none of them checks that the index is in range, so the super set
 *  must hold at least as many sets as there are programs (the number of values
 *  of `lingp.init.minsize`).
 *
 *  \par Life cycle
 *  Beagle::LinGP::Package::configure() adds an empty super set to the system
 *  unless a component named `LinGP-InstructionSuperSet` is already there. The
 *  program then inserts its instruction sets, in program order, before the
 *  system is initialized; registerParams(), called by the system for each of
 *  its components, registers the parameters of every instruction.
 *
 *  \warning The constructor does not name the component: it keeps the default
 *  name of Beagle::Component, `Unnamed component`, and that is the name under
 *  which Beagle::System::addComponent() installs it. The look-ups by the name
 *  `LinGP-InstructionSuperSet` therefore do not find it: the package's check
 *  always adds a new super set, and the initialization operator, the mutation
 *  operator and Beagle::LinGP::Program::readWithContext() throw a
 *  Beagle::RunTimeException from Beagle::System::getComponent().
 *
 *  \par XML
 *  write() writes an `InstructionSuperSet` element holding the element of each
 *  set (see Beagle::LinGP::InstructionSet), for example
 *  \code{.xml}
 *  <InstructionSuperSet>
 *    <InstructionSet><Load/><Add/><Const/></InstructionSet>
 *  </InstructionSuperSet>
 *  \endcode
 *  read() reads such an element, giving the \e k-th `InstructionSet` child to
 *  the \e k-th set. The class overrides read(), not readWithSystem(), so
 *  Beagle::System::read() does not use it: the system reads a component
 *  through Beagle::Component::readWithSystem(), by the component's name.
 *  Beagle::System::write() does call write(), and Beagle::System::read() then
 *  rejects the `InstructionSuperSet` element as an unknown component (a
 *  Beagle::ObjectException), since no component has that name.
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

	//! Default constructor.
	InstructionSuperSet()
	{ }
	//! Destructor.
	virtual ~InstructionSuperSet()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void insert(InstructionSet::Handle inInstructionSet);
	virtual void read(Beagle::XML::ConstIterator inIter);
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
