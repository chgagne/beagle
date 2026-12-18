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
 *  \file   Beagle/GP/MutationStandardOp.hpp
 *  \brief  Definition of the class GP::MutationStandardOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::MutationStandardOp, the subtree mutation of GP.
 */

#ifndef Beagle_GP_MutationStandardOp_hpp
#define Beagle_GP_MutationStandardOp_hpp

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
#include "Beagle/GP/InitializationOp.hpp"
#include "Beagle/GP/InitHalfOp.hpp"

namespace Beagle
{
namespace GP
{

/*!
 *  \class MutationStandardOp Beagle/GP/MutationStandardOp.hpp "Beagle/GP/MutationStandardOp.hpp"
 *  \brief Standard (subtree) mutation: replaces the subtree at a random node by a
 *    newly grown one.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  The mutation of tree-based GP described by Koza (1992), and the default
 *  `MutationOp` concept of the GP package. It implements mutate(); choosing the
 *  individuals, invalidating the fitness of the mutated ones and recording the
 *  history are done by Beagle::EC::MutationOp, as a standard operator (each
 *  individual of the deme is mutated with probability `gp.mutstd.indpb`) or as a
 *  breeder. The new subtree is grown by an initialization operator held by the
 *  mutation, Beagle::GP::InitGrowOp unless another one is given to the
 *  constructor.
 *
 *  \par Algorithm
 *  mutate() makes a single attempt:
 *  -# draws a tree with a probability proportional to its size, then a node \e i
 *     uniformly in it (Beagle::GP::Individual::chooseRandomTree() and
 *     chooseRandomNode()); the root can be drawn, and the whole tree is then
 *     replaced;
 *  -# computes the depth \e d of node \e i (Beagle::GP::Tree::setContextToNode(),
 *     root at depth 1); if \e d exceeds `gp.tree.maxdepth`, which only happens to a
 *     tree already deeper than the limit, the individual is not mutated;
 *  -# bounds the depth of the new subtree: a subtree of depth \e h at depth \e d
 *     reaches depth \f$d + h - 1\f$, so
 *     \f$h \le \min(\mathtt{gp.tree.maxdepth} - d + 1,\ \mathtt{gp.mutstd.maxdepth})\f$;
 *  -# copies the nodes before \e i into a new tree, which replaces the old one in
 *     the individual, grows the subtree at the end of the new tree with the
 *     initialization operator's Beagle::GP::InitializationOp::initTree() (minimum
 *     depth 1, the bound above as maximum), then appends the nodes after the old
 *     subtree, and recomputes the subtree sizes with
 *     Beagle::GP::Tree::fixSubTreeSize().
 *
 *  \par
 *  While the subtree is grown, the context's genotype is the new tree, which holds
 *  the nodes before \e i and then the nodes grown so far, and its call stack holds
 *  the ancestors of \e i, then those pushed by the initialization: primitives
 *  that look at their position, such as Beagle::GP::Module, find all their
 *  ancestors there. Until 4.0 the subtree was grown in a separate tree, whose
 *  indices did not name nodes of the context's genotype. With Beagle::GP::InitGrowOp and `gp.init.kozagrow` set, the
 *  minimum depth of the subtree is 2 unless the bound is 1. Until 4.0, the depth
 *  of the parent of \e i was taken for \e d, so a mutation could make the tree
 *  one level deeper than the limit.
 *
 *  \par
 *  The operator does not check types (strongly typed GP) nor the position of ADF,
 *  module and argument primitives in the grown subtree beyond what the
 *  initialization operator does; use `GP-MutationStandardConstrainedOp` (STGP
 *  library) in those cases.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.mutstd.indpb` | Double | 0.05 | Probability that an individual is mutated. The key is the constructor's \c inMutationPbName. |
 *  | `gp.mutstd.maxdepth` | UInt | 5 | Maximum depth of a grown subtree. The key is the constructor's \c inMaxRegenDepthName. |
 *  | `gp.tree.maxdepth` | UInt | 17 | Maximum depth of a tree, root at depth 1. |
 *  The 0.05 default replaces the 0.1 of Beagle::EC::MutationOp, because this class
 *  registers the key first. `gp.tree.maxdepth` is shared with the other GP
 *  operators. The initialization operator registers its own parameters (for
 *  Beagle::GP::InitGrowOp, the `gp.init.*` keys, `gp.init.kozagrow` among them).
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the register
 *  keys of the mutation probability (`mutationpb`, default `gp.mutstd.indpb`) and of
 *  the maximum regeneration depth (`maxdepth`, default `gp.mutstd.maxdepth`). The
 *  initialization operator is not part of the XML.
 *  \code{.xml}
 *  <GP-MutationStandardOp/>
 *  <GP-MutationStandardOp mutationpb="gp.mutstd.indpb" maxdepth="gp.mutstd.maxdepth"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() registers the initialization operator's parameters and then
 *  its own, once per System, when the evolver is initialized; init() initializes
 *  the initialization operator. The parameters are read from the register at each
 *  mutation. Under OpenMP, Beagle::EC::MutationOp::operate() mutates the
 *  individuals in parallel, each thread with its own context, and so its own
 *  call stack, and with its own randomizer, which the system gives each thread;
 *  the initialization operator is shared, and its initTree() is const.
 *
 *  \sa Beagle::GP::InitGrowOp, Beagle::GP::MutationShrinkOp,
 *      Beagle::GP::MutationInsertOp, Beagle::EC::MutationOp
 */
class MutationStandardOp : public Beagle::EC::MutationOp
{

public:

	//! GP::MutationStandardOp allocator type.
	typedef AllocatorT<MutationStandardOp, Beagle::EC::MutationOp::Alloc>
		Alloc;
	//! GP::MutationStandardOp handle type.
	typedef PointerT<MutationStandardOp, Beagle::EC::MutationOp::Handle>
		Handle;
	//! GP::MutationStandardOp bag type.
	typedef ContainerT<MutationStandardOp, Beagle::EC::MutationOp::Bag>
		Bag;

	explicit MutationStandardOp(GP::InitializationOp::Handle inInitOp = new Beagle::GP::InitGrowOp,
	                            std::string                  inMutationPbName = "gp.mutstd.indpb",
	                            std::string                  inMaxRegenDepthName = "gp.mutstd.maxdepth",
	                            std::string                  inName = "GP-MutationStandardOp");
	//! Destructor.
	virtual ~MutationStandardOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
	virtual void init(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	GP::InitializationOp::Handle mInitOp;                //!< Initialization operator that grows the new subtrees.
	UInt::Handle                 mMaxRegenerationDepth;  //!< Maximum depth of a grown subtree (`gp.mutstd.maxdepth`).
	UInt::Handle                 mMaxTreeDepth;          //!< Maximum tree depth (`gp.tree.maxdepth`).
	std::string                  mMaxRegenDepthName;     //!< Register key of the maximum regeneration depth.
};

}
}

#endif // Beagle_GP_MutationStandardOp_hpp
