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
 *  \file   Beagle/Core/RouletteT.hpp
 *  \brief  Definition of class template RouletteT.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::RouletteT, a roulette wheel that draws values with
 *  probabilities proportional to their weights.
 */

#ifndef Beagle_Core_RouletteT_hpp
#define Beagle_Core_RouletteT_hpp

#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Randomizer.hpp"


namespace Beagle
{

/*!
 *  \class RouletteT Beagle/Core/RouletteT.hpp "Beagle/Core/RouletteT.hpp"
 *  \brief Roulette wheel: draws values of type T with probabilities proportional to their weights.
 *  \tparam T Type of the values in the wheel; copied into the wheel.
 *  \ingroup Core
 *  \ingroup Utils
 *
 *  The replacement strategies use a RouletteT<unsigned int> to pick the breeder
 *  alternative of each offspring (Beagle::ReplacementStrategyOp::buildRoulette()),
 *  and Beagle::EC::SelectRouletteOp to select individuals by fitness.
 *
 *  \par Representation: cumulative weights
 *  The wheel is a `std::vector` of pairs (cumulative weight, value): entry \e i
 *  holds the sum of the weights of entries 0 to \e i, so the cumulative weights
 *  never decrease and the last one is the total \f$W\f$. insert() appends an entry
 *  and adds its weight to the last cumulative weight. Inserting the values a, b
 *  and c with weights 1, 3 and 0.5 gives:
 *  \verbatim
    index   cumulative weight   value   interval of the draw
      0           1.0             a        [0, 1)
      1           4.0             b        [1, 4)
      2           4.5             c        [4, 4.5)
    \endverbatim
 *  select() draws \f$u\f$ uniformly in \f$[0, W)\f$ and returns the value of the
 *  first entry whose cumulative weight is greater than \f$u\f$, so value \e i is
 *  drawn with probability \f$w_i / W\f$. The weights need not sum to 1. An entry
 *  of weight 0 is never drawn, unless every weight is 0: select() then draws an
 *  entry uniformly. The search is linear; optimize() reorders the entries by
 *  decreasing weight, which shortens it on average without changing the
 *  probabilities (it changes which value a given \f$u\f$ maps to, and so the
 *  draws of a seeded run).
 *
 *  \par
 *  The vector interface is public: code that modifies the entries directly must
 *  keep the cumulative weights non-decreasing and non-negative.
 *
 *  \sa Beagle::ReplacementStrategyOp, Beagle::EC::SelectRouletteOp
 */
template <class T>
class RouletteT : public Beagle::Object, public std::vector<std::pair<double, T>>
{

public:

	//! Type of the underlying vector of (cumulative weight, value) pairs.
	typedef std::vector<std::pair<double, T>> VectorType;

	//! RouletteT allocator type.
	typedef AllocatorT<RouletteT<T>, Object::Alloc> Alloc;
	//! RouletteT handle type.
	typedef PointerT<RouletteT<T>, Object::Handle> Handle;
	//! RouletteT bag type.
	typedef ContainerT<RouletteT<T>, Object::Bag> Bag;

	//! Constructs an empty roulette wheel.
	RouletteT()
	{ }
	//! Destructor.
	virtual ~RouletteT()
	{ }

	/*!
	 *  \brief Appends a value with a weight.
	 *  \param inValue Value appended; it is copied.
	 *  \param inWeight Weight of the value; must be non-negative (checked by an
	 *    assertion in Debug builds).
	 *
	 *  The entry stores the cumulative weight: \p inWeight plus the cumulative
	 *  weight of the last entry (see the class description).
	 */
	inline void insert(const T& inValue, double inWeight = 1.0)
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(inWeight >= 0.0);
		if(VectorType::empty() == false) inWeight += VectorType::back().first;
		this->push_back(std::make_pair(inWeight, inValue));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Reorders the entries by decreasing weight, to shorten the search of select().
	 *
	 *  Converts the cumulative weights back to individual weights, sorts the
	 *  entries by decreasing (weight, value) pair, so that equal weights are ordered
	 *  by decreasing value, and accumulates the weights again. The probability of
	 *  each value is unchanged. Does nothing with fewer than two entries.
	 */
	inline void optimize()
	{
		Beagle_StackTraceBeginM();
		if(VectorType::size() < 2) return;
		for(unsigned int i = (VectorType::size() - 1); i >= 1; --i)
			(*this)[i].first -= (*this)[i - 1].first;
		std::sort(VectorType::begin(), VectorType::end(), std::greater<std::pair<double, T>>());
		for(unsigned int i = 1; i < VectorType::size(); ++i)
			(*this)[i].first += (*this)[i - 1].first;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Draws a value with probability proportional to its weight.
	 *  \param ioRandomizer Randomizer drawn from (one number per call).
	 *  \return A reference to the value drawn, valid while the wheel is unchanged.
	 *  \pre The wheel is not empty (checked by an assertion in Debug builds).
	 *
	 *  Draws \f$u\f$ in \f$[0, W)\f$ with Beagle::Randomizer::rollUniform() and
	 *  returns the first entry whose cumulative weight exceeds it. If the total
	 *  weight \f$W\f$ is 0, draws an index uniformly with
	 *  Beagle::Randomizer::rollInteger() instead.
	 */
	inline const T& select(Beagle::Randomizer& ioRandomizer) const
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(VectorType::empty() == false);
		if(VectorType::back().first == 0.) {
			const unsigned int lDice = ioRandomizer.rollInteger(0, VectorType::size() - 1);
			return (*this)[lDice].second;
		}
		const double lDice = ioRandomizer.rollUniform(0., VectorType::back().first);
		unsigned int i;
		for(i = 0; i < (VectorType::size() - 1); ++i)
			if(lDice < (*this)[i].first) break;
		Beagle_AssertM(lDice < (*this)[i].first);
		return (*this)[i].second;
		Beagle_StackTraceEndM();
	}
};

}


#endif // Beagle_Core_RouletteT_hpp
