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
 *  \file   Beagle/LinGP/Program.hpp
 *  \brief  Definition of the type LinGP::Program.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::Program, the genotype of linear GP.
 */

#ifndef Beagle_LinGP_Program_hpp
#define Beagle_LinGP_Program_hpp

#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/UncountedPointerT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/Genotype.hpp"
#include "Beagle/LinGP/Instruction.hpp"


namespace Beagle
{
namespace LinGP
{


/*!
 *  \class Program Beagle/LinGP/Program.hpp "Beagle/LinGP/Program.hpp"
 *  \brief Linear GP program: the genotype of linear GP, a vector of instruction handles.
 *  \ingroup LinGPF
 *  \ingroup LinGPPop
 *
 *  A linear GP individual is a plain Beagle::Individual whose genotypes are
 *  programs; Beagle::LinGP::Package makes `LinGP-Program` the `Genotype` concept.
 *  Program \e i of an individual uses instruction set \e i of the system's
 *  Beagle::LinGP::InstructionSuperSet: the initialization and mutation operators
 *  draw its instructions from that set, and reading looks its instruction names
 *  up there.
 *
 *  \par Representation
 *  The program is a `std::vector` of Beagle::LinGP::Instruction handles, in
 *  execution order, and nothing else: no operands, no jump targets, no
 *  registers. Whatever an instruction reads or writes, and where it jumps, is
 *  decided by the instruction itself (see Beagle::LinGP::Instruction). Most
 *  handles point to the instance held by the instruction set, so one instance
 *  appears at many positions and in many programs; an instruction that
 *  overrides Beagle::LinGP::Instruction::giveReference() has its own instance at
 *  each position. For example, with an instruction set {Load, Add, Const} where
 *  only Const returns new instances:
 *  \verbatim
    index  handle                     instance
      0    Load                       the set's Load
      1    Add                        the set's Add
      2    Add                        the set's Add (the same object as at 1)
      3    Const (value 2.5)          its own instance
    \endverbatim
 *  Copying a program (copy(), or the vector copy) copies the handles, not the
 *  instructions, so a copy shares even the private instances of the original.
 *
 *  \par
 *  Since 4.1.0 the elements are Beagle::UncountedPointerT handles: a program
 *  does not count its references to the instructions of the instruction sets,
 *  owned for the System (Beagle::LinGP::InstructionSuperSet), so that copying and
 *  destroying programs in parallel writes no shared count; the private
 *  instances are still counted. An element reads like a
 *  Beagle::LinGP::Instruction::Handle, converts to one (a counted copy) and is
 *  assigned from one (`(*lProgram)[i] = lInstruction`). The vector type is
 *  therefore not `std::vector<Instruction::Handle>`. A program must be destroyed before the System that
 *  built it (see Beagle::LinGP::InstructionSuperSet).
 *  The variation operators of the library keep the length of a program: the
 *  crossovers exchange handles position by position (the one-point crossover
 *  also exchanges whole programs between individuals) and the mutation
 *  replaces a handle in place.
 *
 *  \par Interpretation
 *  interpret() runs the program with a Beagle::LinGP::Context: it executes the
 *  first instruction, and the instructions pass control to one another until
 *  one of them stops, the end of the program is reached or the context's
 *  execution limit is hit. See Beagle::LinGP::Instruction for the execution
 *  model and Beagle::LinGP::Context for the counters.
 *
 *  \par XML
 *  A program is a `Genotype` element whose children are its instructions, in
 *  order, each written by Beagle::LinGP::Instruction::write() (an element named
 *  after the instruction, with the instruction's own attributes). With the
 *  instruction names of the example above:
 *  \code{.xml}
 *  <Genotype type="LinGP-Program" size="4"><Load/><Add/><Add/><Const value="2.5"/></Genotype>
 *  \endcode
 *  `size` is written for the reader's convenience and ignored on reading; `type`
 *  is optional on reading but must be `LinGP-Program` when present.
 *
 *  \sa Beagle::LinGP::Instruction, Beagle::LinGP::InstructionSet,
 *      Beagle::LinGP::Context
 */
class Program : public Genotype, public std::vector<Beagle::UncountedPointerT<Beagle::LinGP::Instruction, Beagle::LinGP::Instruction::Handle>>
{

public:

	//! LinGP::Program allocator type.
	typedef AllocatorT<Program, Genotype::Alloc> Alloc;
	//! LinGP::Program handle type.
	typedef PointerT<Program, Genotype::Handle> Handle;
	//! LinGP::Program bag type.
	typedef ContainerT<Program, Genotype::Bag> Bag;

	explicit Program(unsigned int inSize = 0);

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual const std::string& getType() const;
	void                       interpret(LinGP::Context& ioContext);
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Beagle::Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}
}

#endif // Beagle_LinGP_Program_hpp
