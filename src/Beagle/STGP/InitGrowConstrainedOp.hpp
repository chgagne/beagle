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
 *  \file   Beagle/STGP/InitGrowConstrainedOp.hpp
 *  \brief  Definition of the class STGP::InitGrowConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::STGP::InitGrowConstrainedOp, the "grow" initialization that
 *  builds valid, typed trees.
 */

#ifndef Beagle_STGP_InitGrowConstrainedOp_hpp
#define Beagle_STGP_InitGrowConstrainedOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Tree.hpp"
#include "Beagle/GP/InitGrowOp.hpp"


namespace Beagle
{
namespace STGP
{

/*!
 *  \class InitGrowConstrainedOp Beagle/STGP/InitGrowConstrainedOp.hpp "Beagle/STGP/InitGrowConstrainedOp.hpp"
 *  \brief "Grow" initialization of valid, typed trees: leaves between a minimum
 *    and a maximum depth.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 *
 *  The constrained version of Beagle::GP::InitGrowOp. As for
 *  Beagle::STGP::InitFullConstrainedOp, the individuals are set up by
 *  Beagle::GP::InitializationOp::initIndividual() and this class fills one tree
 *  in initTree(). It is used directly, as half of
 *  Beagle::STGP::InitHalfConstrainedOp, and it is the default subtree generator
 *  of Beagle::STGP::MutationStandardConstrainedOp.
 *
 *  \par Algorithm
 *  initTree() builds a tree whose leaves all lie between depth \e m and depth
 *  \e M (its \c inMinDepth and \c inMaxDepth arguments), with the same typed,
 *  backtracking search as Beagle::STGP::InitFullConstrainedOp
 *  (initConstrainedSubTreeGrow(); see that class for the desired type, the
 *  validation and the backtracking). Only the kind of primitive drawn differs.
 *  The node to add gets remaining depths \f$(m, M)\f$, the arguments of initTree()
 *  at the root, and is drawn as follows:
 *  - if \f$m > 1\f$, a branch (the tree must still grow);
 *  - else if \f$M = 1\f$, a terminal (no room left);
 *  - else any primitive of the desired type, branch or terminal, drawn with the
 *    primitive set's weights;
 *
 *  and its arguments are built with \f$(\max(m - 1, 1), M - 1)\f$. If the root
 *  fails, initTree() starts again with an empty tree, up to 1000 times, as the
 *  full method does, then throws a Beagle::RunTimeException: no valid tree exists
 *  within the depths.
 *
 *  \par
 *  With `gp.init.kozagrow` true and \f$M \ge 2\f$, initTree() replaces \e m by 2,
 *  so that the root is always a branch, as in Koza (1992). When \f$M = 1\f$ (a
 *  standard mutation at the deepest allowed node) the flag is ignored and the
 *  tree is a single leaf.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.try` | UInt | 2 | Number of primitives tried at each node before backtracking; must be > 0. Shared with the other GP operators. |
 *  The operator also uses `gp.init.kozagrow` (Bool, false), registered by
 *  Beagle::GP::InitGrowOp, the parameters of Beagle::GP::InitializationOp
 *  (`gp.init.mindepth`, `gp.init.maxdepth`, `gp.init.mintree`, `gp.init.maxtree`,
 *  `gp.tree.minargs`, `gp.tree.maxargs`) and those of
 *  Beagle::EC::InitializationOp (`ec.repro.prob` by default, the constructor's
 *  \c inReproProbaName, `ec.pop.size`, `ec.init.seedsfile`).
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `repropb`, the
 *  register key of the reproduction probability:
 *  \code{.xml}
 *  <GP-InitGrowConstrainedOp/>
 *  \endcode
 *
 *  \sa Beagle::GP::InitGrowOp, Beagle::STGP::InitFullConstrainedOp,
 *      Beagle::STGP::InitHalfConstrainedOp
 */
class InitGrowConstrainedOp : public GP::InitGrowOp
{

public:

	//! STGP::InitGrowConstrainedOp allocator type.
	typedef AllocatorT<InitGrowConstrainedOp, GP::InitGrowOp::Alloc>
		Alloc;
	//! STGP::InitGrowConstrainedOp handle type.
	typedef PointerT<InitGrowConstrainedOp, GP::InitGrowOp::Handle>
		Handle;
	//! STGP::InitGrowConstrainedOp bag type.
	typedef ContainerT<InitGrowConstrainedOp, GP::InitGrowOp::Bag>
		Bag;

	explicit InitGrowConstrainedOp(std::string inReproProbaName = "ec.repro.prob",
	                               std::string inName = "GP-InitGrowConstrainedOp");
	//! Destructor.
	virtual ~InitGrowConstrainedOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const;

protected:

	unsigned int initConstrainedSubTreeGrow(GP::Tree&    ioTree,
	                                        unsigned int inMinDepth,
	                                        unsigned int inMaxDepth,
	                                        GP::Context& ioContext) const;

	UInt::Handle mNumberAttempts;   //!< Number of primitives tried at each node (`gp.try`).

private:

	unsigned int initConstrainedSubTreeGrowInSet(GP::Tree&         ioTree,
	                                             GP::PrimitiveSet& ioPrimitSet,
	                                             unsigned int      inMinDepth,
	                                             unsigned int      inMaxDepth,
	                                             GP::Context&      ioContext) const;
};

}
}

#endif // Beagle_STGP_InitGrowConstrainedOp_hpp
