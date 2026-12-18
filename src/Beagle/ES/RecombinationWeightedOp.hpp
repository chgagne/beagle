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
 *  \file   Beagle/ES/RecombinationWeightedOp.hpp
 *  \brief  Definition of the class ES::RecombinationWeightedOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::ES::RecombinationWeightedOp, recombination of float vectors
 *  by a mean weighted by fitness rank.
 */

#ifndef Beagle_ES_RecombinationWeightedOp_hpp
#define Beagle_ES_RecombinationWeightedOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"


namespace Beagle
{

namespace ES
{

/*!
 *  \class RecombinationWeightedOp Beagle/ES/RecombinationWeightedOp.hpp "Beagle/ES/RecombinationWeightedOp.hpp"
 *  \brief Weighted intermediate recombination: the child is a mean of float
 *    vector parents weighted by their fitness rank.
 *  \ingroup ESF
 *  \ingroup Op
 *
 *  Like Beagle::ES::RecombinationOp, but better parents weigh more. The choice
 *  of the parents, the probability and the two ways of use come from
 *  Beagle::EC::RecombinationOp. The weights are the logarithmic rank weights of
 *  CMA-ES (Hansen and Ostermeier, 2001). CMA-ES applies them to the \f$\mu\f$
 *  best of \f$\lambda\f$ offspring to move its mean; here they apply to
 *  whichever \f$\rho\f$ parents the operator receives, and there is no
 *  covariance adaptation.
 *
 *  \par Algorithm
 *  -# Sorts a copy of the \f$\rho\f$ parents by fitness, best first, the
 *     parents without a valid fitness last (std::stable_sort, with
 *     Beagle::IsMorePointerPredicate among valid fitnesses, so parents of equal
 *     fitness keep their pool order).
 *  -# Gives the parent of rank \f$i\f$ (1 = best) the weight
 *     \f$w_i = \ln(\rho + 1) - \ln i\f$, which is positive and decreasing.
 *  -# Sets component \e k of genotype \e j of the child to
 *     \f[ y_{j,k} = \frac{\sum_{i \in P_{j,k}} w_i\, x^{(i)}_{j,k}}{\sum_{i \in P_{j,k}} w_i}, \f]
 *     where \f$P_{j,k}\f$ is the set of parents whose genotype \e j has a
 *     component \e k (vectors of different lengths are handled as in
 *     Beagle::ES::RecombinationOp).
 *
 *  \par
 *  The normalized weights for a few values of \f$\rho\f$:
 *  | \f$\rho\f$ | Rank 1 | Rank 2 | Rank 3 | Rank 4 |
 *  |---|---|---|---|---|
 *  | 2 | 0.730 | 0.270 | | |
 *  | 3 | 0.586 | 0.293 | 0.122 | |
 *  | 4 | 0.494 | 0.281 | 0.157 | 0.068 |
 *
 *  \par
 *  The ranking needs valid fitnesses. In a breeder tree whose subtree under this
 *  operator only selects, the parents are copies of evaluated individuals; if
 *  the subtree varies them first (a mutation below the recombination), their
 *  fitness is invalid. Beagle::EC::FitnessSimple ranks an invalid fitness
 *  neither above nor below any other, so the invalid parents are ranked after
 *  the valid ones, in pool order; when every parent is invalid the weights
 *  follow the pool order. (Before the sort put them last, a pool that mixed
 *  valid and invalid fitnesses was not strictly weakly ordered, and the order
 *  was unspecified.) Before 4.0.0 the
 *  weights were applied in pool order, without sorting.
 *
 *  \par
 *  The child is made by the factory as in Beagle::ES::RecombinationOp; the
 *  `Genotype` concept must be a Beagle::FltVec::FloatVector.
 *
 *  \par Register parameters
 *  Uses `es.recomb.prob` (Double, default 0.5) and `es.recomb.nbind` (UInt,
 *  default 0, the whole pool), registered by Beagle::EC::RecombinationOp under
 *  the names given to the constructor; see Beagle::ES::RecombinationOp. The two
 *  operators share these keys.
 *
 *  \par XML
 *  Same attributes as Beagle::ES::RecombinationOp (`recombpb`, `nbrindrecomb`):
 *  \code{.xml}
 *  <ES-RecombinationWeightedOp nbrindrecomb="es.recomb.nbind"/>
 *  \endcode
 *
 *  \sa Beagle::ES::RecombinationOp, Beagle::SAES::RecombinationWeightedOp,
 *      Beagle::EC::RecombinationOp
 */
class RecombinationWeightedOp : public EC::RecombinationOp
{

public:

	//! ES::RecombinationWeightedOp allocator type.
	typedef AllocatorT<RecombinationWeightedOp, EC::RecombinationOp::Alloc>
		Alloc;
	//! ES::RecombinationWeightedOp handle type.
	typedef PointerT<RecombinationWeightedOp, EC::RecombinationOp::Handle>
		Handle;
	//! ES::RecombinationWeightedOp bag type.
	typedef ContainerT<RecombinationWeightedOp, EC::RecombinationOp::Bag>
		Bag;

	explicit RecombinationWeightedOp(std::string inRecombPbName = "es.recomb.prob",
	                                 std::string inNumberRecombName = "es.recomb.nbind",
	                                 std::string inName = "ES-RecombinationWeightedOp");
	//! Destructor.
	virtual ~RecombinationWeightedOp()
	{ }

	virtual Individual::Handle recombine(Individual::Bag& inIndivPool, Context& ioContext);
};

}
}

#endif // Beagle_ES_RecombinationWeightedOp_hpp
