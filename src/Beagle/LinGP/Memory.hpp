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
 *  \file   Beagle/LinGP/Memory.hpp
 *  \brief  Definition of the type LinGP::Memory.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::Memory, a container of objects with a position index,
 *  meant as storage for linear GP instructions.
 */

#ifndef Beagle_LinGP_Memory_hpp
#define Beagle_LinGP_Memory_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/AssertException.hpp"
#include "Beagle/Core/Container.hpp"

#include <utility>

namespace Beagle
{
namespace LinGP
{


/*!
 *  \class Memory Beagle/LinGP/Memory.hpp "Beagle/LinGP/Memory.hpp"
 *  \brief Storage for linear GP instructions: a vector of object handles and an index.
 *  \ingroup LinGPF
 *  \ingroup LinGPSys
 *
 *  A Memory is a Beagle::Container (a `std::vector` of Beagle::Object handles)
 *  with one more value, an index, that instructions can use as a position in
 *  it (a stack pointer or a current cell, for example). Beagle::LinGP::Context
 *  holds a bag of memories (Beagle::LinGP::Context::getSharedMemories()) so that
 *  the instructions of an interpretation can share registers, stacks or other
 *  data.
 *
 *  The library defines the type and registers it in the factory as
 *  `LinGP-Memory`, but no code of the library creates, fills or reads a memory,
 *  and the bag of the context starts empty: what a memory holds and how its
 *  index is used is up to the instructions that the user writes.
 *
 *  \par Copies
 *  A copy (copy constructor or assignment) has its own vector of cells, the
 *  same index and the same cell allocator. With a cell allocator
 *  (setCellAllocator()), each non-NULL cell is cloned with it, so that the copy
 *  owns its cells; without one, the copy holds handles to the same cell objects,
 *  since the library cannot clone an object of unknown type. A
 *  Beagle::LinGP::Context copies its memories this way, and each thread of an
 *  OpenMP run evaluates with a copy of the context: memories whose cells are
 *  written during an interpretation (registers, stacks) need a cell allocator
 *  for the threads not to write the same objects.
 *
 *  \sa Beagle::LinGP::Context, Beagle::LinGP::Instruction
 */
class Memory : public Container
{

public:

	//! LinGP::Memory allocator type.
	typedef AllocatorT<Memory, Container::Alloc> Alloc;
	//! LinGP::Memory handle type.
	typedef PointerT<Memory, Container::Handle> Handle;
	//! LinGP::Memory bag type.
	typedef ContainerT<Memory, Container::Bag> Bag;

	/*!
	 *  \brief Constructs a memory of \p inN cells, with index 0.
	 *  \param inN Number of cells.
	 *  \param inModel Handle stored in every cell: the cells share this one object
	 *    (it is not cloned); NULL leaves the cells empty.
	 */
	explicit Memory(unsigned int inN = 0, Object::Handle inModel = NULL) :
		Container(inN, inModel),
		mIndex(0)
	{ }

	/*!
	 *  \brief Constructs a copy of a memory, with its own vector of cells.
	 *  \param inOriginal Memory copied.
	 *
	 *  The index and the cell allocator are copied. With a cell allocator, each
	 *  non-NULL cell is cloned with it; without one, the cells are shared with
	 *  \p inOriginal (see the class description).
	 */
	Memory(const Memory& inOriginal) :
		Container(inOriginal),
		mIndex(inOriginal.mIndex),
		mCellAlloc(inOriginal.mCellAlloc)
	{
		cloneCells();
	}

	//! Destructor.
	virtual ~Memory()
	{ }

	/*!
	 *  \brief Assigns a memory: the cells, the index and the cell allocator.
	 *  \param inOriginal Memory assigned.
	 *  \return This memory.
	 *
	 *  The cells are copied as by the copy constructor. Self-assignment keeps the
	 *  memory as it is.
	 */
	Memory& operator=(const Memory& inOriginal)
	{
		if(this == &inOriginal) return *this;
		Container::operator=(inOriginal);
		mIndex = inOriginal.mIndex;
		mCellAlloc = inOriginal.mCellAlloc;
		cloneCells();
		return *this;
	}

	/*!
	 *  \brief Returns the allocator that copies of this memory clone the cells with.
	 *  \return Cell allocator; NULL (the default) if the copies share the cells.
	 */
	inline Allocator::Handle getCellAllocator() const
	{
		return mCellAlloc;
	}

	/*!
	 *  \brief Sets the allocator that copies of this memory clone the cells with.
	 *  \param inCellAlloc Allocator of the type of every non-NULL cell (for
	 *    example a Beagle::Double::Alloc for registers that are Beagle::Double);
	 *    NULL makes the copies share the cells.
	 *
	 *  The cells already in the memory are not changed.
	 */
	inline void setCellAllocator(Allocator::Handle inCellAlloc)
	{
		mCellAlloc = std::move(inCellAlloc);
	}

	/*!
	 *  \brief Returns the memory's index.
	 *  \return Index value; 0 after construction.
	 */
	inline unsigned int getIndex() const
	{
		return mIndex;
	}

	/*!
	 *  \brief Sets the memory's index; it is not checked against the size.
	 *  \param inIndex New index value.
	 */
	inline void setIndex(unsigned int inIndex)
	{
		mIndex = inIndex;
	}

protected:

	/*!
	 *  \brief Replaces each non-NULL cell by a clone made with the cell allocator,
	 *    if there is one.
	 */
	void cloneCells()
	{
		if(mCellAlloc == NULL) return;
		for(unsigned int i = 0; i < size(); ++i) {
			Object::Handle& lCell = (*this)[i];
			if(lCell != NULL) lCell = mCellAlloc->clone(*lCell);
		}
	}

	unsigned int      mIndex;      //!< Index in the memory, for the instructions' own use.
	Allocator::Handle mCellAlloc;  //!< Allocator that copies clone the cells with; NULL to share them.
};

}
}

#endif // Beagle_LinGP_Memory_hpp
