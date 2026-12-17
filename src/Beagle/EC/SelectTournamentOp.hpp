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
 *  \file   Beagle/EC/SelectTournamentOp.hpp
 *  \brief  Definition of the class SelectTournamentOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::SelectTournamentOp, the tournament selection operator.
 */

#ifndef Beagle_EC_SelectTournamentOp_hpp
#define Beagle_EC_SelectTournamentOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectTournamentOp Beagle/EC/SelectTournamentOp.hpp "Beagle/EC/SelectTournamentOp.hpp"
 *  \brief Tournament selection: the best of a few individuals drawn at random.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  SelectTournamentOp is the default selection operator of the EC library and of
 *  most shipped configurations. It implements only selectOneIndividual(); the rest
 *  of its behaviour comes from Beagle::EC::SelectionOp, which uses it in two ways:
 *  - as a **breeder** (inside a breeder tree, for example under a crossover
 *    operator), each call to breed() returns a copy of one selected individual of
 *    the breeding pool;
 *  - as a **standard operator** (directly in the main-loop set), operate() selects
 *    as many individuals as the deme holds and replaces the deme by the selected
 *    ones, so that well-ranked individuals appear several times and poorly ranked
 *    ones disappear.
 *
 *  \par Algorithm
 *  Each selection draws `ec.sel.tournsize` individuals from the pool, uniformly and
 *  with replacement (the same individual can be drawn more than once), and returns
 *  the best of them, as compared by Beagle::Individual::isLess(), that is by
 *  fitness. On a tie the participant drawn first is kept. With a tournament size
 *  of 1 the operator selects uniformly at random; larger sizes raise the selection
 *  pressure: in a pool of \e n individuals, a unique best individual is selected
 *  with probability \f$1 - (1 - 1/n)^k\f$ for a tournament size \e k. This is the classic
 *  tournament selection described by Goldberg and Deb (1991) and Miller and
 *  Goldberg (1995).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.sel.tournsize` | UInt | 2 | Number of participants in each tournament; must be greater than 0. |
 *  The operator also uses the reproduction probability registered by
 *  Beagle::EC::SelectionOp (`ec.repro.prob` by default, the name given to the
 *  constructor), which only matters when the operator is a breeder.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `repropb`, the
 *  register key of the reproduction probability (default `ec.repro.prob`):
 *  \code{.xml}
 *  <SelectTournamentOp/>
 *  <SelectTournamentOp repropb="my.repro.prob"/>
 *  \endcode
 *  As a breeder it appears as the leaf of a breeder tree, for example
 *  \code{.xml}
 *  <BitStr-CrossoverOnePointOp>
 *    <SelectTournamentOp/>
 *    <SelectTournamentOp/>
 *  </BitStr-CrossoverOnePointOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized; the
 *  tournament size is read from the register at each selection, so a value
 *  changed during the run (for example by Beagle::EC::RegisterReadOp) applies from
 *  the next selection. The draws use the system's randomizer. Under OpenMP
 *  (`BEAGLE_OMP_MODE` STATIC or DYNAMIC), operate() splits the selections between
 *  threads, each with its own context; Beagle::System::getRandomizer() returns the
 *  calling thread's randomizer, so each thread draws from its own stream. With
 *  STATIC the result is reproducible for a given seed and thread count.
 *
 *  \sa Beagle::EC::SelectionOp, Beagle::EC::SelectParsimonyTournOp,
 *      Beagle::EC::SelectRouletteOp, Beagle::EC::SelectRandomOp
 */
class SelectTournamentOp : public Beagle::EC::SelectionOp
{

public:

	//! SelectTournamentOp allocator type.
	typedef Beagle::AllocatorT<SelectTournamentOp, Beagle::EC::SelectionOp::Alloc> Alloc;
	//! SelectTournamentOp handle type.
	typedef Beagle::PointerT<SelectTournamentOp, Beagle::EC::SelectionOp::Handle> Handle;
	//! SelectTournamentOp bag type.
	typedef Beagle::ContainerT<SelectTournamentOp, Beagle::EC::SelectionOp::Bag> Bag;

	explicit SelectTournamentOp(std::string inReproProbaName = "ec.repro.prob",
	                            std::string inName = "SelectTournamentOp");
	//! Destructor.
	virtual ~SelectTournamentOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int selectOneIndividual(Beagle::Individual::Bag& ioPool, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mNumberParticipants;  //!< Number of participants to each tournament.
};

}

}

#endif // Beagle_EC_SelectTournamentOp_hpp
