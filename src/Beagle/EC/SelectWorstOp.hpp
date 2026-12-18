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
 *  \file   Beagle/EC/SelectWorstOp.hpp
 *  \brief  Definition of the class SelectWorstOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::SelectWorstOp, the selection of the worst individuals of a pool.
 */

#ifndef Beagle_EC_SelectWorstOp_hpp
#define Beagle_EC_SelectWorstOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectWorstOp Beagle/EC/SelectWorstOp.hpp "Beagle/EC/SelectWorstOp.hpp"
 *  \brief Deterministic selection of the worst individuals of a pool.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  Selects by rank, without randomness, as compared by Beagle::Individual::isLess(),
 *  that is by fitness. It is meant for selectManyIndividuals(), to take a few
 *  individuals from a deme: a migration operator (Beagle::EC::MigrationMapOp and
 *  its subclasses) or the island transport operators can be given
 *  Beagle::EC::SelectBestOp to choose the emigrants and Beagle::EC::SelectWorstOp
 *  to choose the individuals that the immigrants replace. As a breeder,
 *  breed() always returns a copy of the worst individual of the breeding pool.
 *  As a standard operator in the main-loop set, operate() selects as many
 *  individuals as the deme holds, so every individual is selected once and the
 *  deme is unchanged (a warning is logged), also under OpenMP, where the
 *  selections are not split between threads (isDeterministic()).
 *
 *  \par Algorithm
 *  - selectOneIndividual() scans the pool and returns the worst individual; on a
 *    tie, the first one in the pool.
 *  - selectManyIndividuals() sorts a copy of the pool (pairs of index and handle)
 *    in increasing fitness order, worst first, then takes the first \e n of this
 *    order. When \e n is larger than the pool, it goes through the order again from
 *    the start, so each individual is selected \f$\lfloor n/P \rfloor\f$ or
 *    \f$\lceil n/P \rceil\f$ times for a pool of \e P individuals, the worst ones
 *    the most. The sort (std::partial_sort when \f$n \leq P\f$, std::sort
 *    otherwise) is not stable: the order of individuals with equal fitness is
 *    unspecified. When \e n is a multiple of \e P, every individual is selected
 *    the same number of times, which applies no selection pressure; a warning is
 *    logged at the basic level.
 *
 *  An empty pool throws a Beagle::RunTimeException (unless no individual is
 *  asked for). Before Open BEAGLE 4.0, selectManyIndividuals()
 *  returned the best individuals (the comparison was inverted);
 *  selecting one at a time was already right.
 *
 *  \par Register parameters
 *  Uses only the reproduction probability of Beagle::EC::SelectionOp
 *  (`ec.repro.prob` by default), when it is a breeder.
 *
 *  \par XML
 *  \code{.xml}
 *  <SelectWorstOp/>
 *  \endcode
 *
 *  \sa Beagle::EC::SelectBestOp, Beagle::EC::SelectionOp
 */
class SelectWorstOp : public Beagle::EC::SelectionOp
{

public:

	//! SelectWorstOp allocator type.
	typedef Beagle::AllocatorT<SelectWorstOp, Beagle::EC::SelectionOp::Alloc> Alloc;
	//! SelectWorstOp handle type.
	typedef Beagle::PointerT<SelectWorstOp, Beagle::EC::SelectionOp::Handle> Handle;
	//! SelectWorstOp bag type.
	typedef Beagle::ContainerT<SelectWorstOp, Beagle::EC::SelectionOp::Bag> Bag;

	explicit SelectWorstOp(std::string inReproProbaName = "ec.repro.prob",
	                       std::string inName = "SelectWorstOp");
	//! Destructor.
	virtual ~SelectWorstOp()
	{ }

	virtual unsigned int selectOneIndividual(Beagle::Individual::Bag& ioPool, Beagle::Context& ioContext);
	virtual void         selectManyIndividuals(unsigned int               inN,
	                                           Beagle::Individual::Bag&   ioPool,
	                                           Beagle::Context&           ioContext,
	                                           std::vector<unsigned int>& outSelections);

protected:

	/*!
	 *  \brief Tells that the selections depend on the pool only.
	 *  \return True, so that operate() does not split the selections between
	 *    OpenMP threads (see Beagle::EC::SelectionOp).
	 */
	virtual bool isDeterministic() const
	{
		return true;
	}
};

}

}

#endif // Beagle_EC_SelectWorstOp_hpp
