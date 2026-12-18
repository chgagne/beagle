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
 *  \file   Beagle/SAES/RecombinationWeightedOp.hpp
 *  \brief  Definition of the class SAES::RecombinationWeightedOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::SAES::RecombinationWeightedOp, recombination of SA-ES vectors
 *  by a mean weighted by fitness rank.
 */

#ifndef Beagle_SAES_RecombinationWeightedOp_hpp
#define Beagle_SAES_RecombinationWeightedOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \class RecombinationWeightedOp Beagle/SAES/RecombinationWeightedOp.hpp "Beagle/SAES/RecombinationWeightedOp.hpp"
 *  \brief Weighted intermediate recombination of SA-ES vectors: values and
 *    strategies are means weighted by the parents' fitness rank.
 *  \ingroup SAESF
 *  \ingroup Op
 *
 *  The SA-ES counterpart of Beagle::ES::RecombinationWeightedOp. The parents
 *  are sorted by fitness, best first, and the parent of rank \e i gets the
 *  weight \f$w_i = \ln(\rho+1) - \ln i\f$; pair \e k of genotype \e j of the
 *  child is
 *  \f[ \left(\frac{\sum_{i \in P_{j,k}} w_i\, x^{(i)}_{j,k}}{\sum_{i \in P_{j,k}} w_i},\quad
 *         \frac{\sum_{i \in P_{j,k}} w_i\, \sigma^{(i)}_{j,k}}{\sum_{i \in P_{j,k}} w_i}\right), \f]
 *  with \f$P_{j,k}\f$ the parents that have that pair. The weights, the sort
 *  (stable, valid fitnesses first with Beagle::IsMorePointerPredicate), the
 *  handling of invalid fitnesses
 *  and the handling of vectors of different lengths are described in
 *  Beagle::ES::RecombinationWeightedOp. As in Beagle::SAES::RecombinationOp,
 *  the strategy sums start at 0 since 4.0.0 (they started at 1), and the sort
 *  by fitness is also new in 4.0.0 (the weights followed the pool order).
 *
 *  \par Register parameters
 *  Uses `saes.recomb.prob` (Double, default 0.5) and `saes.recomb.nbind` (UInt,
 *  default 0, the whole pool), registered by Beagle::EC::RecombinationOp under
 *  the names given to the constructor; see Beagle::SAES::RecombinationOp. The
 *  two operators share these keys.
 *
 *  \par XML
 *  Same attributes as Beagle::SAES::RecombinationOp (`recombpb`,
 *  `nbrindrecomb`):
 *  \code{.xml}
 *  <SAES-RecombinationWeightedOp nbrindrecomb="saes.recomb.nbind"/>
 *  \endcode
 *
 *  \sa Beagle::SAES::RecombinationOp, Beagle::ES::RecombinationWeightedOp,
 *      Beagle::EC::RecombinationOp
 */
class RecombinationWeightedOp : public EC::RecombinationOp
{

public:

	//! SAES::RecombinationWeightedOp allocator type.
	typedef AllocatorT<RecombinationWeightedOp, EC::RecombinationOp::Alloc>
		Alloc;
	//! SAES::RecombinationWeightedOp handle type.
	typedef PointerT<RecombinationWeightedOp, EC::RecombinationOp::Handle>
		Handle;
	//! SAES::RecombinationWeightedOp bag type.
	typedef ContainerT<RecombinationWeightedOp, EC::RecombinationOp::Bag>
		Bag;

	explicit RecombinationWeightedOp(std::string inRecombPbName = "saes.recomb.prob",
	                                 std::string inNumberRecombName = "saes.recomb.nbind",
	                                 std::string inName = "SAES-RecombinationWeightedOp");
	//! Destructor.
	virtual ~RecombinationWeightedOp()
	{ }

	virtual Individual::Handle recombine(Individual::Bag& inIndivPool, Context& ioContext);
};

}
}

#endif // Beagle_SAES_RecombinationWeightedOp_hpp
