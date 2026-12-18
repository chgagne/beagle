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
 *  \file   Beagle/EMO/NPGA2Op.hpp
 *  \brief  Definition of the class NPGA2Op.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EMO::NPGA2Op, the NPGA2 multi-objective selection operator.
 */


#ifndef Beagle_EMO_NPGA2Op_hpp
#define Beagle_EMO_NPGA2Op_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/EMO/FitnessMultiObj.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Float.hpp"

namespace Beagle
{
namespace EMO
{

/*!
 *  \class NPGA2Op Beagle/EMO/NPGA2Op.hpp "Beagle/EMO/NPGA2Op.hpp"
 *  \brief NPGA2 selection: Pareto tournaments, ties broken by niche count.
 *  \ingroup MultiObj
 *  \ingroup Op
 *
 *  NPGA2Op is a selection operator for multi-objective optimization, after the
 *  Niched Pareto Genetic Algorithm 2 (Erickson, Mayer and Horn, 2001). It is a
 *  plain Beagle::Operator, not a Beagle::EC::SelectionOp: it cannot be a breeder
 *  and is placed directly in the main-loop set, where it replaces the whole deme
 *  by the individuals it selects, before the variation operators. In
 *  `knapsack-npga2.conf`:
 *  \code{.xml}
 *  <MainLoopSet>
 *    <NPGA2Op/>
 *    <BitStr-CrossoverOnePointOp/>
 *    <BitStr-MutationFlipBitOp/>
 *    <KnapsackEvalOp/>
 *    ...
 *  </MainLoopSet>
 *  \endcode
 *  It needs a fitness that implements Beagle::Fitness::isDominated() and
 *  Beagle::Fitness::getDistance(), such as Beagle::EMO::FitnessMultiObj.
 *
 *  \par Algorithm
 *  For a deme of \f$n\f$ individuals, the operator runs \f$n\f$ tournaments, one
 *  per place of the new deme, with \f$t\f$ = `ec.npga2.tournsize`:
 *  -# Draw \f$t\f$ participants uniformly from the deme, with replacement.
 *  -# Keep the participants that no other participant dominates. This set is
 *     built as the participants are drawn: a new participant dominated by one of
 *     the set is left out, and the members of the set it dominates are removed.
 *     The same individual drawn twice appears twice.
 *  -# If one participant is left, it wins. Otherwise the winner is the one of
 *     smallest niche count, the first one in the set on a tie. The niche count of
 *     an individual \f$x\f$ is computed over the individuals \f$s\f$ already
 *     selected in this call (none for the first tournament):
 *     \f[ m(x) = \sum_{s:\ d(x,s) < \sigma} \left(1 - \frac{d(x,s)}{\sigma}\right), \f]
 *     with \f$d\f$ the distance of Beagle::Fitness::getDistance() (Euclidean in
 *     objective space for FitnessMultiObj) and \f$\sigma\f$ = `ec.npga2.nicheradius`.
 *     This is the "continuously updated" fitness sharing of NPGA2: a participant
 *     in a region that the new deme already covers loses the tie.
 *  -# The winner joins the new deme; if it was already selected in this call, a
 *     copy of it joins instead, so that each place holds a distinct individual.
 *
 *  \par
 *  At the end the deme holds the \f$n\f$ winners, in the order of the tournaments.
 *  An empty deme is left as it is. With \f$t \le 1\f$ each tournament has one
 *  participant and the selection is uniform. With \f$\sigma = 0\f$ every niche
 *  count is 0 and ties go to the first participant of the set.
 *
 *  \par
 *  **Departure from NPGA2.** Erickson et al. rank the whole population by Pareto
 *  domination and let the tournament compare these ranks. NPGA2Op computes no
 *  rank: it tests domination only between the participants of the tournament, so
 *  a participant dominated by some individual of the deme that was not drawn can
 *  still win. This was kept as is in 4.0. Distances are also not scaled per objective, so \f$\sigma\f$ is in the
 *  units of the raw objective values.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.npga2.tournsize` | UInt | 2 | Number of participants \f$t\f$ of each tournament. |
 *  | `ec.npga2.nicheradius` | Float | 1.0 | Niche radius \f$\sigma\f$ (sigma share) of the niche count. |
 *
 *  \par Threading and life cycle
 *  registerParams() and init() run once per System; init() logs a warning if
 *  `ec.hof.vivasize` or `ec.hof.demesize` is greater than 0, unless the
 *  `HallOfFame` concept is Beagle::EMO::ParetoFrontHOF (the EMO package's
 *  default), which holds the Pareto front (before 4.0.0 it warned then too).
 *  operate() runs once per deme and generation, on one thread, and draws from the system's randomizer.
 *
 *  \sa Beagle::EMO::NSGA2Op, Beagle::EMO::FitnessMultiObj, Beagle::EC::SelectTournamentOp
 */
class NPGA2Op : public Operator
{

public:

	//! NPGA2Op allocator type.
	typedef AllocatorT<NPGA2Op, Operator::Alloc>
		Alloc;
	//! NPGA2Op handle type.
	typedef PointerT<NPGA2Op, Operator::Handle>
		Handle;
	//! NPGA2Op bag type.
	typedef ContainerT<NPGA2Op, Operator::Bag>
		Bag;

	NPGA2Op(std::string inName = "NPGA2Op");
	//! Destructor.
	virtual ~NPGA2Op()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void operate(Deme& ioDeme, Context& ioContext);
	virtual void init(System& ioSystem);

protected:

	float evalNicheCount(const Individual&      inEvalIndividual,
	                     const Individual::Bag& inIndividualPool) const;

	UInt::Handle  mNumberParticipants;  //!< Number of participants of each tournament (`ec.npga2.tournsize`).
	Float::Handle mNicheRadius;         //!< Niche radius sigma of the niche count (`ec.npga2.nicheradius`).
};

}
}

#endif // Beagle_EMO_NPGA2Op_hpp
