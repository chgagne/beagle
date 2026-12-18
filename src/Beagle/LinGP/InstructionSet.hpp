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
 *  \file   Beagle/LinGP/InstructionSet.hpp
 *  \brief  Definition of the type LinGP::InstructionSet.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::InstructionSet, the instructions available to one
 *  program of a linear GP individual.
 */

#ifndef Beagle_InstructionSet_hpp
#define Beagle_InstructionSet_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/LinGP/Instruction.hpp"


namespace Beagle
{
namespace LinGP
{

/*!
 *  \class InstructionSet Beagle/LinGP/InstructionSet.hpp "Beagle/LinGP/InstructionSet.hpp"
 *  \brief The instructions available to one program of a linear GP individual.
 *  \ingroup LinGPF
 *  \ingroup Instructions
 *  \ingroup LinGPSys
 *
 *  An instruction set is a bag of Beagle::LinGP::Instruction handles, in
 *  insertion order, with a look-up table by name. The program builds one set
 *  per program of its individuals and inserts them, in program order, in the
 *  Beagle::LinGP::InstructionSuperSet: set \e i serves program \e i. The
 *  initialization and mutation operators draw instructions from it with
 *  selectRandomInstruction(), uniformly; reading a program finds them with
 *  getInstructionByName(). Instruction names must be unique within a set.
 *
 *  \par XML
 *  The set is written as an `InstructionSet` element holding the element of
 *  each instruction, in insertion order, for example
 *  `<InstructionSet><Load/><Add/><Const/></InstructionSet>`. Reading does not
 *  add or remove instructions: each child element must name an instruction
 *  already in the set, and that instruction's read() is called with it, so that
 *  an instruction can restore its own state.
 *
 *  \sa Beagle::LinGP::InstructionSuperSet, Beagle::LinGP::Instruction
 */
class InstructionSet : public Instruction::Bag
{

public:

	//! LinGP::InstructionSet allocator type.
	typedef AllocatorT<InstructionSet, Instruction::Bag::Alloc> Alloc;
	//! LinGP::InstructionSet handle type.
	typedef PointerT<InstructionSet, Instruction::Bag::Handle> Handle;
	//! LinGP::InstructionSet mixed bag type.
	typedef ContainerT<InstructionSet, Instruction::Bag::Bag> Bag;

	//! Default constructor.
	explicit InstructionSet()
	{ }
	//! Destructor.
	virtual ~InstructionSet()
	{ }

	Instruction::Handle         getInstructionByName(std::string inName) const;
	virtual void                registerParams(System& ioSystem);
	virtual void                insert(Instruction::Handle inInstruction);
	virtual Instruction::Handle selectRandomInstruction(System& ioSystem) const;
	virtual void                read(Beagle::XML::ConstIterator inIter);
	virtual void                write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Map mNameLUT;      //!< Instructions of the set by name; kept in step with the bag by insert().
};

}
}

#endif // Beagle_InstructionSet_hpp
