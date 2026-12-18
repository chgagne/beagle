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
 *  \file   Beagle/LinGP/Instruction.hpp
 *  \brief  Definition of the type LinGP::Instruction.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::Instruction, the abstract base class of linear GP
 *  instructions. Its inline protected methods are defined in
 *  Beagle/LinGP/InstructionInline.hpp.
 */

#ifndef Beagle_LinGP_Instruction_hpp
#define Beagle_LinGP_Instruction_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/System.hpp"


namespace Beagle
{
namespace LinGP
{

// Forward declaration.
class Context;

/*!
 *  \class Instruction Beagle/LinGP/Instruction.hpp "Beagle/LinGP/Instruction.hpp"
 *  \brief Abstract linear GP instruction: a named operation that also decides
 *    which instruction runs next.
 *  \ingroup LinGPF
 *  \ingroup Instructions
 *
 *  A Beagle::LinGP::Program is a vector of instruction handles. The library has
 *  no instructions of its own: a user derives from Instruction, gives the
 *  instruction a unique name and implements execute(). The instructions are
 *  inserted in the instruction sets of the Beagle::LinGP::InstructionSuperSet,
 *  from which the initialization and mutation operators draw them.
 *
 *  \par Execution model: control flow lives in the instructions
 *  A program has no interpreter loop. Beagle::LinGP::Program::interpret()
 *  executes only the first instruction; each instruction, when it has done its
 *  work, passes control on by calling one of two protected methods:
 *  - execNextInstruction() executes the instruction that follows it (index + 1);
 *  - execInstruction() executes the instruction at a given index, a jump.
 *
 *  \par
 *  An instruction that calls neither ends the interpretation. One that calls
 *  them several times (a loop body, the two branches of a test) executes several
 *  continuations in turn: both methods restore the context's execution index
 *  when the called instruction returns, so the caller can call again from its
 *  own position. Both stop, without executing anything, at the end of the
 *  program (index past the last instruction) and when the execution limit is
 *  reached (see Beagle::LinGP::Context). For a program of four instructions run
 *  with an execution limit of 3, where each instruction calls
 *  execNextInstruction():
 *  \verbatim
    interpret()            index 0, count 1
      I0.execute()
        execNextInstruction()   index 1, count 2
          I1.execute()
            execNextInstruction()   index 2, count 3
              I2.execute()
                execNextInstruction()   count 3 >= limit 3: returns
              (back in I2, index 2)
          (back in I1, index 1)
      (back in I0, index 0)
    \endverbatim
 *  Execution is therefore recursive: every transfer of control adds frames to
 *  the C++ call stack, which unwind only when the called instruction returns,
 *  so the stack depth grows with the length of the chain of transfers (for a
 *  straight-line program, the number of instructions executed). A long program, or a backward jump
 *  run without an execution limit (limit 0), can exhaust the stack; set a limit
 *  with Beagle::LinGP::Context::setExecLimit() when instructions can jump.
 *
 *  \par Shared and private instances
 *  Programs hold handles returned by giveReference(), which returns the
 *  instruction itself: all programs share the instances of the instruction set.
 *  An instruction with per-occurrence state (a constant drawn at random, for
 *  example) overrides giveReference() to return a new instance, and read() and
 *  write() to store that state.
 *
 *  \par XML
 *  An instruction is written as an empty element named after it, for example
 *  `<Add/>`; read() only checks the name. Subclasses with state add attributes.
 *
 *  \sa Beagle::LinGP::Program, Beagle::LinGP::Context,
 *      Beagle::LinGP::InstructionSet
 */
class Instruction : public Object
{

public:

	//! LinGP::Instruction allocator type.
	typedef AbstractAllocT<Instruction, Object::Alloc> Alloc;
	//! LinGP::Instruction handle type.
	typedef PointerT<Instruction, Object::Handle> Handle;
	//! LinGP::Instruction bag type.
	typedef ContainerT<Instruction, Object::Bag> Bag;

	explicit Instruction(const char* inName = "");
	explicit Instruction(std::string inName);
	//! Destructor.
	virtual ~Instruction()
	{ }

	virtual Handle giveReference(LinGP::Context& ioContext);
	virtual bool   isEqual(const Object& inRightObj) const;
	virtual void   registerParams(System& ioSystem);
	virtual void   read(Beagle::XML::ConstIterator inIter);
	virtual void   write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Executes the instruction's operation and passes control on.
	 *  \param ioContext Linear GP context of the interpretation; its execution
	 *    index is the index of this instruction in the program.
	 *
	 *  Implemented by each instruction. To continue the program, the
	 *  implementation calls execNextInstruction() or execInstruction(); returning
	 *  without calling them ends the interpretation (see the class description).
	 */
	virtual void execute(LinGP::Context& ioContext) = 0;

	/*!
	 *  \brief Returns the name of the instruction, its key in an instruction set
	 *    and its XML tag.
	 *  \return Name of the instruction.
	 */
	inline const std::string& getName() const
	{
		return mName;
	}

protected:

	inline void execNextInstruction(LinGP::Context& ioContext);
	inline void execInstruction(unsigned int inIndex, LinGP::Context& ioContext);

	/*!
	 *  \brief Sets the name of the instruction.
	 *  \param inName New name. Changing the name of an instruction already
	 *    inserted in an instruction set does not update the set's look-up table.
	 */
	inline void setName(std::string inName)
	{
		mName = inName;
	}

private:
	std::string mName;             //!< Name of the Instruction.
};

}
}

#endif // Beagle_LinGP_Instruction_hpp
