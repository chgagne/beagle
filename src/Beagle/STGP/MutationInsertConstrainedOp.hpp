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
 *  \file   Beagle/STGP/MutationInsertConstrainedOp.hpp
 *  \brief  Definition of the class STGP::MutationInsertConstrainedOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::STGP::MutationInsertConstrainedOp, the insert mutation that
 *  keeps the trees valid.
 */

#ifndef Beagle_STGP_MutationInsertConstrainedOp_hpp
#define Beagle_STGP_MutationInsertConstrainedOp_hpp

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
#include "Beagle/GP/MutationInsertOp.hpp"


namespace Beagle
{
namespace STGP
{

/*!
 *  \class MutationInsertConstrainedOp Beagle/STGP/MutationInsertConstrainedOp.hpp "Beagle/STGP/MutationInsertConstrainedOp.hpp"
 *  \brief Insert mutation that keeps the trees valid: a new branch is put above a
 *    node, which becomes one of its arguments.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *
 *  The constrained version of Beagle::GP::MutationInsertOp. The mutation makes a
 *  tree one level deeper along one path: a randomly chosen subtree is moved one
 *  level down, under a new branch primitive, and the other arguments of the new
 *  branch are filled with terminals:
 *  \verbatim
     before          after (new branch g, subtree kept as its 2nd argument)
       f                f
      / \              / \
     a   s            a   g
        / \              /|\
       x   y            t s u
                         / \
                        x   y
    \endverbatim
 *  Each new primitive is validated; an attempt in which one is refused is
 *  abandoned. Probability, depth limit and number of attempts come from
 *  Beagle::GP::MutationInsertOp; this class replaces mutate().
 *
 *  \par Algorithm
 *  mutate() makes up to `gp.try` attempts; the first that succeeds is kept, and
 *  if none does the individual is unchanged. Each attempt:
 *  -# chooses a tree with a probability proportional to its size
 *     (Beagle::GP::Individual::chooseRandomTree()) and a node \e s uniformly in it;
 *  -# fails if \f$u + d > D\f$, where \e u is the depth of \e s (root at depth
 *     1), \e d the depth of the subtree it roots and \e D `gp.tree.maxdepth`: the
 *     subtree moves one level down;
 *  -# starts a new tree, from the genotype concept's allocator, with the
 *     primitive set index and number of arguments of the old one, and copies the
 *     nodes that precede \e s;
 *  -# draws a branch primitive \e g from the tree's primitive set, with the set's
 *     weights and without regard to types (Beagle::GP::PrimitiveSet::select());
 *     appends it at the position of \e s and validates it there (return type
 *     against the parent's argument type or the tree's root type, ADF and module
 *     rules); a refusal fails the attempt;
 *  -# draws the argument rank \e k of \e g that receives the subtree, uniformly;
 *     then fills the arguments in order: rank \e k with the original subtree,
 *     validated as a whole with Beagle::GP::Tree::validateSubTree() (its root must
 *     match the type of argument \e k), every other rank with a terminal drawn
 *     like \e g and validated; a refusal fails the attempt;
 *  -# copies the nodes that follow the subtree, adds the number of arguments of
 *     \e g (one branch plus the new terminals) to the subtree size of every
 *     ancestor of \e s, and puts the new tree in the individual in place of the
 *     old one.
 *
 *  \par
 *  The primitives are drawn without regard to types and refused afterwards, so
 *  with many types most attempts can fail; raise `gp.try` in that case. The new
 *  tree object does not keep a root type set on the old one with
 *  Beagle::GP::Tree::setRootType(); it falls back to the primitive set's root
 *  type.
 *
 *  \par Register parameters
 *  No parameter of its own. It uses those of Beagle::GP::MutationInsertOp:
 *  `gp.mutinsert.indpb` (Double, 0.05; the constructor's \c inMutationPbName),
 *  the probability that an individual is mutated; `gp.tree.maxdepth` (UInt, 17);
 *  and `gp.try` (UInt, 2), the number of attempts (0 means no mutation).
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `mutationpb`,
 *  the register key of the mutation probability (see Beagle::EC::MutationOp). In
 *  the main-loop set, or as a breeder with one child:
 *  \code{.xml}
 *  <GP-MutationInsertConstrainedOp/>
 *  <GP-MutationInsertConstrainedOp mutationpb="gp.mutinsert.indpb">
 *    <SelectTournamentOp/>
 *  </GP-MutationInsertConstrainedOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The parameters are read at each mutate(). Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context and randomizer.
 *
 *  \sa Beagle::GP::MutationInsertOp, Beagle::STGP::MutationShrinkConstrainedOp
 */
class MutationInsertConstrainedOp : public Beagle::GP::MutationInsertOp
{

public:

	//! STGP::MutationInsertConstrainedOp allocator type.
	typedef AllocatorT<MutationInsertConstrainedOp, Beagle::GP::MutationInsertOp::Alloc>
		Alloc;
	//! STGP::MutationInsertConstrainedOp handle type.
	typedef PointerT<MutationInsertConstrainedOp, Beagle::GP::MutationInsertOp::Handle>
		Handle;
	//! STGP::MutationInsertConstrainedOp bag type.
	typedef ContainerT<MutationInsertConstrainedOp, Beagle::GP::MutationInsertOp::Bag>
		Bag;

	explicit MutationInsertConstrainedOp(std::string inMutationPbName = "gp.mutinsert.indpb",
	                                     std::string inName = "GP-MutationInsertConstrainedOp");
	//! Destructor.
	virtual ~MutationInsertConstrainedOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
};

}
}

#endif // Beagle_STGP_MutationInsertConstrainedOp_hpp
