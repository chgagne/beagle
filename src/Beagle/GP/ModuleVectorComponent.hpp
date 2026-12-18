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
 *  \file   Beagle/GP/ModuleVectorComponent.hpp
 *  \brief  Definition of the class GP::ModuleVectorComponent.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::ModuleVectorComponent, the system component that holds
 *  the modules of evolutionary module acquisition.
 */

#ifndef ModuleVectorComponent_hpp
#define ModuleVectorComponent_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/RouletteT.hpp"
#include "Beagle/GP/Tree.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class ModuleVectorComponent Beagle/GP/ModuleVectorComponent.hpp "Beagle/GP/ModuleVectorComponent.hpp"
 *  \brief The modules of evolutionary module acquisition: a vector of GP trees,
 *    shared by all the individuals of a System.
 *  \ingroup GPF
 *  \ingroup EMA
 *
 *  A system component named `GP-ModuleVector`, which Beagle::GP::PackageBase adds
 *  to every GP system. Slot \e k holds the tree of module \e k, called from the
 *  individuals' trees by Beagle::GP::Module nodes of index \e k, or NULL when the
 *  slot is free. The slots are filled by Beagle::GP::ModuleCompressOp, which also
 *  empties those of the modules no longer called; Beagle::GP::Module reads them to
 *  run a module, to choose one to call (only non-NULL slots) and to validate a
 *  call. During a run the vector only grows (readWithSystem() replaces it): a
 *  freed slot keeps its index and is reused, so the indices held by module nodes
 *  stay valid.
 *
 *  A module tree is an ordinary Beagle::GP::Tree, with the primitive set index of
 *  the tree it was taken from and as many arguments as `ARG` nodes. It holds no
 *  module call.
 *
 *  \par XML
 *  The component is written in milestones as one `Genotype` element per slot, a
 *  free slot as an empty element:
 *  \code{.xml}
 *  <GP-ModuleVector>
 *    <Genotype type="GP-Tree" size="3" depth="2" primitSetId="0" nbArgs="1">
 *      <MUL><ARG id="0"/><E value="0.57033052993938327"/></MUL>
 *    </Genotype>
 *    <Genotype/>
 *  </GP-ModuleVector>
 *  \endcode
 *  The milestone writes the components in name order, so `GP-ModuleVector` comes
 *  before `GP-PrimitiveSuperSet`, whose primitive sets the trees need;
 *  readWithSystem() therefore reads that later sibling first. A tree element with
 *  no node reads as a free slot.
 *
 *  \par Threading
 *  The vector has no lock. Beagle::GP::ModuleCompressOp and
 *  Beagle::GP::ModuleExpandOp change it outside parallel regions; the evaluation
 *  and the mutations, which may run in parallel, only read it.
 *
 *  \sa Beagle::GP::ModuleCompressOp, Beagle::GP::ModuleExpandOp, Beagle::GP::Module
 */
class ModuleVectorComponent : public Component
{

public:

	//! ModuleVectorComponent allocator type.
	typedef AllocatorT<ModuleVectorComponent, Component::Alloc>
		Alloc;
	//! ModuleVectorComponent handle type.
	typedef PointerT<ModuleVectorComponent, Component::Handle>
		Handle;
	//! ModuleVectorComponent bag type.
	typedef ContainerT<ModuleVectorComponent, Component::Bag>
		Bag;

	explicit ModuleVectorComponent();

	/*!
	 *  \brief Returns the slot of a module.
	 *  \param inN Index of the slot; must be less than size() (not checked).
	 *  \return Handle to the module tree, NULL if the slot is free.
	 */
	inline const GP::Tree::Handle& operator[](unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		return mModules[inN];
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the slot of a module, which can be assigned.
	 *  \param inN Index of the slot; must be less than size() (not checked).
	 *  \return Reference to the handle in the slot; assigning NULL frees the slot.
	 */
	inline GP::Tree::Handle& operator[](unsigned int inN)
	{
		Beagle_StackTraceBeginM();
		return mModules[inN];
		Beagle_StackTraceEndM();
	}

	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Appends a slot to the vector.
	 *  \param inTree Module tree of the new slot, or NULL for a free slot.
	 */
	inline void add(GP::Tree::Handle inTree)
	{
		Beagle_StackTraceBeginM();
		mModules.push_back(inTree);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tells whether the vector has no slot.
	 *  \return True if the vector has no slot; a vector of free slots is not empty.
	 */
	inline bool empty() const
	{
		Beagle_StackTraceBeginM();
		return mModules.empty();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of slots, free ones included.
	 *  \return Number of slots.
	 */
	inline unsigned int size() const
	{
		Beagle_StackTraceBeginM();
		return mModules.size();
		Beagle_StackTraceEndM();
	}

protected:

	GP::Tree::Bag mModules;   //!< Module trees by index; NULL for a free slot.
};

}
}

#endif // ModuleVectorComponent_hpp
