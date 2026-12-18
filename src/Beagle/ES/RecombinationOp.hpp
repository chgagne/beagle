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
 *  \file   Beagle/ES/RecombinationOp.hpp
 *  \brief  Definition of the class ES::RecombinationOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::ES::RecombinationOp, intermediate recombination of float
 *  vectors by their mean.
 */

#ifndef Beagle_ES_RecombinationOp_hpp
#define Beagle_ES_RecombinationOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"


namespace Beagle
{

namespace ES
{

/*!
 *  \class RecombinationOp Beagle/ES/RecombinationOp.hpp "Beagle/ES/RecombinationOp.hpp"
 *  \brief Intermediate recombination: the child is the component-wise mean of
 *    several float vector parents.
 *  \ingroup ESF
 *  \ingroup Op
 *
 *  RecombinationOp implements recombine() for Beagle::FltVec::FloatVector
 *  genotypes; the choice of the parents, the reproduction probability and the
 *  two ways of use (breeder or deme operator) come from
 *  Beagle::EC::RecombinationOp. It is the intermediate recombination
 *  \f$(\mu/\rho_I)\f$ of evolution strategies (Schwefel 1981), with
 *  \f$\rho\f$ = `es.recomb.nbind` parents per child, the same \f$\rho\f$
 *  parents for every component. With `es.recomb.nbind` = 0 the whole pool is
 *  averaged, which is global intermediate recombination.
 *
 *  \par Algorithm
 *  For \f$\rho\f$ parents \f$x^{(1)}, \dots, x^{(\rho)}\f$, component \e k of
 *  genotype \e j of the child is
 *  \f[ y_{j,k} = \frac{1}{|P_{j,k}|} \sum_{i \in P_{j,k}} x^{(i)}_{j,k}, \f]
 *  where \f$P_{j,k}\f$ is the set of parents whose genotype \e j has a component
 *  \e k. When all parents have the same shape this is the plain mean; with
 *  vectors of different lengths, the child takes the longest one and each
 *  component is averaged over the parents that have it. For example, parents
 *  (1, 2, 3) and (3, 4) give the child (2, 3, 3).
 *
 *  \par
 *  The child is a new individual made by the factory's `Individual` concept, with
 *  genotypes made by its `Genotype` concept, which must be a
 *  Beagle::FltVec::FloatVector (as the FltVec and ES packages set it). The child
 *  has the members the allocator gives it, not those of a parent; its fitness,
 *  if any, is invalidated by Beagle::EC::RecombinationOp.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `es.recomb.prob` | Double | 0.5 | Recombination probability: the breeding probability as a breeder, the probability that each individual is replaced as a deme operator. |
 *  | `es.recomb.nbind` | UInt | 0 | Number of parents \f$\rho\f$ per child; 0 means the whole pool. |
 *  Both are registered by Beagle::EC::RecombinationOp under the names given to
 *  the constructor (these are the defaults).
 *
 *  \par XML
 *  The optional attributes `recombpb` and `nbrindrecomb` give other register keys
 *  for the two parameters. As a leaf of a breeder tree, the operator draws its
 *  parents at random from the breeding pool, without repetition; with a child
 *  subtree, it calls the subtree once per parent:
 *  \code{.xml}
 *  <ES-RecombinationOp/>
 *  <ES-RecombinationOp recombpb="es.recomb.prob" nbrindrecomb="es.recomb.nbind">
 *    <SelectTournamentOp/>
 *  </ES-RecombinationOp>
 *  \endcode
 *
 *  \sa Beagle::ES::RecombinationWeightedOp, Beagle::SAES::RecombinationOp,
 *      Beagle::EC::RecombinationOp
 */
class RecombinationOp : public EC::RecombinationOp
{

public:

	//! ES::RecombinationOp allocator type.
	typedef AllocatorT<RecombinationOp, EC::RecombinationOp::Alloc>
		Alloc;
	//! ES::RecombinationOp handle type.
	typedef PointerT<RecombinationOp, EC::RecombinationOp::Handle>
		Handle;
	//! ES::RecombinationOp bag type.
	typedef ContainerT<RecombinationOp, EC::RecombinationOp::Bag>
		Bag;

	explicit RecombinationOp(std::string inRecombPbName = "es.recomb.prob",
	                         std::string inNumberRecombName = "es.recomb.nbind",
	                         std::string inName = "ES-RecombinationOp");
	//! Destructor.
	virtual ~RecombinationOp()
	{ }

	virtual Individual::Handle recombine(Individual::Bag& inIndivPool, Context& ioContext);
};

}
}

#endif // Beagle_ES_RecombinationOp_hpp
