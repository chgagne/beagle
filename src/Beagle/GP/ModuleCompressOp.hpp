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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/ModuleCompressOp.hpp
 *  \brief  Definition of the class GP::ModuleCompressOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares Beagle::GP::ModuleCompressOp, the compression operator of
 *  evolutionary module acquisition, which turns subtrees into modules.
 */

#ifndef Beagle_GP_ModuleCompressOp_hpp
#define Beagle_GP_ModuleCompressOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Context.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/String.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Tree.hpp"
#include "Beagle/GP/Individual.hpp"

namespace Beagle
{
namespace GP
{


/*!
 *  \class ModuleCompressOp Beagle/GP/ModuleCompressOp.hpp "Beagle/GP/ModuleCompressOp.hpp"
 *  \brief Compression of evolutionary module acquisition: replaces a subtree by a
 *    call to a new module made from it.
 *  \ingroup GPF
 *  \ingroup EMA
 *
 *  Evolutionary module acquisition (EMA, Angeline and Pollack, 1993) lets the
 *  evolution freeze parts of programs into modules, kept apart from the
 *  individuals and shared by all of them. The modules are GP trees stored in the
 *  system component Beagle::GP::ModuleVectorComponent (`GP-ModuleVector`), and a
 *  tree calls module \e k through a Beagle::GP::Module node (the `MODULE`
 *  primitive, `<MODULE id="k">` in XML) whose children are the values of the
 *  module's arguments; inside a module, the `ARG` primitive (Beagle::GP::Argument)
 *  stands for those values. ModuleCompressOp creates modules;
 *  Beagle::GP::ModuleExpandOp undoes them. The `MODULE` primitive in a primitive
 *  set also lets initialization and mutation insert calls to existing modules.
 *
 *  The operator works on a deme in the main-loop set, usually before the
 *  crossover and mutations; the symbreg-ema and parity-ema configurations place
 *  it right after Beagle::GP::ModuleExpandOp. A compression is meant to leave the
 *  program's value unchanged: the module holds the frozen part, each argument
 *  appears once in it, and the call passes the values of the argument subtrees to
 *  the module (evaluated when an `ARG` node needs them, in the default evaluation
 *  mode of Beagle::GP::Argument), so the operator does not invalidate the fitness. Since crossover and mutation
 *  never edit the module trees, a compressed part is protected from them until it
 *  is expanded again.
 *
 *  \par Algorithm
 *  At each call of operate(), on deme \e d:
 *  -# if `gp.ema.compresspb` is 0, nothing happens;
 *  -# on the first deme only (\e d = 0), cleanup() empties the slots of the
 *     modules that no tree of the vivarium calls (demes, their halls of fame and
 *     the vivarium's hall of fame);
 *  -# the empty slots of the module vector are listed; if there is none and the
 *     vector holds `gp.ema.maxmodules` slots, the operator stops;
 *  -# the individuals of the deme are visited in a random order (one shuffle);
 *     each one is compressed with probability `gp.ema.compresspb`, while a slot
 *     is available: the lowest empty slot is taken, or a new slot is appended if
 *     the vector holds fewer than `gp.ema.maxmodules` slots;
 *  -# a node is drawn uniformly among all the nodes of the individual, which
 *     picks a tree with a probability proportional to its size; a tree of fewer
 *     than two nodes is skipped and the slot given back;
 *  -# compress() creates the module in the slot, or gives it back if the tree
 *     has no subtree that can become a module.
 *
 *  \par
 *  compress() draws its own subtree in the chosen tree: the node drawn in step 5
 *  only chooses the tree. The candidates are the nodes with at least one child
 *  whose subtree holds no module call, so modules never call other modules. Within
 *  the chosen subtree, the operator draws a number of arguments \e a uniformly in
 *  [1, `gp.ema.maxargs`], then up to \e a argument points one by one, uniformly
 *  among the nodes of the subtree (its root excluded) that are neither inside an
 *  argument already drawn nor an ancestor of one. The module is the subtree with
 *  each argument's subtree replaced by `ARG` nodes numbered 0, 1, ... in prefix
 *  order; in the tree, the subtree is replaced by a `MODULE` node whose children
 *  are the argument subtrees, in the same order. For example, with the tree of
 *  Beagle::GP::Tree, the subtree at MUL (node 2) and one argument at node 3:
 *  \verbatim
    tree before            module 4 (nbArgs 1)      tree after
       ADD                     MUL                      ADD
      /   \                   /   \                    /   \
     X    MUL               ARG0  0.57                X   MODULE 4
         /   \                                              |
        X    0.57                                           X
    \endverbatim
 *  The new module takes the primitive set index of the tree and the number of
 *  arguments actually drawn (fewer than \e a when the subtree has too few nodes).
 *  The subtree sizes of the module and of the tree are recomputed with
 *  Beagle::GP::Tree::fixSubTreeSize().
 *
 *  \par
 *  The probability applies to each individual, and at most one module is made per
 *  individual and per call. Compression does not check `gp.tree.maxdepth`: a
 *  compressed tree is never deeper than the original one.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.ema.modulename` | String | MODULE | Name of the module primitive in the primitive sets. |
 *  | `gp.ema.maxmodules` | UInt | 25 | Maximum number of slots in the module vector. |
 *  | `gp.ema.maxargs` | UInt | 4 | Maximum number of arguments of a new module; should be > 0 (not validated: with 0, a Debug build asserts and a Release build draws a huge count and takes arguments until no node is left to choose). |
 *  | `gp.ema.compresspb` | Float | 0.2 | Probability that an individual of the deme is compressed. |
 *  `gp.ema.modulename` is shared with Beagle::GP::ModuleExpandOp. The register
 *  description of `gp.ema.compresspb` speaks of "Expansion": it describes
 *  compression.
 *
 *  \par XML
 *  The element has the operator's name and no attribute:
 *  \code{.xml}
 *  <GP-ModuleExpandOp/>
 *  <GP-ModuleCompressOp/>
 *  \endcode
 *  The primitive set must hold the module primitive (`MODULE`) and the argument
 *  primitive it names (`ARG`), and the system needs a `GP-ModuleVector` component,
 *  which Beagle::GP::PackageBase adds.
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized; the
 *  parameters are read from the register at each operate(). The operator changes
 *  the module vector, shared by every deme and every individual, without a lock,
 *  and draws from the system's randomizer; it does not run inside a parallel
 *  region. The module vector is written in milestones, so a restart resumes with
 *  the same modules.
 *
 *  \sa Beagle::GP::ModuleExpandOp, Beagle::GP::ModuleVectorComponent,
 *      Beagle::GP::Module, Beagle::GP::Argument
 */
class ModuleCompressOp : public Operator
{

public:

	//! ModuleCompressOp allocator type.
	typedef AllocatorT<ModuleCompressOp, Operator::Alloc>
		Alloc;
	//! ModuleCompressOp handle type.
	typedef PointerT<ModuleCompressOp, Operator::Handle>
		Handle;
	//! ModuleCompressOp bag type.
	typedef ContainerT<ModuleCompressOp, Operator::Bag>
		Bag;

	explicit ModuleCompressOp(std::string inName = "GP-ModuleCompressOp");
	//! Destructor.
	virtual ~ModuleCompressOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void cleanup(Vivarium& ioVivarium, GP::Context& ioContext);
	virtual bool compress(unsigned int inModuleIndex, GP::Tree& ioTree, GP::Context& ioContext);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

protected:

	bool listCompressionCandidates(std::vector<unsigned int>& outCandidates,
	                               unsigned int               inNodeIndex,
	                               const GP::Tree&            inTree) const;

	String::Handle mModulePrimitName;     //!< Name of the module primitive (`gp.ema.modulename`).
	UInt::Handle   mMaxModulesVectorSize; //!< Maximum number of slots in the module vector (`gp.ema.maxmodules`).
	UInt::Handle   mMaxModulesArgs;       //!< Maximum number of arguments of a new module (`gp.ema.maxargs`).
	Float::Handle  mCompressProba;        //!< Probability that an individual is compressed (`gp.ema.compresspb`).
};

}
}

#endif // Beagle_GP_ModuleCompressOp_hpp
