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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/BreederOp.hpp
 *  \brief  Definition of the class BreederOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BreederOp, the interface of the operators that can be nodes of
 *  a breeder tree.
 */

#ifndef Beagle_Core_BreederOp_hpp
#define Beagle_Core_BreederOp_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/BreederNode.hpp"
#include "Beagle/Core/Double.hpp"


namespace Beagle
{

/*!
 *  \class BreederOp Beagle/Core/BreederOp.hpp "Beagle/Core/BreederOp.hpp"
 *  \brief Operator that can work one individual at a time, as a node of a breeder tree.
 *  \ingroup Core
 *  \ingroup Op
 *
 *  A breeder operator can be used in two ways:
 *  - as an ordinary Beagle::Operator in an operator set of the evolver, where
 *    operate() applies it to a whole deme in place (a crossover operator
 *    mates individuals of the deme with the crossover probability, for instance);
 *  - as a node of the breeder tree of a replacement strategy
 *    (Beagle::ReplacementStrategyOp), where breed() produces one individual at a
 *    time from a breeding pool, by calling the operators of its child nodes.
 *  The tree, its structure and the way it is walked are described in
 *  Beagle::BreederNode.
 *
 *  A subclass implements:
 *  - breed(): obtain individuals from the child nodes (or, for a selection
 *    operator, from the pool), apply the operation, return one individual. The
 *    returned individual is a new one or a copy: breed() does not modify the
 *    individuals of the pool, which the replacement strategy may still be using
 *    (Beagle::EC::GenerationalOp replaces the deme once all the new individuals
 *    are produced, Beagle::EC::SteadyStateOp one individual at a time);
 *  - getBreedingProba(): the weight of the operator when it is a top-level node,
 *    used by the replacement strategy to choose which top-level node produces each
 *    new individual. Operators usually return the value of a register parameter
 *    (`ec.repro.prob` for selection operators, the crossover or mutation
 *    probability for variation operators); pass-through operators, such as the
 *    evaluation operators, return the probability of their child;
 *  - operate(), for the use as an ordinary operator.
 *
 *  \par XML
 *  A breeder operator is written as an element named after its type, whose
 *  attributes (such as the names of the register keys it uses) are written by
 *  writeContent(). Inside a breeder tree, Beagle::BreederNode::write() writes the
 *  element and puts the elements of the child nodes inside it.
 */
class BreederOp : public Operator
{

public:

	//! BreederOp allocator type.
	typedef AbstractAllocT<BreederOp, Operator::Alloc>
		Alloc;
	//! BreederOp handle type.
	typedef PointerT<BreederOp, Operator::Handle>
		Handle;
	//! BreederOp bag type.
	typedef ContainerT<BreederOp, Operator::Bag>
		Bag;

	BreederOp(std::string inName = "Unnamed");
	//! Destroys the operator.
	virtual ~BreederOp()
	{ }

	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Produces one individual, using the operators of the child nodes.
	 *  \param inBreedingPool Individuals to breed from, usually the current deme;
	 *    its individuals are not modified.
	 *  \param inChild First child of this operator's node in the breeder tree (the
	 *    other children are its siblings); NULL for a leaf.
	 *  \param ioContext Evolutionary context; implementations may set its individual
	 *    handle and index.
	 *  \return The bred individual, which the replacement strategy puts in the new
	 *    deme.
	 */
	virtual Individual::Handle breed(Individual::Bag&    inBreedingPool,
	                                 BreederNode::Handle inChild,
	                                 Context&            ioContext) = 0;

	/*!
	 *  \brief Returns the weight of this operator when its node is chosen among the
	 *    top-level nodes of a breeder tree.
	 *  \param inChild First child of this operator's node, for operators that return
	 *    the probability of their child; NULL for a leaf.
	 *  \return Breeding probability, in [0,1] for the built-in operators; the
	 *    replacement strategy logs a message when the top-level weights do not sum
	 *    to 1.
	 */
	virtual double getBreedingProba(BreederNode::Handle inChild) = 0;

	/*!
	 *  \brief Applies the operator to a whole deme, as an ordinary operator.
	 *  \param ioDeme Deme modified.
	 *  \param ioContext Evolutionary context of the operation.
	 */
	virtual void operate(Deme& ioDeme, Context& ioContext) = 0;
};

}


#endif // Beagle_Core_BreederOp_hpp
