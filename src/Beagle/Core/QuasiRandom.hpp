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
 *  \file   Beagle/Core/QuasiRandom.hpp
 *  \brief  Definition of the class QuasiRandom.
 *  \author Christian Gagne
 *
 *  Declares Beagle::QuasiRandom, the system component that generates
 *  low-discrepancy vectors.
 */

#ifndef Beagle_Core_QuasiRandom_hpp
#define Beagle_Core_QuasiRandom_hpp

#include <Eigen/Core>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ULong.hpp"

#include <string>
#include <vector>


namespace Beagle
{

class Randomizer;

/*!
 *  \class QuasiRandom Beagle/Core/QuasiRandom.hpp "Beagle/Core/QuasiRandom.hpp"
 *  \brief Generator of low-discrepancy (quasi-random) vectors: a scrambled Halton sequence.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A quasi-random sequence fills a box more evenly than independent random
 *  draws: its first \f$n\f$ points leave no large empty region, for every
 *  \f$n\f$. The quasi-random operators of Open BEAGLE, the IntVec, FltVec, SAES
 *  and CMA operators whose names end in \c QROp (IntVec::InitializationQROp,
 *  FltVec::MutationGaussianQROp, CMA::MutationQRCMAFltVecOp...), use it to
 *  spread initial individuals or mutations. They share one QuasiRandom per
 *  system, the component named "QuasiRandom", which they add in their
 *  registerParams() if no one has, and whose dimensionality they set in their
 *  init() with reset(): most do so only while it is still 0; the SAES
 *  operators reset it whenever it is smaller than they need (the mutation needs
 *  \f$2n + 1\f$ components) and use the first components of a larger one.
 *  Each call draws the next point of the sequence, as a vector of the dimensionality: uniform in a box
 *  (getUniformVector(), getIntegerSequence()) or normal (getGaussianVector()).
 *
 *  Ported from PACC::QRandSequencer by Christian Gagne, Olivier Teytaud and
 *  Marc Parizeau; its draws are unchanged.
 *
 *  \par Algorithm
 *  Component \f$d\f$ of point \f$n\f$ (\f$n = 1, 2, \ldots\f$; point 0 is skipped)
 *  is the radical inverse of \f$n\f$ in a prime base \f$b_d\f$, with its digits
 *  scrambled by a permutation \f$\pi_d\f$ of \f$\{0, \ldots, b_d - 1\}\f$ that
 *  keeps 0 in place. Writing \f$n = \sum_{j=0}^{k-1} a_j b_d^{\,j}\f$ with base
 *  \f$b_d\f$ digits \f$a_j\f$:
 *  \f[ x_d(n) = \sum_{j=0}^{k-1} \pi_d(a_j)\, b_d^{-(j+1)} \in [0, 1). \f]
 *  The code keeps \f$x_d(n)\f$ as an integer and its denominator,
 *  \f$v = x_d(n)\, b_d^{\,k}\f$ and \f$b_d^{\,k}\f$ (generateSequence()).
 *  reset() takes the first primes, as many as the dimensionality rounded up to
 *  an even number (at most 1000 dimensions: the 1000th prime is 7919), gives
 *  them to the components in a random order, and draws a random permutation for
 *  each base; both use the Beagle::Randomizer passed to it. This is the scrambled
 *  Halton sequence; the scrambling breaks the correlations of plain Halton
 *  sequences between components of large bases.
 *
 *  Worked example, base 3 with \f$\pi = (0, 2, 1)\f$:
 *  | \f$n\f$ | base 3 digits \f$a_1 a_0\f$ | scrambled, reversed | \f$x(n)\f$ |
 *  |---|---|---|---|
 *  | 1 | 01 | 0.2 | 2/3 |
 *  | 2 | 02 | 0.1 | 1/3 |
 *  | 3 | 10 | 0.02 | 2/9 |
 *  | 4 | 11 | 0.22 | 8/9 |
 *  | 5 | 12 | 0.12 | 5/9 |
 *  Each aligned block of \f$b^k\f$ consecutive values of \f$n\f$ (\f$n = m b^k\f$ to
 *  \f$(m + 1) b^k - 1\f$) puts one point in each interval
 *  \f$[j b^{-k}, (j + 1) b^{-k})\f$.
 *
 *  Gaussian vectors pair the components: components \f$2i\f$ and \f$2i + 1\f$ give
 *  two independent normal numbers by the Box-Muller method (hence the even
 *  number of bases), and the vector is cut to the dimensionality.
 *
 *  \par Limits
 *  When a denominator \f$b_d^{\,k}\f$ comes near \c LONG_MAX, generateSequence()
 *  restarts the counters and the point count: the sequence starts over (PACC
 *  cleared the whole counter table instead, and the next draw was undefined); no
 *  realistic run draws that many points. getIntegerSequence() computes \f$v \times\f$ range exactly in
 *  \c unsigned \c long when the range is below \c LONG_MAX / 20000; the product
 *  can overflow for wide ranges once the denominators are large.
 *
 *  \par XML
 *  The state is the dimensionality, then for each base the base and its
 *  permutation without the leading 0, then the number of points drawn, all
 *  separated by commas. For dimensionality 1 (two bases), bases 3 and 2, after 7
 *  points:
 *  \code{.xml}
 *  <QuasiRandom>1,3,2,1,2,1,7</QuasiRandom>
 *  \endcode
 *  A generator of dimensionality 0 writes an empty element. Reading the state
 *  from a milestone restores the bases, the permutations and the position in
 *  the sequence, so that a restarted run draws the same points.
 *
 *  \par Threading
 *  A QuasiRandom is not thread-safe: the operators call it inside
 *  <tt>\#pragma omp critical(Beagle_QuasiRandom)</tt>. When that happens in a
 *  parallel region, the order in which threads reach the critical section, and
 *  so the point each individual gets, can change from run to run. The library's
 *  quasi-random operators therefore draw in one thread: the initialization
 *  operators run in the calling thread, and the mutation operators make
 *  Beagle::EC::MutationOp::operate() run its loop in the calling thread
 *  (Beagle::EC::MutationOp::isOperateSerial()), so that a run is reproducible
 *  for a given seed and thread count, as it is without OpenMP (4.0.0 drew in
 *  parallel in operate(), and runs with several threads were not reproducible).
 *
 *  \sa Beagle::Randomizer, IntVec::InitializationQROp, IntVec::MutationUniformQROp
 */
class QuasiRandom : public Component
{

public:

	//! QuasiRandom allocator type.
	typedef AllocatorT<QuasiRandom, Component::Alloc> Alloc;
	//! QuasiRandom handle type.
	typedef PointerT<QuasiRandom, Component::Handle> Handle;
	//! QuasiRandom bag type.
	typedef ContainerT<QuasiRandom, Component::Bag> Bag;

	QuasiRandom();
	QuasiRandom(unsigned int inDimensionality, Randomizer& ioRand);
	//! Destructor.
	virtual ~QuasiRandom()
	{ }

	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	static void computeSqRootCovar(Eigen::MatrixXd& outSqRootCovar, const Eigen::MatrixXd& inCovar);

	void getGaussianVector(Eigen::VectorXd& outVector);
	void getGaussianVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inCenter, const Eigen::VectorXd& inStDev);
	void getGaussianVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inCenter, const Eigen::MatrixXd& inSqRootCovar);

	void getIntegerSequence(std::vector<long>& outSequence, long inMinValue, long inMaxValue);
	void getIntegerSequence(std::vector<long>& outSequence, const std::vector<long>& inMinValues, const std::vector<long>& inMaxValues);

	void getUniformVector(Eigen::VectorXd& outVector, double inMinValue = 0., double inMaxValue = 1.);
	void getUniformVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inMinValues, const Eigen::VectorXd& inMaxValues);

	std::string getState() const;
	void        setState(const std::string& inState);

	/*!
	 *  \brief Returns the dimensionality of the vectors generated.
	 *  \return The dimensionality; 0 until reset() or setState() sets one.
	 */
	inline unsigned int getDimensionality() const
	{
		return mDimensionality;
	}

	void reset(unsigned int inDimensionality, Randomizer& ioRand);

protected:

	std::vector<unsigned int>              mBases;          //!< Prime base of each component; the dimensionality rounded up to even entries.
	std::vector<std::vector<unsigned int>> mCounters;       //!< Base-\f$b_d\f$ digits of the current point number, least significant first, one vector per base.
	std::vector<std::vector<unsigned int>> mPermutations;   //!< Digit permutation of each base; entry 0 is always 0.
	unsigned int                           mDimensionality; //!< Dimensionality of the vectors generated.
	unsigned int                           mCount;          //!< Number of points drawn since reset() (the current point number).

	void generateSequence(std::vector<unsigned long>& outValues, std::vector<unsigned long>& outMaxValues);
};

}

#endif // Beagle_Core_QuasiRandom_hpp
