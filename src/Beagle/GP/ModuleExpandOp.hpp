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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/ModuleExpandOp.hpp
 *  \brief  Definition of the class GP::ModuleExpandOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares Beagle::GP::ModuleExpandOp, the expansion operator of evolutionary
 *  module acquisition, which puts the body of a module back in place of a call.
 */

#ifndef Beagle_GP_ModuleExpandOp_hpp
#define Beagle_GP_ModuleExpandOp_hpp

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
 *  \class ModuleExpandOp Beagle/GP/ModuleExpandOp.hpp "Beagle/GP/ModuleExpandOp.hpp"
 *  \brief Expansion of evolutionary module acquisition: replaces module calls by
 *    the body of the module.
 *  \ingroup GPF
 *  \ingroup EMA
 *
 *  The inverse of Beagle::GP::ModuleCompressOp (see that class for the module
 *  vector and the `MODULE` and `ARG` primitives). An expanded call becomes an
 *  ordinary part of the tree again, which crossover and mutation can change. The
 *  module itself stays in Beagle::GP::ModuleVectorComponent; its slot is emptied by
 *  the next Beagle::GP::ModuleCompressOp::cleanup() if no tree calls it any more.
 *  Expansion leaves the program's value unchanged, and the operator does not
 *  invalidate the fitness.
 *
 *  \par Algorithm
 *  If `gp.ema.expandpb` is 0, nothing happens. Otherwise every node of every tree
 *  of every individual of the deme, in order, whose primitive is named
 *  `gp.ema.modulename`, is expanded with probability `gp.ema.expandpb`. The
 *  probability applies to each module call; the register description, which
 *  speaks of the probability of an individual, is wrong on that point. Expanding the call at node \e i that invokes module
 *  \e k copies the nodes of module \e k in prefix order, replacing each `ARG`
 *  node of index \e j by a copy of the subtree of child \e j of the call; the
 *  result replaces the subtree at \e i, and the subtree sizes are recomputed with
 *  Beagle::GP::Tree::fixSubTreeSize(). With the example of
 *  Beagle::GP::ModuleCompressOp, `ADD(X, MODULE4(X))` with module 4 =
 *  `MUL(ARG0, 0.57)` becomes `ADD(X, MUL(X, 0.57))`. The scan then goes on at
 *  node \e i + 1 of the changed tree, so the argument subtrees just copied in are
 *  scanned too.
 *
 *  \par
 *  Expansion does not check `gp.tree.maxdepth`: an expanded tree can be deeper
 *  than the limit. Each expanded call adds at most the depth of the module minus 2
 *  levels (an argument at depth \e j of the module, root at depth 1, moves
 *  \e j - 2 levels down; the example above adds none). The crossover and most
 *  mutations check the limit only along the path they change, so they can keep
 *  such a tree; Beagle::GP::MutationSwapSubtreeOp, which checks the depth of the
 *  whole tree, rejects every change that leaves it deeper than the limit.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.ema.modulename` | String | MODULE | Name of the module primitive in the primitive sets. |
 *  | `gp.ema.expandpb` | Float | 0.2 | Probability that a module call is expanded. |
 *  `gp.ema.modulename` is shared with Beagle::GP::ModuleCompressOp.
 *
 *  \par XML
 *  The element has the operator's name and no attribute:
 *  \code{.xml}
 *  <GP-ModuleExpandOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized; the
 *  parameters are read from the register at each operate(). The draws use the
 *  system's randomizer; the operator reads the module vector and does not run
 *  inside a parallel region.
 *
 *  \sa Beagle::GP::ModuleCompressOp, Beagle::GP::ModuleVectorComponent,
 *      Beagle::GP::Module
 */
class ModuleExpandOp : public Operator
{

public:

	//! ModuleExpandOp allocator type.
	typedef AllocatorT<ModuleExpandOp, Operator::Alloc>
		Alloc;
	//! ModuleExpandOp handle type.
	typedef PointerT<ModuleExpandOp, Operator::Handle>
		Handle;
	//! ModuleExpandOp bag type.
	typedef ContainerT<ModuleExpandOp, Operator::Bag>
		Bag;

	explicit ModuleExpandOp(std::string inName = "GP-ModuleExpandOp");
	//! Destructor.
	virtual ~ModuleExpandOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void expand(unsigned int inNodeToExpand, GP::Tree& ioTree, GP::Context& ioContext);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

protected:

	String::Handle mModulePrimitName;  //!< Name of the module primitive (`gp.ema.modulename`).
	Float::Handle  mExpandProba;       //!< Probability that a module call is expanded (`gp.ema.expandpb`).
};

}
}

#endif // Beagle_GP_ModuleExpandOp_hpp
