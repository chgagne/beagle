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
 *  \file   Beagle/EC/SelectRandomOp.hpp
 *  \brief  Definition of the class SelectRandomOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::SelectRandomOp, the uniform random selection.
 */

#ifndef Beagle_EC_SelectRandomOp_hpp
#define Beagle_EC_SelectRandomOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectRandomOp Beagle/EC/SelectRandomOp.hpp "Beagle/EC/SelectRandomOp.hpp"
 *  \brief Selects individuals uniformly at random, ignoring fitness.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  Each selection draws an index uniformly in the pool, with replacement. There is
 *  no selection pressure: the operator is used where the pressure comes from
 *  elsewhere, for example as the parent choice in the breeder tree of a
 *  \f$(\mu, \lambda)\f$ or \f$(\mu + \lambda)\f$ evolution strategy
 *  (Beagle::EC::MuCommaLambdaOp, Beagle::EC::MuPlusLambdaOp), where the
 *  replacement does the selection, in Beagle::EMO::AlgoNSGA2, and as the default
 *  emigrant selection of Beagle::EC::MigrationRingOp. It selects with the same
 *  distribution as Beagle::EC::SelectTournamentOp with a tournament of one
 *  participant, without the register parameter.
 *
 *  A pool of 1 individual gives index 0 without drawing a random number; an
 *  empty pool throws a Beagle::RunTimeException.
 *
 *  \par Register parameters
 *  Uses only the reproduction probability of Beagle::EC::SelectionOp
 *  (`ec.repro.prob` by default), when it is a breeder.
 *
 *  \par XML
 *  \code{.xml}
 *  <SelectRandomOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The draws use the system's randomizer, that of the calling thread under OpenMP
 *  (see Beagle::EC::SelectionOp).
 *
 *  \sa Beagle::EC::SelectionOp, Beagle::EC::SelectTournamentOp
 */
class SelectRandomOp : public Beagle::EC::SelectionOp
{

public:

	//! SelectRandomOp allocator type.
	typedef Beagle::AllocatorT<SelectRandomOp, Beagle::EC::SelectionOp::Alloc> Alloc;
	//! SelectRandomOp handle type.
	typedef Beagle::PointerT<SelectRandomOp, Beagle::EC::SelectionOp::Handle> Handle;
	//! SelectRandomOp bag type.
	typedef Beagle::ContainerT<SelectRandomOp, Beagle::EC::SelectionOp::Bag> Bag;

	explicit SelectRandomOp(std::string inReproProbaName = "ec.repro.prob",
	                        std::string inName = "SelectRandomOp");
	//! Destructor.
	virtual ~SelectRandomOp()
	{ }

	virtual unsigned int selectOneIndividual(Beagle::Individual::Bag& ioPool, Beagle::Context& ioContext);
};

}

}

#endif // Beagle_EC_SelectRandomOp_hpp
