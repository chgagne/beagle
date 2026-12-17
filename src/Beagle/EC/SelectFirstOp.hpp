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
 *  \file   Beagle/EC/SelectFirstOp.hpp
 *  \brief  Definition of the class SelectFirstOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::SelectFirstOp, the selection of the individuals in pool order.
 */

#ifndef Beagle_EC_SelectFirstOp_hpp
#define Beagle_EC_SelectFirstOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectFirstOp Beagle/EC/SelectFirstOp.hpp "Beagle/EC/SelectFirstOp.hpp"
 *  \brief Selects individuals in the order of the pool, ignoring fitness.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A deterministic selection that does not look at the individuals: the pool's
 *  order is the selection order. It is useful when an earlier operator has already
 *  ordered the deme (sorted it, or shuffled it with Beagle::EC::RandomShuffleDemeOp)
 *  and the first individuals are wanted, for example as emigrants of a migration
 *  operator.
 *
 *  \par Algorithm
 *  - selectOneIndividual() always returns 0, the first individual.
 *  - selectManyIndividuals() selects \e n individuals of a pool of \e P by going
 *    through the pool in order, cyclically: individual \e j is selected
 *    \f$\lfloor n/P \rfloor + 1\f$ times if \f$j < n \bmod P\f$, and
 *    \f$\lfloor n/P \rfloor\f$ times otherwise. With \f$n \leq P\f$, the first
 *    \e n individuals are selected once each.
 *
 *  As a standard operator, operate() selects every individual once and leaves the
 *  deme unchanged, also under OpenMP, where the selections are not split
 *  between threads (isDeterministic()). An empty pool throws a Beagle::RunTimeException (unless no
 *  individual is asked for).
 *
 *  \par Register parameters
 *  Uses only the reproduction probability of Beagle::EC::SelectionOp
 *  (`ec.repro.prob` by default), when it is a breeder.
 *
 *  \par XML
 *  \code{.xml}
 *  <SelectFirstOp/>
 *  \endcode
 *
 *  \sa Beagle::EC::SelectionOp, Beagle::EC::RandomShuffleDemeOp
 */
class SelectFirstOp : public Beagle::EC::SelectionOp
{

public:

	//! SelectFirstOp allocator type.
	typedef Beagle::AllocatorT<SelectFirstOp, Beagle::EC::SelectionOp::Alloc> Alloc;
	//! SelectFirstOp handle type.
	typedef Beagle::PointerT<SelectFirstOp, Beagle::EC::SelectionOp::Handle> Handle;
	//! SelectFirstOp bag type.
	typedef Beagle::ContainerT<SelectFirstOp, Beagle::EC::SelectionOp::Bag> Bag;

	explicit SelectFirstOp(std::string inReproProbaName = "ec.repro.prob",
	                       std::string inName = "SelectFirstOp");
	//! Destructor.
	virtual ~SelectFirstOp()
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

#endif // Beagle_EC_SelectFirstOp_hpp
