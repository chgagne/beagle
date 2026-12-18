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
 *  \file   Beagle/STGP/CrossoverConstrainedOp.hpp
 *  \brief  Definition of the class STGP::CrossoverConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::STGP::CrossoverConstrainedOp, the subtree crossover that
 *  keeps the trees valid.
 */

#ifndef Beagle_STGP_CrossoverConstrainedOp_hpp
#define Beagle_STGP_CrossoverConstrainedOp_hpp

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
#include "Beagle/GP/CrossoverOp.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

namespace Beagle
{
namespace STGP
{

/*!
 *  \class CrossoverConstrainedOp Beagle/STGP/CrossoverConstrainedOp.hpp "Beagle/STGP/CrossoverConstrainedOp.hpp"
 *  \brief Subtree crossover that only exchanges subtrees of matching types and
 *    keeps the trees valid.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *
 *  The constrained version of Beagle::GP::CrossoverOp, and the default
 *  `CrossoverOp` concept once Beagle::STGP::PackageConstrained is installed. It is
 *  the crossover to use with strongly typed primitives, ADFs, ADF arguments or
 *  modules: Beagle::GP::CrossoverOp refuses primitive sets that hold invokers or
 *  arguments, and init() here does not. Pairing, fitness invalidation and history
 *  come from Beagle::EC::CrossoverOp, as for the plain crossover; this class
 *  replaces mate().
 *
 *  \par Algorithm
 *  mate() makes up to `gp.try` attempts; the first one whose result is valid is
 *  kept, and if none is the individuals are left unchanged. Each attempt:
 *  -# draws the first point as Beagle::GP::CrossoverOp does: a node uniformly
 *     among all the nodes of the first individual, then, if its tree has more
 *     than one node, a branch with probability `gp.cx.distrpb` (a leaf otherwise),
 *     redrawing the node uniformly in the tree until its kind matches;
 *  -# draws the kind of the second point (branch with probability
 *     `gp.cx.distrpb`);
 *  -# computes the depth limits that the second point must meet so that neither
 *     tree goes over the maximum depth \f$D\f$ (`gp.tree.maxdepth`). With
 *     \f$u_i\f$ the depth of point \e i in its tree (root at depth 1, from
 *     Beagle::GP::Tree::setContextToNode()) and \f$d_i\f$ the depth of the subtree
 *     it roots, the trees after the exchange have depths of at most
 *     \f$u_1 + d_2 - 1\f$ and \f$u_2 + d_1 - 1\f$ along the changed paths, so the
 *     second point needs \f$d_2 \le D + 1 - u_1\f$ and \f$u_2 \le D + 1 - d_1\f$
 *     (the two conditions of Beagle::GP::CrossoverOp). A limit is 0, so that no
 *     node qualifies, when \f$u_1\f$ or \f$d_1\f$ is already greater than \f$D\f$;
 *  -# lists the **candidates** for the second point: every node of the trees of
 *     the second individual that use the same primitive set as the first tree,
 *     of the drawn kind (any node of a tree of one node), within the two depth
 *     limits, and whose return type equals the first point's return type (a NULL
 *     type on either side matches anything). The second point is drawn uniformly
 *     among them (selectNodeToMateWithType()); the attempt fails if there is none;
 *  -# exchanges the two subtrees (Beagle::GP::CrossoverOp::mateTrees()), then
 *     validates, with Beagle::GP::Tree::validateSubTree(), the subtree now at the
 *     first point in the first tree and the one at the second point in the second
 *     tree. If either is refused (an argument type deeper in the subtree, an ADF
 *     call or argument that is not allowed in its new tree, a nested module), the
 *     exchange is undone by calling mateTrees() again on the same points, and the
 *     next attempt starts.
 *
 *  \par
 *  The depth limits and the type are tested before the second point is drawn, so
 *  an attempt fails on depth only when no node at all meets the limits; in
 *  Beagle::GP::CrossoverOp the second point is drawn first and the attempt fails
 *  if it breaks the limit. Since the candidates of all eligible trees go in one
 *  list, a tree of the second individual is chosen with a probability
 *  proportional to its number of candidates. Typed crossover follows Montana
 *  (1995): the second point must return the type of the first.
 *
 *  \par Register parameters
 *  No parameter of its own. It uses those of Beagle::GP::CrossoverOp:
 *  `gp.cx.indpb` (Double, 0.8, the constructor's \c inMatingPbName),
 *  `gp.cx.distrpb` (Float, 0.9, the constructor's \c inDistribPbName),
 *  `gp.tree.maxdepth` (UInt, 17) and `gp.try` (UInt, 2, must be > 0).
 *
 *  \par XML
 *  As for Beagle::GP::CrossoverOp, with the optional attributes `matingpb` and
 *  `distrpb` (register keys of the two probabilities), in the main-loop set or as
 *  a breeder:
 *  \code{.xml}
 *  <GP-CrossoverConstrainedOp/>
 *  <GP-CrossoverConstrainedOp>
 *    <SelectTournamentOp/>
 *    <SelectTournamentOp/>
 *  </GP-CrossoverConstrainedOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As for Beagle::GP::CrossoverOp: the parameters are read at each mate(), the
 *  draws use the randomizer of each parent's context, and under OpenMP the pairs
 *  are mated in parallel with one context pair per thread. The validation reads
 *  the trees of each context's individual (ADF checks), which
 *  Beagle::EC::CrossoverOp and the selection breeders set to the parents.
 *
 *  \sa Beagle::GP::CrossoverOp, Beagle::GP::Tree::validateSubTree(),
 *      Beagle::STGP::PackageConstrained
 */
class CrossoverConstrainedOp : public Beagle::GP::CrossoverOp
{

public:

	//! STGP::CrossoverConstrainedOp allocator type.
	typedef AllocatorT<CrossoverConstrainedOp, Beagle::GP::CrossoverOp::Alloc>
		Alloc;
	//! STGP::CrossoverConstrainedOp handle type.
	typedef PointerT<CrossoverConstrainedOp, Beagle::GP::CrossoverOp::Handle>
		Handle;
	//! STGP::CrossoverConstrainedOp bag type.
	typedef ContainerT<CrossoverConstrainedOp, Beagle::GP::CrossoverOp::Bag>
		Bag;

	explicit CrossoverConstrainedOp(std::string inMatingPbName = "gp.cx.indpb",
	                                std::string inDistribPbName = "gp.cx.distrpb",
	                                std::string inName = "GP-CrossoverConstrainedOp");
	//! Destructor.
	virtual ~CrossoverConstrainedOp()
	{ }

	virtual void init(Beagle::System& ioSystem);
	virtual bool mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
	                  Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2);

protected:


	unsigned int buildRoulette(RouletteT<std::pair<unsigned int, unsigned int>>& ioRoulette,
	                           bool                                              inSelectABranch,
	                           unsigned int                                      inMaxDepthDown,
	                           unsigned int                                      inMaxDepthUp,
	                           unsigned int                                      inMaxSubTreeSize,
	                           unsigned int                                      inActualIndex,
	                           GP::Tree&                                         inTree,
	                           GP::Context&                                      ioContext) const;

	bool selectNodeToMate(unsigned int&   outSelectTreeIndex,
	                      unsigned int&   outSelectNodeIndex,
	                      bool            inSelectABranch,
	                      unsigned int    inPrimitSetIndex,
	                      unsigned int    inMaxDepthDown,
	                      unsigned int    inMaxDepthUp,
	                      unsigned int    inMaxSubTreeSize,
	                      GP::Individual& inIndividual,
	                      GP::Context&    ioContext) const;

#ifdef BEAGLE_HAVE_RTTI
	unsigned int buildRouletteWithType(RouletteT<std::pair<unsigned int, unsigned int>>& ioRoulette,
	                                   bool                                              inSelectABranch,
	                                   const std::type_info*                             inNodeReturnType,
	                                   unsigned int                                      inMaxDepthDown,
	                                   unsigned int                                      inMaxDepthUp,
	                                   unsigned int                                      inMaxSubTreeSize,
	                                   unsigned int                                      inActualIndex,
	                                   GP::Tree&                                         inTree,
	                                   GP::Context&                                      ioContext) const;

	bool selectNodeToMateWithType(unsigned int&         outSelectTreeIndex,
	                              unsigned int&         outSelectNodeIndex,
	                              bool                  inSelectABranch,
	                              const std::type_info* inNodeReturnType,
	                              unsigned int          inPrimitSetIndex,
	                              unsigned int          inMaxDepthDown,
	                              unsigned int          inMaxDepthUp,
	                              unsigned int          inMaxSubTreeSize,
	                              GP::Individual&       inIndividual,
	                              GP::Context&          ioContext) const;
#endif // BEAGLE_HAVE_RTTI
};

}
}

#endif // Beagle_STGP_CrossoverConstrainedOp_hpp
