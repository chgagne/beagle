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
 *  \file   Beagle/GP/Module.hpp
 *  \brief  Definition of class GP::Module.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Module, the primitive that calls a module of
 *  evolutionary module acquisition, and defines the EMA group.
 */

/*!
 *  \defgroup EMA Evolutionary module acquisition
 *  \ingroup GPF
 *  \brief Subtrees cut out of individuals during the evolution, stored as shared
 *    modules and called through module primitives.
 *
 *  Evolutionary module acquisition (EMA, Angeline and Pollack, 1993) lets a GP
 *  run discover its own subroutines. Unlike ADFs, whose number and arity are
 *  fixed at initialization and which belong to one individual, modules are
 *  created and removed during the run and are shared by the whole population.
 *  Four classes take part:
 *  - Beagle::GP::ModuleVectorComponent, the system component `GP-ModuleVector`,
 *    holds the module trees. A slot can be empty (NULL) after a cleanup.
 *  - Beagle::GP::ModuleCompressOp (compression, probability `gp.ema.compresspb`)
 *    picks a node of an individual's tree, turns its subtree into a new module
 *    tree, and replaces it in the individual by a module node. Up to
 *    `gp.ema.maxargs` subtrees inside the chosen subtree become arguments: they
 *    stay in the individual as children of the module node, and the module tree
 *    gets argument primitives in their place. The operator also empties the
 *    slots of modules no longer used by any individual or hall of fame.
 *  - Beagle::GP::ModuleExpandOp (expansion, probability `gp.ema.expandpb`)
 *    does the reverse: it replaces a module node by a copy of the module tree,
 *    with the node's children in place of the arguments. Expansion does not
 *    check `gp.tree.maxdepth`, so it can produce a tree deeper than the limit.
 *  - Beagle::GP::Module, the primitive of the module nodes, calls a module tree
 *    when the program runs. Its generator, put in a primitive set, also lets the
 *    initialization and mutation operators insert calls to existing modules.
 *
 *  \par
 *  For example, compressing the subtree `MUL(X, ADD(X, Y))` with `ADD(X, Y)` as
 *  its argument stores the module tree `MUL(X, ARG)` as module 3, where `ARG`
 *  is the argument primitive of index 0, and leaves `MODULE(ADD(X, Y))`, bound
 *  to module 3, in the individual. In XML:
 *  \code{.xml}
 *  <MODULE id="3"><ADD><X/><Y/></ADD></MODULE>   in the individual
 *  <MUL><X/><ARG id="0"/></MUL>                  module 3, in GP-ModuleVector
 *  \endcode
 *  Executing the module node evaluates the module tree, with the argument
 *  standing for the node's child.
 *
 *  \par
 *  Modules may not be nested: a module node is not allowed under another node of
 *  the same module primitive (see Beagle::GP::Module). The primitive set must
 *  hold the module primitive (`gp.ema.modulename`, `MODULE` by default) and its
 *  argument primitive (`ARG`); `symbreg-ema.conf` and `parity-ema.conf` are
 *  complete configurations.
 *
 *  \par Reference
 *  Peter J. Angeline and Jordan Pollack, "Evolutionary Module Acquisition",
 *  Second Annual Conference on Evolutionary Programming, La Jolla, CA, 1993.
 */

#ifndef Beagle_GP_Module_hpp
#define Beagle_GP_Module_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"
#include "Beagle/GP/Invoker.hpp"
#include "Beagle/GP/Tree.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class Module Beagle/GP/Module.hpp "Beagle/GP/Module.hpp"
 *  \brief Primitive that calls a module tree of the system's module vector
 *    (evolutionary module acquisition).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup EMA
 *
 *  A Beagle::GP::Invoker whose called trees are the modules stored in the
 *  system component `GP-ModuleVector` (Beagle::GP::ModuleVectorComponent),
 *  shared by all individuals. The index of a bound module is a slot of that
 *  vector, not a tree of the individual. Bound modules are created by
 *  Beagle::GP::ModuleCompressOp when it makes a module, by the generator when an
 *  initialization or mutation operator draws it, and when a tree is read. See
 *  the EMA group for the whole mechanism.
 *
 *  \par Which modules can be called
 *  getCandidatesToInvoke() returns no module when a node on the context's call
 *  stack (the position where the new node goes and its ancestors, in the
 *  context's genotype) is a module of the same name, so that a module is never
 *  placed under another one; otherwise every non-empty slot whose module has the
 *  arity asked (any for Beagle::GP::Primitive::eAny, at least one argument for
 *  eBranch). validate() checks the same rule on the ancestors of an existing
 *  node, and that the arity still matches the module's. Both rely on the call
 *  stack holding the ancestors; the initialization methods (Beagle::GP::InitFullOp,
 *  Beagle::GP::InitGrowOp and their STGP versions) push the nodes they create,
 *  and the mutations grow their subtrees in the context's genotype. Until 4.0,
 *  InitFullOp and InitGrowOp did not push them, so a module could be drawn under
 *  another one in a new tree or a subtree grown by Beagle::GP::MutationStandardOp.
 *
 *  \par Execution
 *  invoke() sets the context's genotype to the module tree and its genotype index
 *  to the module's index (a slot of the module vector, not a tree of the
 *  individual), counts one executed node, pushes the module's root on the call
 *  stack, executes it, pops it, checks the execution time, and restores the
 *  context's genotype. The arguments are handled by Beagle::GP::Invoker::execute().
 *
 *  \par XML
 *  A module node is written with its slot index, its children being the argument
 *  subtrees (see the example of the EMA group). The module trees themselves are
 *  written by the `GP-ModuleVector` component.
 *
 *  \par Threading
 *  The module vector is read, not changed, while programs run, so several
 *  threads can execute module calls; the compress and expand operators run
 *  outside the parallel evaluation.
 *
 *  \sa Beagle::GP::Invoker, Beagle::GP::ModuleVectorComponent,
 *      Beagle::GP::ModuleCompressOp, Beagle::GP::ModuleExpandOp
 */
class Module : public GP::Invoker
{

public:

	//! GP::Module allocator type.
	typedef AllocatorT<Module, GP::Invoker::Alloc>
		Alloc;
	//! GP::Module handle type.
	typedef PointerT<Module, GP::Invoker::Handle>
		Handle;
	//! GP::Module bag type.
	typedef ContainerT<Module, GP::Invoker::Bag>
		Bag;

	explicit Module(unsigned int inIndex = GP::Invoker::eGenerator,
	                unsigned int inNumberArgs = GP::Primitive::eAny,
	                std::string  inName = "MODULE",
	                std::string  inArgsName = "ARG");
	//! Destructor.
	virtual ~Module()
	{ }

	virtual GP::Invoker::Handle generateInvoker(unsigned int inIndex,
	                                            std::string  inName,
	                                            std::string  inArgsName,
	                                            GP::Context& ioContext) const;
	virtual void                getCandidatesToInvoke(std::vector<unsigned int>& outCandidates,
	                                                  unsigned int               inNumberArguments,
	                                                  GP::Context&               ioContext) const;
	virtual GP::Tree::Handle    getInvokedTree(GP::Context& ioContext) const;
	virtual void                invoke(GP::Datum&       outResult,
	                                   GP::Tree::Handle ioTree,
	                                   GP::Context&     ioContext);
	virtual bool                validate(GP::Context& ioContext) const;
};

}
}


#endif // Beagle_GP_Module_hpp
