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
 *  \file   Beagle/GP/Individual.hpp
 *  \brief  Definition of the class GP::Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Individual, the GP individual: a bag of GP trees and a
 *  fitness.
 */

#ifndef Beagle_GP_Individual_hpp
#define Beagle_GP_Individual_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/GP/Tree.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class Individual Beagle/GP/Individual.hpp "Beagle/GP/Individual.hpp"
 *  \brief GP individual: one or more program trees and a fitness.
 *  \ingroup GPF
 *  \ingroup GPPop
 *
 *  A GP individual is a Beagle::Individual whose genotypes are
 *  Beagle::GP::Tree. Tree 0 is the main program, the one run() executes; the
 *  other trees, if any, are automatically defined functions (ADFs) that the main
 *  tree, or a tree of lower index, calls through Beagle::GP::ADF nodes. Each tree
 *  knows the index of the primitive set it draws from and its number of
 *  arguments (see Beagle::GP::Tree). The `symbreg-adfs.conf` example, which
 *  has one primitive set and builds 1 to 4 trees, may give an individual:
 *  \verbatim
    tree 0  primitive set 0, 0 arguments   main program, may call trees 1 and 2
    tree 1  primitive set 0, 2 arguments   ADF, may call tree 2
    tree 2  primitive set 0, 4 arguments   ADF, calls nothing
    \endverbatim
 *  The number of trees and their arguments are drawn by the initialization
 *  operator (Beagle::GP::InitializationOp); the variation operators keep them.
 *
 *  The class adds to Beagle::Individual typed access to the trees
 *  (operator[] returns a Beagle::GP::Tree::Handle), the random choice of trees
 *  and nodes used by the variation operators, execution (run()), validation of
 *  the trees against the constraints of their primitives (validate()), and
 *  conversion to C-like text (deparse()).
 *
 *  \par XML
 *  The type is `GP-Individual`; the element holds the fitness, then one
 *  `Genotype` element per tree (see Beagle::GP::Tree for the tree format):
 *  \code{.xml}
 *  <Individual type="GP-Individual">
 *    <Fitness type="FitnessSimple" valid="yes">0.83</Fitness>
 *    <Genotype type="GP-Tree" size="3" depth="2" primitSetId="0" nbArgs="0">
 *      <ADD><X/><X/></ADD>
 *    </Genotype>
 *  </Individual>
 *  \endcode
 *
 *  \par Threading
 *  run() and validate() change only the context passed in (its genotype, call
 *  stack and counters) and restore the genotype afterwards. Several threads can
 *  run the same individual with their own contexts, as long as its primitives
 *  keep their per-thread state apart (see Beagle::GP::EvaluationOp).
 *
 *  \sa Beagle::GP::Tree, Beagle::GP::Context, Beagle::GP::EvaluationOp
 */
class Individual : public Beagle::Individual
{

public:

	//! GP::Individual allocator type.
	typedef AllocatorT<GP::Individual, Beagle::Individual::Alloc> Alloc;
	//! GP::Individual handle type.
	typedef PointerT<GP::Individual, Beagle::Individual::Handle> Handle;
	//! GP::Individual bag type.
	typedef ContainerT<GP::Individual, Beagle::Individual::Bag> Bag;

	explicit Individual(unsigned int inN = 0, GP::Tree::Handle inModel = NULL);

	unsigned int               chooseRandomTree(GP::Context& ioContext) const;
	unsigned int               chooseRandomNode(unsigned int inTree, GP::Context& ioContext) const;
	unsigned int               chooseRandomNodeWithArgs(unsigned int inTree, GP::Context& ioContext) const;
	unsigned int               chooseRandomNodeWithoutArgs(unsigned int inTree, GP::Context& ioContext) const;
	std::string                deparse(GP::Context& ioContext, const std::string& inFunctionNamePrefix = "individual") const;
	virtual const std::string& getType() const;
	void                       run(GP::Datum& outResult, GP::Context& ioContext);
	bool                       validate(GP::Context& ioContext);

	/*!
	 *  \brief Returns a constant handle to a tree.
	 *  \param inN Index of the tree; checked against the size in Debug builds only.
	 *  \return Handle to tree \p inN.
	 */
	inline const GP::Tree::Handle& operator[](unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(size()) - 1);
		return castHandleT<GP::Tree>(std::vector<Pointer>::operator[](inN));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns a modifiable handle to a tree.
	 *  \param inN Index of the tree; checked against the size in Debug builds only.
	 *  \return Handle to tree \p inN, which can be replaced.
	 */
	inline GP::Tree::Handle& operator[](unsigned int inN)
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(size()) - 1);
		return castHandleT<GP::Tree>(std::vector<Pointer>::operator[](inN));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the depth of the deepest tree.
	 *  \return Maximum of Beagle::GP::Tree::getTreeDepth() over the trees (a single
	 *    node has depth 1); 0 if the individual has no tree.
	 */
	inline unsigned int getMaxTreeDepth() const
	{
		Beagle_StackTraceBeginM();
		unsigned int lDepth = 0;
		for(unsigned int i = 0; i < size(); ++i) lDepth = maxOf(lDepth, (*this)[i]->getTreeDepth());
		return lDepth;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of nodes of the individual.
	 *  \return Sum of the tree sizes.
	 */
	inline unsigned int getTotalNodes() const
	{
		Beagle_StackTraceBeginM();
		unsigned int lNumberNodes = 0;
		for(unsigned int i = 0; i < size(); ++i) lNumberNodes += (*this)[i]->size();
		return lNumberNodes;
		Beagle_StackTraceEndM();
	}
};

}
}

#endif // Beagle_GP_Individual_hpp
