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
 *  \file   Beagle/EC/SelectWorstTournOp.hpp
 *  \brief  Definition of the class SelectWorstTournOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::SelectWorstTournOp, the tournament selection of bad individuals.
 */

#ifndef Beagle_EC_SelectWorstTournOp_hpp
#define Beagle_EC_SelectWorstTournOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectWorstTournOp Beagle/EC/SelectWorstTournOp.hpp "Beagle/EC/SelectWorstTournOp.hpp"
 *  \brief Tournament selection that keeps the worst participant.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  The mirror of Beagle::EC::SelectTournamentOp: it selects bad individuals, with a
 *  pressure set by the tournament size. It is meant to choose the individuals to
 *  remove or replace, for example the individuals that immigrants replace in a
 *  migration operator, rather than parents.
 *
 *  \par Algorithm
 *  Each selection draws `ec.sel.worsttournsize` individuals from the pool,
 *  uniformly and with replacement, and returns the worst of them: a new
 *  participant replaces the current one only if it is strictly worse
 *  (Beagle::Individual::isLess()), so ties go to the participant drawn first. In a
 *  pool of \e n individuals, a unique worst individual is selected with
 *  probability \f$1 - (1 - 1/n)^k\f$ for a tournament size \e k.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.sel.worsttournsize` | UInt | 2 | Number of participants in each tournament; must be greater than 0. |
 *  The key is separate from `ec.sel.tournsize`, so that the two tournaments can
 *  differ. The operator also uses the reproduction probability of
 *  Beagle::EC::SelectionOp (`ec.repro.prob` by default) when it is a breeder.
 *
 *  \par XML
 *  \code{.xml}
 *  <SelectWorstTournOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The tournament size is read at each selection; the draws use the calling
 *  thread's randomizer (see Beagle::EC::SelectionOp).
 *
 *  \sa Beagle::EC::SelectTournamentOp, Beagle::EC::SelectWorstOp
 */
class SelectWorstTournOp : public Beagle::EC::SelectionOp
{

public:

	//! SelectWorstTournOp allocator type.
	typedef Beagle::AllocatorT<SelectWorstTournOp, Beagle::EC::SelectionOp::Alloc> Alloc;
	//! SelectWorstTournOp handle type.
	typedef Beagle::PointerT<SelectWorstTournOp, Beagle::EC::SelectionOp::Handle> Handle;
	//! SelectWorstTournOp bag type.
	typedef Beagle::ContainerT<SelectWorstTournOp, Beagle::EC::SelectionOp::Bag> Bag;

	explicit SelectWorstTournOp(std::string inReproProbaName = "ec.repro.prob",
	                            std::string inName = "SelectWorstTournOp");
	//! Destructor.
	virtual ~SelectWorstTournOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int selectOneIndividual(Beagle::Individual::Bag& ioPool, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mNumberParticipants;  //!< Number of participants to each tournament.
};

}

}

#endif // Beagle_EC_SelectWorstTournOp_hpp
