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
 *  \file   Beagle/GP/ADF.hpp
 *  \brief  Definition of the class GP::ADF.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::ADF, the primitive that calls an automatically defined
 *  function (another tree of the same individual).
 */

#ifndef Beagle_GP_ADF_hpp
#define Beagle_GP_ADF_hpp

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


namespace Beagle
{
namespace GP
{

/*!
 *  \class ADF Beagle/GP/ADF.hpp "Beagle/GP/ADF.hpp"
 *  \brief Primitive that calls an automatically defined function: a later tree of
 *    the same individual.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *
 *  Automatically defined functions (ADFs, Koza 1994) let a GP individual evolve
 *  subroutines together with the program that uses them. A Beagle::GP::Individual
 *  holds several trees: tree 0 is the main program (result-producing branch), and
 *  each other tree is a function whose arity is the tree's number of arguments
 *  (Beagle::GP::Tree::getNumberArguments(), drawn at initialization between
 *  `gp.tree.minargs` and `gp.tree.maxargs`). An ADF node in a tree calls one of
 *  these trees; inside the called tree, argument primitives
 *  (Beagle::GP::Argument, Beagle::GP::ArgumentT) stand for the values of the
 *  ADF node's children.
 *
 *  \par Generator and instances
 *  The ADF placed in a primitive set is a generator: its tree index is
 *  Beagle::GP::Invoker::eGenerator and its arity is usually
 *  Beagle::GP::Primitive::eAny. When an operator puts it in a tree,
 *  Beagle::GP::Invoker::giveReference() lists the trees it may call in the current
 *  context (getCandidatesToInvoke()), draws one uniformly, and generateInvoker()
 *  creates a new ADF bound to that tree, with the tree's number of arguments as
 *  arity. The selection weight of the generator is its number of candidates, so
 *  it is never drawn when no tree can be called. Bound instances are written with
 *  the index of the called tree:
 *  \code{.xml}
 *  <Genotype type="GP-Tree" size="3" depth="2" primitSetId="0" nbArgs="0">
 *    <ADFP id="1"><IN0/><IN1/></ADFP>
 *  </Genotype>
 *  \endcode
 *  On reading, the arity is the number of child elements.
 *
 *  \par Calls between trees
 *  An ADF may call only a tree of higher index than the tree it is in, which rules
 *  out recursion: tree 0 can call trees 1, 2, ..., tree 1 can call trees 2, ...,
 *  and the last tree calls nothing. The candidates must also have the number of
 *  arguments requested: any tree for Beagle::GP::Primitive::eAny, a tree with at
 *  least one argument for Beagle::GP::Primitive::eBranch, otherwise exactly the
 *  number given.
 *
 *  \par Execution
 *  Beagle::GP::Invoker::execute() calls invoke() directly when the ADF has no
 *  argument. Otherwise it looks up, in the primitive set of the called tree, the
 *  argument primitive named by the ADF's argument name (the constructor's
 *  \c inArgsName), prepares the argument values or their lazy
 *  evaluation (Beagle::GP::Argument::pushExecutionContext()), calls invoke(), then
 *  pops the argument frame. invoke() switches the context's genotype to the called
 *  tree, pushes its root (node 0) on the call stack, executes it, and restores the
 *  previous genotype. The call stack therefore holds node indices of several trees
 *  during a call; see Beagle::GP::Context.
 *
 *  \par Use with the variation operators
 *  A subtree holding an ADF node is valid only in a tree that may call the bound
 *  tree with that arity (validate()). The plain Beagle::GP::CrossoverOp does not
 *  check this and refuses to start when a primitive set holds an ADF; use the
 *  constrained operators of the STGP library (`GP-CrossoverConstrainedOp`,
 *  `GP-MutationStandardConstrainedOp`, and the other `...ConstrainedOp`), as the
 *  `parity-adfs.conf` and `symbreg-adfs.conf` examples do.
 *
 *  \par Example
 *  An ADF and its argument primitive must use the same argument name. The
 *  primitive super set (Beagle::GP::PrimitiveSuperSet) predefines three pairs for
 *  primitive sets read from a configuration file: `ADF` with `ARG` (Double values),
 *  `ADFI` with `ARGI` (Int) and `ADFB` with `ARGB` (Bool). `symbreg-adfs.conf`
 *  puts `ADF` and `ARG` in its primitive set, builds 1 to 4 trees per
 *  individual, and gives tree 0 no argument and every other tree 2 to 4 (the
 *  last element of `gp.tree.minargs` and `gp.tree.maxargs` applies to the trees
 *  beyond the array):
 *  \code{.xml}
 *  <GP-PrimitiveSet>
 *    <GP-Primitive name="ADD" bias="1"/>
 *    ...
 *    <GP-Primitive name="ADF" bias="1"/>
 *    <GP-Primitive name="X"   bias="1"/>
 *    <GP-Primitive name="ARG" bias="1"/>
 *  </GP-PrimitiveSet>
 *  ...
 *  <Entry key="gp.tree.minargs">0/2</Entry>
 *  <Entry key="gp.tree.maxargs">0/4</Entry>
 *  \endcode
 *  A program can register another pair in the super set, for the primitive sets
 *  of its configuration files, as the parity examples do:
 *  \code
 *  lSuperSet->addPrimitive(new GP::ADF(GP::Invoker::eGenerator, GP::Primitive::eAny, "ADFP", "ARGP"));
 *  lSuperSet->addPrimitive(new GP::ArgumentT<Bool>(GP::Argument::eCaching, GP::Argument::eGenerator, "ARGP"));
 *  \endcode
 *  The argument primitive is not selected in tree 0, which has no arguments (see
 *  Beagle::GP::Argument).
 *
 *  \sa Beagle::GP::Invoker, Beagle::GP::Argument, Beagle::GP::ArgumentT,
 *      Beagle::GP::Module
 */
class ADF : public GP::Invoker
{

public:

	//! GP::ADF allocator type.
	typedef AllocatorT<GP::ADF, GP::Invoker::Alloc>
		Alloc;
	//! GP::ADF handle type.
	typedef PointerT<GP::ADF, GP::Invoker::Handle>
		Handle;
	//! GP::ADF bag type.
	typedef ContainerT<GP::ADF, GP::Invoker::Bag>
		Bag;

	explicit ADF(unsigned int inIndex = GP::Invoker::eGenerator,
	             unsigned int inNumberArgs = GP::Primitive::eAny,
	             std::string  inName = "ADF",
	             std::string  inArgsName = "ARG");
	//! Destructor.
	virtual ~ADF()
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


#endif // Beagle_GP_ADF_hpp
