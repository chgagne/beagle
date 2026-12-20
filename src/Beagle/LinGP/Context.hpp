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
 *  \file   Beagle/LinGP/Context.hpp
 *  \brief  Definition of the type LinGP::Context.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::Context, the evolutionary context of linear GP.
 */

#ifndef Beagle_LinGP_Context_hpp
#define Beagle_LinGP_Context_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/AssertException.hpp"
#include "Beagle/Core/Context.hpp"
#include "Beagle/LinGP/Program.hpp"
#include "Beagle/LinGP/Memory.hpp"

#include <typeinfo>

namespace Beagle
{
namespace LinGP
{


/*!
 *  \class Context Beagle/LinGP/Context.hpp "Beagle/LinGP/Context.hpp"
 *  \brief Evolutionary context of linear GP, with the state of a program's
 *    interpretation.
 *  \ingroup LinGPF
 *  \ingroup LinGPSys
 *
 *  Beagle::LinGP::Package makes `LinGP-Context` the `Context` concept, so the
 *  evolver allocates this class. Besides what Beagle::Context holds (system,
 *  deme, individual, current genotype and its index), it keeps three counters
 *  used while a program is interpreted, and a bag of shared memories:
 *
 *  | Member | Set by | Meaning |
 *  |---|---|---|
 *  | execution index | Program::interpret(), Instruction::execNextInstruction(), Instruction::execInstruction() | Index, in the program, of the instruction being executed. |
 *  | execution count | the same | Number of instructions executed by the current interpretation, the current one included. |
 *  | execution limit | the user (setExecLimit()) | Maximum number of instructions one interpretation executes; 0, the default, means no limit. |
 *  | shared memories | the user | A bag of Beagle::LinGP::Memory; the library neither fills nor reads it. |
 *
 *  \par Interpretation state
 *  Beagle::LinGP::Program::interpret() sets the current genotype to the program,
 *  the execution index to 0 and the execution count to 1, then executes the first
 *  instruction; each transfer of control increments the count and moves the
 *  index (see Beagle::LinGP::Instruction). When interpret() returns, the
 *  execution index and the current genotype are restored and the count holds
 *  the number of instructions executed. The limit is never changed by the
 *  library: an evaluation operator sets it, typically once, before interpreting.
 *  Because interpret() restarts the count, a program interpreted from inside an
 *  instruction of another program with the same context restarts the count of
 *  the outer interpretation as well.
 *
 *  \par Copies and threading
 *  A context is used by one thread at a time. Under OpenMP, Beagle::EvaluationOp
 *  gives each thread a clone of the context, made by the copy constructor. A
 *  copy (copy constructor or assignment) has the same counters and limit, and a
 *  bag of its own memories: each Beagle::LinGP::Memory is copied (its own
 *  vector of cells and index; the cells are cloned when the memory has a cell
 *  allocator, see Beagle::LinGP::Memory), so interpretations in different
 *  threads do not write the same registers. A memory of a subclass of
 *  Beagle::LinGP::Memory, which the context cannot copy without slicing it, is
 *  shared with the copy. In 4.0.0 the bag was copied handle by handle, and the
 *  memories were shared between the copies.
 *
 *  \sa Beagle::LinGP::Program, Beagle::LinGP::Instruction, Beagle::LinGP::Memory
 */
class Context : public Beagle::Context
{

public:

	//! LinGP::Context allocator type.
	typedef AllocatorT<Context, Beagle::Context::Alloc> Alloc;
	//! LinGP::Context handle type.
	typedef PointerT<Context, Beagle::Context::Handle> Handle;
	//! LinGP::Context bag type.
	typedef ContainerT<Context, Beagle::Context::Bag> Bag;

	/*!
	 *  \brief Constructs a linear GP context with index 0, count 0, no execution
	 *    limit and no shared memory.
	 */
	Context() :
		mExecIndex(0),
		mExecCount(0),
		mExecLimit(0)
	{ }

	/*!
	 *  \brief Constructs a copy of a context, with copies of its memories.
	 *  \param inOriginal Context copied.
	 *
	 *  See the class description for how the memories are copied.
	 */
	Context(const Context& inOriginal) :
		Beagle::Context(inOriginal),
		mExecIndex(inOriginal.mExecIndex),
		mExecCount(inOriginal.mExecCount),
		mExecLimit(inOriginal.mExecLimit)
	{
		copyMemories(inOriginal.mSharedMemories);
	}

	virtual ~Context()
	{ }

	/*!
	 *  \brief Assigns a context, with copies of its memories.
	 *  \param inOriginal Context assigned.
	 *  \return This context.
	 *
	 *  See the class description for how the memories are copied. Self-assignment
	 *  keeps the context as it is.
	 */
	Context& operator=(const Context& inOriginal)
	{
		if(this == &inOriginal) return *this;
		Beagle::Context::operator=(inOriginal);
		mExecIndex = inOriginal.mExecIndex;
		mExecCount = inOriginal.mExecCount;
		mExecLimit = inOriginal.mExecLimit;
		copyMemories(inOriginal.mSharedMemories);
		return *this;
	}

	/*!
	 *  \brief Returns the index of the instruction being executed.
	 *  \return Index of the instruction being executed in the current program.
	 */
	inline unsigned int getExecIndex() const
	{
		return mExecIndex;
	}

	/*!
	 *  \brief Returns the number of instructions executed by the current or last
	 *    interpretation.
	 *  \return Execution count, the first instruction included.
	 */
	inline unsigned int getExecCount() const
	{
		return mExecCount;
	}

	/*!
	 *  \brief Returns the maximum number of instructions one interpretation executes.
	 *  \return Execution limit; 0 means no limit.
	 */
	inline unsigned int getExecLimit() const
	{
		return mExecLimit;
	}

	/*!
	 *  \brief Returns the current genotype as a linear GP program.
	 *  \return Constant reference to the current program.
	 *  \throw Beagle::BadCastException In a Debug build, if the current genotype is
	 *    not a Beagle::LinGP::Program.
	 */
	inline const LinGP::Program& getGenotype() const
	{
		return castObjectT<const LinGP::Program&>(*mGenotypeHandle);
	}

	/*!
	 *  \brief Returns the current genotype as a linear GP program.
	 *  \return Reference to the current program.
	 *  \throw Beagle::BadCastException In a Debug build, if the current genotype is
	 *    not a Beagle::LinGP::Program.
	 */
	inline LinGP::Program& getGenotype()
	{
		return castObjectT<LinGP::Program&>(*mGenotypeHandle);
	}

	/*!
	 *  \brief Returns a handle to the current genotype as a linear GP program.
	 *  \return Handle to the current program; NULL if no genotype is set.
	 */
	LinGP::Program::Handle getGenotypeHandle()
	{
		return castHandleT<LinGP::Program>(mGenotypeHandle);
	}

	/*!
	 *  \brief Returns the bag of shared memories.
	 *  \return Constant reference to the shared memories.
	 */
	inline const Memory::Bag& getSharedMemories() const
	{
		return mSharedMemories;
	}

	/*!
	 *  \brief Returns the bag of shared memories, for instructions to fill or use.
	 *  \return Reference to the shared memories.
	 */
	inline Memory::Bag& getSharedMemories()
	{
		return mSharedMemories;
	}

	/*!
	 *  \brief Sets the index of the instruction being executed.
	 *  \param inExecIndex New execution index.
	 */
	inline void setExecIndex(unsigned int inExecIndex)
	{
		mExecIndex = inExecIndex;
	}

	/*!
	 *  \brief Sets the number of instructions executed.
	 *  \param inExecCount New execution count.
	 */
	inline void setExecCount(unsigned int inExecCount)
	{
		mExecCount = inExecCount;
	}

	/*!
	 *  \brief Sets the maximum number of instructions one interpretation executes.
	 *  \param inExecLimit New execution limit; 0 removes the limit.
	 *
	 *  The limit applies from the next transfer of control: an interpretation
	 *  executes at most \p inExecLimit instructions, the first one included.
	 */
	inline void setExecLimit(unsigned int inExecLimit)
	{
		mExecLimit = inExecLimit;
	}

	/*!
	 *  \brief Sets the current genotype to a linear GP program.
	 *  \param inProgramHandle Handle to the program.
	 */
	inline void setGenotypeHandle(LinGP::Program::Handle inProgramHandle)
	{
		mGenotypeHandle = std::move(inProgramHandle);
	}

	/*!
	 *  \brief Exchanges the context's current program with a handle, without changing any reference count.
	 *  \param ioHandle Handle that receives the context's current genotype (NULL if
	 *    none is set) and gives the new current program.
	 *
	 *  LinGP::Program::interpret() puts its program in the context and restores
	 *  the previous genotype with two swaps, where getGenotypeHandle() and
	 *  setGenotypeHandle() would update both reference counts several times per
	 *  interpretation. The genotype index is not changed. Like
	 *  getGenotypeHandle(), it assumes that the context's genotype, if any, is a
	 *  Beagle::LinGP::Program (unchecked).
	 */
	inline void swapGenotypeHandle(LinGP::Program::Handle& ioHandle) noexcept
	{
		mGenotypeHandle.Beagle::Pointer::swap(ioHandle);
	}

protected:

	/*!
	 *  \brief Replaces the shared memories by copies of the given ones.
	 *  \param inMemories Memories to copy: a NULL handle stays NULL, a
	 *    Beagle::LinGP::Memory is copied with its copy constructor, and a memory
	 *    of a subclass is shared.
	 */
	void copyMemories(const Memory::Bag& inMemories)
	{
		Memory::Bag lCopies;
		lCopies.reserve(inMemories.size());
		for(unsigned int i = 0; i < inMemories.size(); ++i) {
			const Memory* lMemory = inMemories[i].getPointer();
			if((lMemory == NULL) || (typeid(*lMemory) != typeid(Memory)))
				lCopies.push_back(inMemories[i]);
			else
				lCopies.push_back(new Memory(*lMemory));
		}
		mSharedMemories.swap(lCopies);
	}

	Memory::Bag  mSharedMemories;    //!< Memories shared by the instructions using this context; empty unless the user fills it.
	unsigned int mExecIndex;         //!< Index of the instruction being executed in the current program.
	unsigned int mExecCount;         //!< Number of instructions executed by the current interpretation.
	unsigned int mExecLimit;         //!< Maximum number of instructions per interpretation; 0 for no limit.
};

}
}

#endif // Beagle_LinGP_Context_hpp
