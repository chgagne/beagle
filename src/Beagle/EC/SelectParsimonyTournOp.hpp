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
 *  \file   Beagle/EC/SelectParsimonyTournOp.hpp
 *  \brief  Definition of the class SelectParsimonyTournOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::SelectParsimonyTournOp, the tournament selection with
 *  lexicographic parsimony pressure.
 */

#ifndef Beagle_EC_SelectParsimonyTournOp_hpp
#define Beagle_EC_SelectParsimonyTournOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectParsimonyTournOp Beagle/EC/SelectParsimonyTournOp.hpp "Beagle/EC/SelectParsimonyTournOp.hpp"
 *  \brief Tournament selection that breaks fitness ties in favour of the smaller
 *    individual.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A tournament selection with lexicographic parsimony pressure (Luke and Panait,
 *  2002: S. Luke and L. Panait, Lexicographic Parsimony Pressure, GECCO-2002,
 *  pp. 829-836): fitness decides first, size only among equally fit individuals.
 *  It is meant for variable-size representations, genetic programming in
 *  particular, to slow the growth of the individuals (bloat) without changing the
 *  ranking of individuals of different fitness.
 *
 *  \par Algorithm
 *  As Beagle::EC::SelectTournamentOp, it draws `ec.sel.tournsize` individuals
 *  uniformly with replacement and keeps the best. Each new participant replaces
 *  the current winner if
 *  - its fitness is strictly better (Beagle::Individual::isLess()), or
 *  - the two fitnesses are equal (Beagle::Individual::isEqual(), an exact
 *    comparison of the values) and it is strictly smaller
 *    (Beagle::Individual::getSize(), the sum of the sizes of its genotypes, the
 *    number of nodes for a GP individual).
 *
 *  With equal fitness and size, the participant drawn first is kept.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.sel.tournsize` | UInt | 2 | Number of participants in each tournament; must be greater than 0. |
 *  The key is shared with Beagle::EC::SelectTournamentOp. The operator also uses
 *  the reproduction probability of Beagle::EC::SelectionOp (`ec.repro.prob` by
 *  default) when it is a breeder.
 *
 *  \par XML
 *  \code{.xml}
 *  <SelectParsimonyTournOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The tournament size is read at each selection; the draws use the calling
 *  thread's randomizer (see Beagle::EC::SelectionOp).
 *
 *  \sa Beagle::EC::SelectTournamentOp, Beagle::EC::SelectionOp
 */
class SelectParsimonyTournOp : public Beagle::EC::SelectionOp
{

public:

	//! SelectParsimonyTournOp allocator type.
	typedef Beagle::AllocatorT<SelectParsimonyTournOp, Beagle::EC::SelectionOp::Alloc> Alloc;
	//! SelectParsimonyTournOp handle type.
	typedef Beagle::PointerT<SelectParsimonyTournOp, Beagle::EC::SelectionOp::Handle> Handle;
	//! SelectParsimonyTournOp bag type.
	typedef Beagle::ContainerT<SelectParsimonyTournOp, Beagle::EC::SelectionOp::Bag> Bag;

	explicit SelectParsimonyTournOp(std::string inReproProbaName = "ec.repro.prob",
	                                std::string inName = "SelectParsimonyTournOp");
	//! Destructor.
	virtual ~SelectParsimonyTournOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int selectOneIndividual(Beagle::Individual::Bag& ioPool, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mNumberParticipants;  //!< Number of participants to each tournament.
};

}

}

#endif // Beagle_EC_SelectParsimonyTournOp_hpp
