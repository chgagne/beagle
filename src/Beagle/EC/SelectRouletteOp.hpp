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
 *  \file   Beagle/EC/SelectRouletteOp.hpp
 *  \brief  Definition of the class SelectRouletteOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::SelectRouletteOp, the fitness-proportional (roulette
 *  wheel) selection.
 */

#ifndef Beagle_EC_SelectRouletteOp_hpp
#define Beagle_EC_SelectRouletteOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectRouletteOp Beagle/EC/SelectRouletteOp.hpp "Beagle/EC/SelectRouletteOp.hpp"
 *  \brief Fitness-proportional selection (roulette wheel).
 *  \ingroup EC
 *  \ingroup Op
 *
 *  The classic selection of the canonical genetic algorithm (Holland, 1975;
 *  Goldberg, 1989): each individual is selected with a probability proportional
 *  to its fitness value.
 *
 *  \par Algorithm
 *  For a pool of \e P individuals with fitness values \f$f_j \geq 0\f$, each
 *  selection returns individual \e j with probability
 *  \f[ p_j = \frac{f_j}{\sum_{k=1}^{P} f_k}. \f]
 *  The wheel (Beagle::RouletteT) stores the cumulative sums of the values; a
 *  number is drawn uniformly in \f$[0, \sum_k f_k)\f$ and the first slice whose
 *  cumulative sum exceeds it is selected, by a linear scan. When all the values are
 *  0, an index is drawn uniformly instead.
 *  - selectOneIndividual() builds the wheel at each call, in pool order, and
 *    draws once.
 *  - selectManyIndividuals() builds the wheel once from the pool, reorders the
 *    slices from the largest to the smallest (Beagle::RouletteT::optimize(), which
 *    shortens the scans but keeps the probabilities), then draws \e n times.
 *
 *  The two methods select with the same probabilities, but not the same
 *  individuals for the same random numbers. Before Open BEAGLE 4.0,
 *  selectManyIndividuals() built the wheel from the context's deme plus the pool,
 *  and wrote past its result when asked for fewer individuals than the pool holds.
 *
 *  The value used is Beagle::EC::FitnessSimple::getValue(), taken as is: every
 *  individual must have a non-NULL fitness of class Beagle::EC::FitnessSimple or a
 *  subclass, with a non-negative value (both checked in every build: a
 *  Beagle::RunTimeException is thrown otherwise). The selection favours high values, so it is meaningful
 *  only for a fitness that is maximized, such as Beagle::EC::FitnessSimple or
 *  Beagle::GP::FitnessKoza (normalized fitness). With
 *  Beagle::EC::FitnessSimpleMin, whose value is minimized, the worst individuals
 *  are the most likely to be selected. The pool must not be empty: both methods
 *  throw Beagle::RunTimeException if it is (selectManyIndividuals() only when
 *  \e n > 0).
 *
 *  \par Register parameters
 *  Uses only the reproduction probability of Beagle::EC::SelectionOp
 *  (`ec.repro.prob` by default), when it is a breeder.
 *
 *  \par XML
 *  \code{.xml}
 *  <SelectRouletteOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The wheel is a local variable of each call, so concurrent calls under OpenMP
 *  share nothing but the pool, which they only read; each thread draws from its
 *  own randomizer.
 *
 *  \sa Beagle::EC::SelectionOp, Beagle::RouletteT, Beagle::EC::SelectTournamentOp
 */
class SelectRouletteOp : public Beagle::EC::SelectionOp
{

public:

	//! SelectRouletteOp allocator type.
	typedef Beagle::AllocatorT<SelectRouletteOp, Beagle::EC::SelectionOp::Alloc> Alloc;
	//! SelectRouletteOp handle type.
	typedef Beagle::PointerT<SelectRouletteOp, Beagle::EC::SelectionOp::Handle> Handle;
	//! SelectRouletteOp bag type.
	typedef Beagle::ContainerT<SelectRouletteOp, Beagle::EC::SelectionOp::Bag> Bag;

	explicit SelectRouletteOp(std::string inReproProbaName = "ec.repro.prob",
	                          std::string inName = "SelectRouletteOp");
	//! Destructor.
	virtual ~SelectRouletteOp()
	{ }

	virtual unsigned int selectOneIndividual(Beagle::Individual::Bag& ioPool, Beagle::Context& ioContext);
	virtual void         selectManyIndividuals(unsigned int               inN,
	                                           Beagle::Individual::Bag&   ioPool,
	                                           Beagle::Context&           ioContext,
	                                           std::vector<unsigned int>& outSelections);
};

}

}

#endif // Beagle_EC_SelectRouletteOp_hpp
