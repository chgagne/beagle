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
 *  \file   Beagle/GP/InitializationOp.hpp
 *  \brief  Definition of the class GP::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::InitializationOp, the base class of the operators that
 *  create random GP individuals.
 */

#ifndef Beagle_GP_InitializationOp_hpp
#define Beagle_GP_InitializationOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/BreederOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/String.hpp"
#include "Beagle/Core/Individual.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class InitializationOp Beagle/GP/InitializationOp.hpp "Beagle/GP/InitializationOp.hpp"
 *  \brief Base class of the GP initialization operators: draws the shape of an
 *    individual (trees, arguments, depths) and lets a subclass grow each tree.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 *
 *  Beagle::EC::InitializationOp fills each deme with `ec.pop.size` new
 *  individuals (seeds read from `ec.init.seedsfile` first, if any) and calls
 *  initIndividual() on each. This class implements initIndividual() for GP and
 *  leaves the construction of one tree, initTree(), to its subclasses:
 *  Beagle::GP::InitFullOp, Beagle::GP::InitGrowOp and Beagle::GP::InitHalfOp,
 *  and their strongly typed versions in the STGP library. The same initTree() is
 *  used by Beagle::GP::MutationStandardOp to grow the replacement subtree.
 *
 *  \par Algorithm
 *  For one individual, initIndividual():
 *  -# draws the number of trees \e N uniformly in
 *     [`gp.init.mintree`, `gp.init.maxtree`] and allocates them with the
 *     factory's `Genotype` concept (Beagle::GP::Tree);
 *  -# gives tree \e i the primitive set \e i of the primitive super set, or the
 *     last set when there are fewer sets than trees;
 *  -# draws the number of arguments of tree \e i uniformly between element \e i
 *     of `gp.tree.minargs` and of `gp.tree.maxargs` (the last element when the
 *     array is shorter). The defaults `0/2` give the main tree no argument and
 *     each ADF tree exactly 2;
 *  -# for each tree in turn, sets the context's genotype to it, empties the call
 *     stack, draws a depth \e d uniformly in
 *     [`gp.init.mindepth`, `gp.init.maxdepth`], and calls
 *     initTree(tree, `gp.init.mindepth`, \e d, context).
 *
 *  \par
 *  Drawing \e d for each tree is the "ramped" part of Koza's (1992) ramped
 *  half-and-half: the population mixes trees of all depths in the range, the
 *  subclass deciding how the tree fills its depth. Depths count from 1 (a single
 *  node has depth 1, as in Beagle::GP::Tree::getTreeDepth()), so with the
 *  defaults the trees have depth 2 to 5. The randomizer is used in that order:
 *  trees, then arguments of every tree, then depth and content of each tree.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.init.maxdepth` | UInt | 5 | Largest depth drawn for a new tree. |
 *  | `gp.init.mindepth` | UInt | 2 | Smallest depth drawn for a new tree, and the minimum passed to initTree(); must be greater than 0 (checked in every build) and at most `gp.init.maxdepth` (checked in every build). |
 *  | `gp.init.maxtree` | UInt | 1 | Largest number of trees of a new individual. |
 *  | `gp.init.mintree` | UInt | 1 | Smallest number of trees; at most `gp.init.maxtree` (checked in every build). |
 *  | `gp.tree.maxargs` | UIntArray | 0/2 | Largest number of arguments of tree \e i, element \e i, the last element applying to the further trees; not empty (checked in every build). |
 *  | `gp.tree.minargs` | UIntArray | 0/2 | Smallest number of arguments of tree \e i, same layout; each element at most the one of `gp.tree.maxargs` (checked in every build). |
 *  The operator also uses `ec.pop.size` and `ec.init.seedsfile`, registered by
 *  Beagle::EC::InitializationOp, and the reproduction probability
 *  (`ec.repro.prob` by default, the name given to the constructor), which
 *  matters only when the operator is a breeder. In a Release build, a minimum
 *  greater than its maximum is not detected and the draw gives a meaningless
 *  value.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `repropb`, the
 *  register key of the reproduction probability:
 *  \code{.xml}
 *  <GP-InitHalfOp/>
 *  <GP-InitHalfOp repropb="my.repro.prob"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System; the parameters are read at each
 *  initIndividual(), so a change during the run applies to the next individual.
 *  Initialization runs in one thread, with the system's randomizer.
 *
 *  \sa Beagle::EC::InitializationOp, Beagle::GP::InitFullOp,
 *      Beagle::GP::InitGrowOp, Beagle::GP::InitHalfOp, Beagle::GP::Tree
 */
class InitializationOp : public Beagle::EC::InitializationOp
{

public:

	//! InitializationOp allocator type.
	typedef AbstractAllocT<InitializationOp, Beagle::EC::InitializationOp::Alloc>
		Alloc;
	//! InitializationOp handle type.
	typedef PointerT<InitializationOp, Beagle::EC::InitializationOp::Handle>
		Handle;
	//! InitializationOp  bag type.
	typedef ContainerT<InitializationOp, Beagle::EC::InitializationOp::Bag>
		Bag;

	explicit InitializationOp(std::string inReproProbaName = "ec.repro.prob",
	                          std::string inName = "GP-InitializationOp");
	//! Destructor.
	virtual ~InitializationOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void initIndividual(Beagle::Individual& outIndividual, Beagle::Context& ioContext);

	/*!
	 *  \brief Builds the nodes of one tree; defined by each initialization method.
	 *  \param outTree Tree to fill, the context's genotype; its primitive set
	 *    index and number of arguments are already set. The nodes are appended to
	 *    it: it is empty in initIndividual(), and holds the nodes before the
	 *    mutated one in Beagle::GP::MutationStandardOp.
	 *  \param inMinDepth Minimum depth asked (initIndividual() passes
	 *    `gp.init.mindepth`; Beagle::GP::MutationStandardOp passes 1). A method may
	 *    ignore it.
	 *  \param inMaxDepth Maximum depth of the tree, at least 1 (initIndividual()
	 *    passes the depth drawn for this tree).
	 *  \param ioContext GP context; its genotype and genotype index name the tree
	 *    being built (or, in a mutation, the tree being changed), which the
	 *    primitives may read when they are drawn. Its call stack holds the
	 *    ancestors of the position of the new tree (empty in initIndividual()); the
	 *    methods push each node while its children are built and leave the stack
	 *    as they found it.
	 *  \return Number of nodes added.
	 */
	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const = 0;

protected:

	UInt::Handle      mMaxTreeDepth;     //!< Maximum depth of the initialized trees (`gp.init.maxdepth`).
	UInt::Handle      mMinTreeDepth;     //!< Minimum depth of the initialized trees (`gp.init.mindepth`).
	UInt::Handle      mMaxNumberTrees;   //!< Maximum number of trees of a new individual (`gp.init.maxtree`).
	UInt::Handle      mMinNumberTrees;   //!< Minimum number of trees of a new individual (`gp.init.mintree`).
	UIntArray::Handle mMaxTreeArgs;      //!< Maximum number of arguments of each tree (`gp.tree.maxargs`).
	UIntArray::Handle mMinTreeArgs;      //!< Minimum number of arguments of each tree (`gp.tree.minargs`).
};

}
}

#endif // Beagle_GP_InitializationOp_hpp
