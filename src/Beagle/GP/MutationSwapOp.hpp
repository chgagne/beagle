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
 *  \file   Beagle/GP/MutationSwapOp.hpp
 *  \brief  Definition of the class GP::MutationSwapOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::MutationSwapOp, the point mutation that changes the
 *  primitive of one node.
 */

#ifndef Beagle_GP_MutationSwapOp_hpp
#define Beagle_GP_MutationSwapOp_hpp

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
 *  \class MutationSwapOp Beagle/GP/MutationSwapOp.hpp "Beagle/GP/MutationSwapOp.hpp"
 *  \brief Swap (point) mutation: replaces the primitive of a random node by one
 *    with the same number of arguments.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  The mutation changes one node and keeps the shape of the tree: the children of
 *  the node become the arguments of the new primitive. With `ADD(X, Y)`, a swap of
 *  the root can give `SUB(X, Y)`, and a swap of node 1 `ADD(Z, Y)`. It implements
 *  mutate(); choosing the individuals, invalidating the fitness of the mutated
 *  ones and recording the history are done by Beagle::EC::MutationOp, as a standard
 *  operator or as a breeder.
 *
 *  \par Algorithm
 *  mutate() makes a single attempt:
 *  -# draws a node uniformly among all the nodes of the individual, which picks a
 *     tree with a probability proportional to its size;
 *  -# if that tree has more than one node, decides with probability
 *     `gp.mutswap.distrpb` that the mutation point is a branch (a node with
 *     children), and otherwise a leaf, and redraws the node uniformly in the tree
 *     until its kind matches (a tree of two nodes or more has both kinds);
 *  -# draws a primitive with the same number of arguments from the tree's primitive
 *     set (Beagle::GP::PrimitiveSet::select()), and puts in the node the handle
 *     returned by its Beagle::GP::Primitive::giveReference() (a new constant for an
 *     ephemeral, for example). The individual is not mutated if no primitive has
 *     that number of arguments.
 *
 *  \par
 *  The drawn primitive can be the old one: the individual then counts as mutated
 *  although only a regenerated value, if any, changed. The tree is changed in place.
 *  The operator does not check types (strongly typed GP) nor the position of ADF,
 *  module and argument primitives; use `GP-MutationSwapConstrainedOp` (STGP
 *  library) in those cases.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.mutswap.indpb` | Double | 0.05 | Probability that an individual is mutated. The key is the constructor's \c inMutationPbName. |
 *  | `gp.mutswap.distrpb` | Float | 0.5 | Probability that the mutation point is a branch rather than a leaf. The key is the constructor's \c inDistribPbName. |
 *  The 0.05 default replaces the 0.1 of Beagle::EC::MutationOp, because this class
 *  registers the key first.
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the register
 *  keys of the two probabilities (`mutationpb`, default `gp.mutswap.indpb`;
 *  `distrpb`, default `gp.mutswap.distrpb`):
 *  \code{.xml}
 *  <GP-MutationSwapOp/>
 *  <GP-MutationSwapOp mutationpb="gp.mutswap.indpb" distrpb="gp.mutswap.distrpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized; the
 *  parameters are read from the register at each mutation. Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context; the system gives each thread its own
 *  randomizer.
 *
 *  \sa Beagle::GP::MutationSwapSubtreeOp, Beagle::GP::MutationStandardOp,
 *      Beagle::EC::MutationOp
 */
class MutationSwapOp : public Beagle::EC::MutationOp
{

public:

	//! GP::MutationSwapOp allocator type.
	typedef AllocatorT<MutationSwapOp, Beagle::EC::MutationOp::Alloc>
		Alloc;
	//! GP::MutationSwapOp handle type.
	typedef PointerT<MutationSwapOp, Beagle::EC::MutationOp::Handle>
		Handle;
	//! GP::MutationSwapOp bag type.
	typedef ContainerT<MutationSwapOp, Beagle::EC::MutationOp::Bag>
		Bag;

	explicit MutationSwapOp(std::string inMutationPbName = "gp.mutswap.indpb",
	                        std::string inDistribPbName = "gp.mutswap.distrpb",
	                        std::string inName = "GP-MutationSwapOp");
	//! Destructor.
	virtual ~MutationSwapOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Float::Handle mDistributionProba;  //!< Probability that the mutation point is a branch (`gp.mutswap.distrpb`).
	std::string   mDistribPbName;      //!< Register key of that probability.
};

}
}

#endif // Beagle_GP_MutationSwapOp_hpp
