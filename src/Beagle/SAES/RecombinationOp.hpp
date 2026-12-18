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
 *  \file   Beagle/SAES/RecombinationOp.hpp
 *  \brief  Definition of the class SAES::RecombinationOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::SAES::RecombinationOp, intermediate recombination of SA-ES
 *  vectors by their mean.
 */

#ifndef Beagle_SAES_RecombinationOp_hpp
#define Beagle_SAES_RecombinationOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \class RecombinationOp Beagle/SAES/RecombinationOp.hpp "Beagle/SAES/RecombinationOp.hpp"
 *  \brief Intermediate recombination of SA-ES vectors: the child's values and
 *    strategies are the means of the parents'.
 *  \ingroup SAESF
 *  \ingroup Op
 *
 *  The SA-ES counterpart of Beagle::ES::RecombinationOp: the same mean, applied
 *  to both members of every Beagle::SAES::Pair. The choice of the parents, the
 *  probability and the two ways of use come from Beagle::EC::RecombinationOp.
 *  Averaging the strategies as well as the values is the intermediate
 *  recombination \f$(\mu/\rho_I)\f$ of both object and strategy parameters
 *  (Schwefel 1981), with the same \f$\rho\f$ parents for every component;
 *  with `saes.recomb.nbind` = 0 the whole pool is averaged.
 *
 *  \par Algorithm
 *  For \f$\rho\f$ parents, pair \e k of genotype \e j of the child is
 *  \f[ \left(\frac{1}{|P_{j,k}|} \sum_{i \in P_{j,k}} x^{(i)}_{j,k},\quad
 *         \frac{1}{|P_{j,k}|} \sum_{i \in P_{j,k}} \sigma^{(i)}_{j,k}\right), \f]
 *  where \f$P_{j,k}\f$ is the set of parents whose genotype \e j has a pair
 *  \e k; the child takes the longest vector. For example, parents
 *  ((1, 0.5), (2, 1)) and ((3, 1.5)) give the child ((2, 1), (2, 1)).
 *  Before 4.0.0 each strategy sum started at 1 (the default strategy of a
 *  Beagle::SAES::Pair) instead of 0, so the child's step size was
 *  \f$(1 + \sum_i \sigma^{(i)}) / |P|\f$.
 *
 *  \par
 *  The child is a new individual made by the factory's `Individual` concept, with
 *  genotypes made by its `Genotype` concept, which must be a
 *  Beagle::SAES::PairVector (as the SA-ES package sets it). Its fitness, if any,
 *  is invalidated by Beagle::EC::RecombinationOp.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `saes.recomb.prob` | Double | 0.5 | Recombination probability: the breeding probability as a breeder, the probability that each individual is replaced as a deme operator. |
 *  | `saes.recomb.nbind` | UInt | 0 | Number of parents \f$\rho\f$ per child; 0 means the whole pool. |
 *  Both are registered by Beagle::EC::RecombinationOp under the names given to
 *  the constructor (these are the defaults).
 *
 *  \par XML
 *  The optional attributes `recombpb` and `nbrindrecomb` give other register
 *  keys. As a leaf of a breeder tree, the operator draws \f$\rho\f$ distinct
 *  parents at random from the breeding pool; with a child subtree, it calls the
 *  subtree once per parent. In the maxfctes example's
 *  `maxfctes-recombination.conf` (with `saes.recomb.nbind` = 2):
 *  \code{.xml}
 *  <SAES-MutationOp>
 *    <SAES-RecombinationOp/>
 *  </SAES-MutationOp>
 *  \endcode
 *
 *  \sa Beagle::SAES::RecombinationWeightedOp, Beagle::ES::RecombinationOp,
 *      Beagle::EC::RecombinationOp
 */
class RecombinationOp : public EC::RecombinationOp
{

public:

	//! SAES::RecombinationOp allocator type.
	typedef AllocatorT<RecombinationOp, EC::RecombinationOp::Alloc>
		Alloc;
	//! SAES::RecombinationOp handle type.
	typedef PointerT<RecombinationOp, EC::RecombinationOp::Handle>
		Handle;
	//! SAES::RecombinationOp bag type.
	typedef ContainerT<RecombinationOp, EC::RecombinationOp::Bag>
		Bag;

	explicit RecombinationOp(std::string inRecombPbName = "saes.recomb.prob",
	                         std::string inNumberRecombName = "saes.recomb.nbind",
	                         std::string inName = "SAES-RecombinationOp");
	//! Destructor.
	virtual ~RecombinationOp()
	{ }

	virtual Individual::Handle recombine(Individual::Bag& inIndivPool, Context& ioContext);
};

}
}

#endif // Beagle_SAES_RecombinationOp_hpp
