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
 *  \file   Beagle/GP/CrossoverOp.hpp
 *  \brief  Definition of the class GP::CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::CrossoverOp, the subtree exchange crossover of GP.
 */

#ifndef Beagle_GP_CrossoverOp_hpp
#define Beagle_GP_CrossoverOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/CrossoverOp.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Tree.hpp"
#include "Beagle/GP/Individual.hpp"

namespace Beagle
{
namespace GP
{

/*!
 *  \class CrossoverOp Beagle/GP/CrossoverOp.hpp "Beagle/GP/CrossoverOp.hpp"
 *  \brief Subtree crossover: exchanges a randomly chosen subtree of one individual
 *    with one of another individual.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  The standard crossover of tree-based GP (Koza, 1992), and the default
 *  `CrossoverOp` concept of the GP package. It implements mate(); pairing the
 *  individuals, invalidating the fitness of the mated ones and recording the
 *  history are done by Beagle::EC::CrossoverOp, which uses it either as a
 *  standard operator (each individual of the deme joins the mating pool with
 *  probability `gp.cx.indpb`, and the pool is shuffled and mated by pairs) or as a
 *  breeder (two children of the breeder tree give the two parents, and the first
 *  one is returned).
 *
 *  \par Algorithm
 *  mate() makes up to `gp.try` attempts; the first one that respects the depth
 *  limit is applied, and if none does the individuals are left unchanged. Each
 *  attempt:
 *  -# draws a node uniformly among all the nodes of the first individual, which
 *     picks a tree with a probability proportional to its size;
 *  -# if that tree has more than one node, decides with probability
 *     `gp.cx.distrpb` that the crossover point is a branch (a node with children),
 *     and otherwise a leaf, and redraws the node uniformly in the tree until its
 *     kind matches; a tree of one node gives its root;
 *  -# draws the second point the same way in the second individual, among the
 *     trees that use the same primitive set as the first tree (the attempt fails
 *     if there is none);
 *  -# computes the depth of each tree after the exchange: the depth of the
 *     crossover point (Beagle::GP::Tree::setContextToNode(), root at depth 1) plus
 *     the depth of the incoming subtree, minus 1; the attempt fails if either
 *     goes over `gp.tree.maxdepth`;
 *  -# exchanges the subtrees (mateTrees()).
 *
 *  \par
 *  The choice of points follows Koza's 90 % branches, 10 % leaves with the
 *  default `gp.cx.distrpb` of 0.9. The depth test assumes that the parents
 *  respect the limit: only the paths through the crossover points change.
 *
 *  \par
 *  The exchange works directly on the prefix-order vectors of the two trees (see
 *  Beagle::GP::Tree): the subtree at node \e i of size \e s is the range
 *  [\e i, \e i + \e s). The operator swaps the first \f$\min(s_1, s_2)\f$ nodes of
 *  the two ranges, moves the nodes that the longer range has in excess into the
 *  other tree, and adds the size difference \f$s_2 - s_1\f$ to the subtree size of
 *  every ancestor of the first point (the call stack left by setContextToNode()
 *  without its top), and \f$s_1 - s_2\f$ to those of the second. The nodes inside
 *  the exchanged subtrees keep their sizes.
 *
 *  \par
 *  The operator does not validate the result: it does not check argument types
 *  (strongly typed GP) nor that ADF, module and argument nodes remain valid in
 *  their new tree. init() therefore refuses primitive sets that hold invokers or
 *  arguments; use `GP-CrossoverConstrainedOp` (STGP library), which validates
 *  each exchange, in those cases.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.cx.indpb` | Double | 0.8 | Probability that an individual takes part in a crossover; must be >= 0. The key is the constructor's \c inMatingPbName. |
 *  | `gp.cx.distrpb` | Float | 0.9 | Probability that a crossover point is a branch rather than a leaf. The key is the constructor's \c inDistribPbName. |
 *  | `gp.tree.maxdepth` | UInt | 17 | Maximum depth of a tree, root at depth 1. |
 *  | `gp.try` | UInt | 2 | Number of attempts to find crossover points that respect the depth limit; must be > 0. |
 *  `gp.tree.maxdepth` and `gp.try` are shared with the other GP operators that
 *  register them; the first registration gives the default. The 0.8 default of
 *  `gp.cx.indpb` replaces the 0.5 of Beagle::EC::CrossoverOp, because this class
 *  registers the key first.
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the register
 *  keys of the two probabilities (`matingpb`, default `gp.cx.indpb`; `distrpb`,
 *  default `gp.cx.distrpb`). In the main-loop set, or as a breeder with two
 *  selection operators as children:
 *  \code{.xml}
 *  <GP-CrossoverOp/>
 *  <GP-CrossoverOp matingpb="gp.cx.indpb" distrpb="gp.cx.distrpb"/>
 *  <GP-CrossoverOp>
 *    <SelectTournamentOp/>
 *    <SelectTournamentOp/>
 *  </GP-CrossoverOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, then init(), which checks the primitive
 *  sets. The parameters are read from the register at each mate(), so changes
 *  during a run apply at the next crossover. The draws use the system's
 *  randomizer through each parent's context. Under OpenMP,
 *  Beagle::EC::CrossoverOp::operate() mates the pairs in parallel, each thread with
 *  its own contexts, and so its own call stacks; the system gives each thread its
 *  own randomizer.
 *
 *  \sa Beagle::EC::CrossoverOp, Beagle::GP::Tree, Beagle::GP::MutationStandardOp
 */
class CrossoverOp : public Beagle::EC::CrossoverOp
{

public:

	//! GP::CrossoverOp allocator type.
	typedef AllocatorT<CrossoverOp, Beagle::EC::CrossoverOp::Alloc>
		Alloc;
	//! GP::CrossoverOp handle type.
	typedef PointerT<CrossoverOp, Beagle::EC::CrossoverOp::Handle>
		Handle;
	//! GP::CrossoverOp bag type.
	typedef ContainerT<CrossoverOp, Beagle::EC::CrossoverOp::Bag>
		Bag;

	explicit CrossoverOp(std::string inMatingPbName = "gp.cx.indpb",
	                     std::string inDistribPbName = "gp.cx.distrpb",
	                     std::string inName = "GP-CrossoverOp");
	//! Destructor.
	virtual ~CrossoverOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void init(Beagle::System& ioSystem);
	virtual bool mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
	                  Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:
	void checkNoInvokers(Beagle::System& ioSystem) const;
	void mateTrees(GP::Tree& ioTree1, unsigned int inNode1, GP::Context& ioContext1,
	               GP::Tree& ioTree2, unsigned int inNode2, GP::Context& ioContext2);

	Float::Handle mDistributionProba;  //!< Probability that a crossover point is a branch (`gp.cx.distrpb`).
	UInt::Handle  mMaxTreeDepth;       //!< Maximum tree depth (`gp.tree.maxdepth`).
	UInt::Handle  mNumberAttempts;     //!< Number of attempts per mating (`gp.try`).
	std::string   mDistribPbName;      //!< Register key of the branch probability.
};

}
}

#endif // Beagle_GP_CrossoverOp_hpp
