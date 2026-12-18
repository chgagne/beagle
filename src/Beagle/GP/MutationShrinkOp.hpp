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
 *  \file   Beagle/GP/MutationShrinkOp.hpp
 *  \brief  Definition of the class GP::MutationShrinkOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::MutationShrinkOp, the mutation that replaces a branch by
 *  one of its children.
 */

#ifndef Beagle_GP_MutationShrinkOp_hpp
#define Beagle_GP_MutationShrinkOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/MutationOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Individual.hpp"

namespace Beagle
{
namespace GP
{

/*!
 *  \class MutationShrinkOp Beagle/GP/MutationShrinkOp.hpp "Beagle/GP/MutationShrinkOp.hpp"
 *  \brief Shrink mutation: replaces a random branch by the subtree of one of its
 *    children.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  The mutation removes a node and all its children's subtrees but one, which
 *  takes the node's place, so the tree gets smaller and never deeper. It
 *  implements mutate(); choosing the individuals, invalidating the fitness of the
 *  mutated ones and recording the history are done by Beagle::EC::MutationOp, as a
 *  standard operator or as a breeder. Beagle::GP::MutationInsertOp does the
 *  reverse.
 *
 *  \par Algorithm
 *  mutate() makes a single attempt:
 *  -# draws a tree with a probability proportional to its size
 *     (Beagle::GP::Individual::chooseRandomTree()); if it has fewer than two
 *     nodes, it has no branch and the individual is not mutated;
 *  -# draws a branch \e i uniformly among the nodes of the tree that have
 *     children (Beagle::GP::Individual::chooseRandomNodeWithArgs());
 *  -# draws one of its \e a children uniformly, the child \e c;
 *  -# writes a new tree: the nodes before \e i, the subtree of \e c, then the nodes
 *     after the subtree of \e i; the subtree size of each ancestor of \e i drops by
 *     the number of nodes removed.
 *
 *  \par
 *  For example, with the root of `ADD(X, MUL(Y, 2))` and its second child, the
 *  tree becomes `MUL(Y, 2)`; with the MUL node and its first child, it becomes
 *  `ADD(X, Y)`.
 *
 *  \par
 *  The new tree is a copy: the individual's handle is replaced. The operator does
 *  not check types (strongly typed GP) nor the position of ADF, module and argument
 *  primitives; use `GP-MutationShrinkConstrainedOp` (STGP library) in those cases.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.mutshrink.indpb` | Double | 0.05 | Probability that an individual is mutated. The key is the constructor's \c inMutationPbName. |
 *  The 0.05 default replaces the 0.1 of Beagle::EC::MutationOp, because this class
 *  registers the key first.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `mutationpb`, the
 *  register key of the mutation probability (default `gp.mutshrink.indpb`):
 *  \code{.xml}
 *  <GP-MutationShrinkOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized. Under
 *  OpenMP, Beagle::EC::MutationOp::operate() mutates the individuals in parallel,
 *  each thread with its own context, and so its own call stack; the system
 *  gives each thread its own randomizer.
 *
 *  \sa Beagle::GP::MutationInsertOp, Beagle::GP::MutationStandardOp,
 *      Beagle::EC::MutationOp
 */
class MutationShrinkOp : public Beagle::EC::MutationOp
{

public:

	//! GP::MutationShrinkOp allocator type.
	typedef AllocatorT<MutationShrinkOp, Beagle::EC::MutationOp::Alloc>
		Alloc;
	//! GP::MutationShrinkOp handle type.
	typedef PointerT<MutationShrinkOp, Beagle::EC::MutationOp::Handle>
		Handle;
	//! GP::MutationShrinkOp bag type.
	typedef ContainerT<MutationShrinkOp, Beagle::EC::MutationOp::Bag>
		Bag;

	explicit MutationShrinkOp(std::string inMutationPbName = "gp.mutshrink.indpb",
	                          std::string inName = "GP-MutationShrinkOp");
	//! Destructor.
	virtual ~MutationShrinkOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
};

}
}

#endif // Beagle_GP_MutationShrinkOp_hpp
