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
 *  \file   Beagle/GP/PrimitiveSuperSet.hpp
 *  \brief  Definition of the type GP::PrimitiveSuperSet.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::PrimitiveSuperSet, the System component holding the primitive
 *  sets of the trees and the primitives known by name.
 */


#ifndef Beagle_GP_PrimitiveSuperSet_hpp
#define Beagle_GP_PrimitiveSuperSet_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/GP/PrimitiveSet.hpp"


namespace Beagle
{
namespace GP
{

// Forward declaration.
class Context;

/*!
 *  \class PrimitiveSuperSet Beagle/GP/PrimitiveSuperSet.hpp "Beagle/GP/PrimitiveSuperSet.hpp"
 *  \brief System component holding the primitive sets of the trees and a map of all
 *    the primitives known by name.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup GPSys
 *
 *  The super set is the System component `GP-PrimitiveSuperSet`, added by
 *  Beagle::GP::PackageBase. It holds two things:
 *  - **The primitive sets**, in order: set \e k is the set of the trees whose
 *    primitive set index is \e k (Beagle::GP::Tree::getPrimitiveSetIndex()). With
 *    ADFs, set 0 is usually the main tree's and the next ones the ADFs'.
 *  - **A map of primitives by name**, the primitives a configuration file may
 *    name. The constructor fills it with the library's predefined primitives
 *    (see below); insert() adds the primitives of each set inserted in code;
 *    addPrimitive() adds others. A primitive in the map is not used by any tree
 *    until a set holds it.
 *
 *  \par
 *  Programs build the super set in two ways. With one tree per individual, they
 *  give a single set to Beagle::GP::PackageBase, which creates the super set. With
 *  several trees, they create the super set, insert one set per tree, and give it
 *  to the package. In both cases the configuration file can then replace the sets
 *  (readWithSystem()) by sets naming primitives of the map: the ADF configurations
 *  of the symbreg and parity examples define their sets this way.
 *
 *  \par Predefined primitives
 *  | Names | Primitives |
 *  |---|---|
 *  | `ADD`, `SUB`, `MUL`, `DIV`, `ABS`, `SIN`, `COS`, `EXP`, `LOG`, `IFTE` | Double arithmetic and functions, if-then-else on Double |
 *  | `ADDI`, `SUBI`, `MULI`, `ABSI`, `IFTEI` | The same on Int (no Int division) |
 *  | `AND`, `OR`, `NOT`, `NAND`, `NOR`, `XOR`, `IFTEB` | Logical operations and if-then-else on Bool |
 *  | `BITWISE-AND`, `BITWISE-OR`, `BITWISE-NAND`, `BITWISE-NOR`, `BITWISE-NOT`, `BITWISE-XOR` | Bitwise operations on Int |
 *  | `E` | Ephemeral Double constant (Beagle::GP::EphemeralDouble) |
 *  | `ADF`, `ADFI`, `ADFB` with `ARG`, `ARGI`, `ARGB` | ADF invokers and their generic arguments, Double, Int and Bool |
 *  | `MODULE`, `MODULEI`, `MODULEB` | Module invokers of evolutionary module acquisition |
 *  A program can replace a predefined primitive by addPrimitive() with \p inReplace
 *  true: the parityfast example maps `AND`, `OR`, ... to the bitwise primitives so
 *  that the parity configuration files work on Int values.
 *  Since 4.1.0, addBatchPrimitives() replaces the predefined Double or Bool
 *  primitives by their batch versions in the same way (see the group BatchGP),
 *  and checkBatchPrimitives() checks that the sets hold only batch primitives.
 *
 *  \par XML
 *  The super set is read from and written in the `System` element of a
 *  configuration file or milestone, as the list of its sets:
 *  \code{.xml}
 *  <System>
 *    <GP-PrimitiveSuperSet>
 *      <GP-PrimitiveSet>
 *        <GP-Primitive name="ADD" bias="1"/>
 *        <GP-Primitive name="ADF" bias="1"/>
 *        <GP-Primitive name="X" bias="1"/>
 *      </GP-PrimitiveSet>
 *      <GP-PrimitiveSet>
 *        <GP-Primitive name="ADD" bias="1"/>
 *        <GP-Primitive name="ARG" bias="1"/>
 *      </GP-PrimitiveSet>
 *    </GP-PrimitiveSuperSet>
 *  </System>
 *  \endcode
 *  The map of primitives is not written.
 *
 *  \par Ownership of the primitives
 *  Since 4.1.0, the primitives of the sets are owned for the System:
 *  ownSetPrimitives() records each of them in the System's owner
 *  (Beagle::System::getUncountedOwner()), which marks it
 *  (Beagle::Object::addUncountedOwner()), so that the nodes of the trees, which
 *  hold them through Beagle::UncountedPointerT, do not count their references
 *  (see Beagle::GP::Tree, Primitives in the nodes). It is called by init() and
 *  readWithSystem(), so the primitives of every set are marked before the first
 *  tree is built and after a milestone replaces the sets. The owner keeps every
 *  primitive it marked, also those of sets that were later replaced or cleared,
 *  since older trees may still hold them. When the System is destroyed, after
 *  its components (the module vector of evolutionary module acquisition holds
 *  trees), it removes its marks and deletes the primitives that no counted
 *  handle holds; a primitive still held elsewhere by a counted handle (a
 *  Beagle::GP::Primitive::Handle, a set kept by the program) is deleted with its
 *  last handle, as before. Rule: **trees and individuals must be destroyed
 *  before the System** that built them. A primitive inserted in a set after
 *  init() is not marked, and stays counted, until the next call to
 *  ownSetPrimitives(); both ways are correct.
 *
 *  \par Threading and life cycle
 *  The System calls registerParams() once, when it registers its components'
 *  parameters (Beagle::Evolver::initialize(), before the configuration file is
 *  read); the sets read from a file later are not registered again. init(),
 *  called by the System after the configuration is read, marks the primitives
 *  (ownSetPrimitives()). Before each
 *  evaluation of a deme, Beagle::GP::EvaluationOp calls setNumberOfThreads(), outside
 *  parallel regions. The sets and the map are read concurrently by the threads
 *  (interpretation, Beagle::GP::EvaluationOp::setValue()) and must not be changed
 *  during a parallel region.
 *
 *  \sa Beagle::GP::PrimitiveSet, Beagle::GP::PackageBase, Beagle::GP::Tree
 */
class PrimitiveSuperSet : public Component
{

public:

	//! GP::PrimitiveSuperSet allocator type.
	typedef AllocatorT<PrimitiveSuperSet, Component::Alloc> Alloc;
	//! GP::PrimitiveSuperSet handle type.
	typedef PointerT<PrimitiveSuperSet, Component::Handle> Handle;
	//! GP::PrimitiveSuperSet bag type.
	typedef ContainerT<PrimitiveSuperSet, Component::Bag> Bag;

	explicit PrimitiveSuperSet();

	/*!
	 *  \brief Returns a primitive set (const version).
	 *  \param inIndex Index of the set; not checked.
	 *  \return Handle to the set of index \p inIndex.
	 */
	inline const PrimitiveSet::Handle& operator[](unsigned int inIndex) const
	{
		Beagle_StackTraceBeginM();
		return mPrimitSets[inIndex];
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns a primitive set.
	 *  \param inIndex Index of the set; not checked.
	 *  \return Handle to the set of index \p inIndex, which may be replaced.
	 */
	inline PrimitiveSet::Handle& operator[](unsigned int inIndex)
	{
		Beagle_StackTraceBeginM();
		return mPrimitSets[inIndex];
		Beagle_StackTraceEndM();
	}

	virtual void init(Beagle::System& ioSystem);
	virtual void registerParams(Beagle::System& ioSystem);
	virtual void setNumberOfThreads(unsigned int inCount);
	void         ownSetPrimitives(Beagle::System& ioSystem);
	virtual void insert(PrimitiveSet::Handle inPrimitiveSet, bool inReplace = false);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Adds a primitive to the map of primitives known by name.
	 *  \param inPrimitive Primitive to add; must not be NULL.
	 *  \param inReplace If true, the primitive replaces one of the same name already in
	 *    the map; if false (the default), a primitive of the same name is kept and
	 *    \p inPrimitive is not added.
	 *
	 *  The primitive is not added to any primitive set: it becomes available to the
	 *  sets read from a configuration file (Beagle::GP::PrimitiveSet::readWithContext()).
	 */
	inline void addPrimitive(GP::Primitive::Handle inPrimitive, bool inReplace = false)
	{
		Beagle_StackTraceBeginM();
		if(inReplace) {
			mPrimitMap[inPrimitive->getName()] = inPrimitive;
		} else {
			GP::PrimitiveMap::const_iterator lMapIter = mPrimitMap.find(inPrimitive->getName());
			if(lMapIter == mPrimitMap.end()) mPrimitMap[inPrimitive->getName()] = inPrimitive;
		}
		Beagle_StackTraceEndM();
	}


	/*!
	 *  \brief Returns the primitive of a name in the map of the super set.
	 *  \param inName Name of the primitive. The aliases of the primitive sets are not
	 *    consulted.
	 *  \return Handle to the primitive, or a NULL handle if the map has none of this name.
	 */
	inline GP::Primitive::Handle getPrimitiveByName(std::string inName) const
	{
		Beagle_StackTraceBeginM();
		GP::PrimitiveMap::const_iterator lMapIter = mPrimitMap.find(inName);
		if(lMapIter == mPrimitMap.end()) return GP::Primitive::Handle(NULL);
		GP::Primitive::Handle lPrimitive = castHandleT<GP::Primitive>(lMapIter->second);
		return lPrimitive;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the map of primitives known by name (const version).
	 *  \return The map.
	 */
	inline const GP::PrimitiveMap& getPrimitiveMap() const
	{
		Beagle_StackTraceBeginM();
		return mPrimitMap;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the map of primitives known by name.
	 *  \return The map, which may be changed.
	 */
	inline GP::PrimitiveMap& getPrimitiveMap()
	{
		Beagle_StackTraceBeginM();
		return mPrimitMap;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the primitive sets (const version).
	 *  \return The bag of sets, in index order.
	 */
	inline const PrimitiveSet::Bag& getPrimitSetBag() const
	{
		Beagle_StackTraceBeginM();
		return mPrimitSets;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the primitive sets.
	 *  \return The bag of sets, in index order, which may be changed (the map of
	 *    primitives is then not updated).
	 */
	inline PrimitiveSet::Bag& getPrimitSetBag()
	{
		Beagle_StackTraceBeginM();
		return mPrimitSets;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of primitive sets.
	 *  \return Number of primitive sets of the super set.
	 */
	inline unsigned int size() const
	{
		Beagle_StackTraceBeginM();
		return mPrimitSets.size();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tells whether the super set holds no primitive set.
	 *  \return True if there is no primitive set.
	 */
	inline bool empty() const
	{
		Beagle_StackTraceBeginM();
		return mPrimitSets.empty();
		Beagle_StackTraceEndM();
	}

	template <class B>
	void addBatchPrimitives();
	template <class B>
	void checkBatchPrimitives(GP::Context& ioContext) const;

protected:

	void addBasicPrimitives();

	GP::PrimitiveSet::Bag mPrimitSets;  //!< Primitive sets, by primitive set index.
	GP::PrimitiveMap      mPrimitMap;   //!< Primitives known by name (predefined, from inserted sets, added).
};

}
}

#endif // Beagle_GP_PrimitiveSuperSet_hpp
