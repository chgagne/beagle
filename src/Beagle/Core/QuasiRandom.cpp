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
 *  \file   Beagle/Core/QuasiRandom.cpp
 *  \brief  Source code of class QuasiRandom.
 *  \author Christian Gagne
 */

#include "Beagle/Core.hpp"

#include <Eigen/Eigenvalues>

#include <climits>
#include <cmath>
#include <sstream>

#ifndef M_PI
//! Value of PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a generator of dimensionality 0, named "QuasiRandom".
 *
 *  Call reset() to set the dimensionality and scramble the generator; this is
 *  the form the factory and the operators use.
 */
QuasiRandom::QuasiRandom() :
	Component("QuasiRandom"),
	mDimensionality(0),
	mCount(0)
{ }


/*!
 *  \brief Constructs a generator of a given dimensionality, scrambled with a randomizer.
 *  \param inDimensionality Dimensionality of the vectors generated (at most 1000).
 *  \param ioRand Randomizer drawn from by reset() to scramble the bases and
 *    permutations; not drawn from if \p inDimensionality is 0.
 */
QuasiRandom::QuasiRandom(unsigned int inDimensionality, Randomizer& ioRand) :
	Component("QuasiRandom"),
	mDimensionality(inDimensionality),
	mCount(0)
{
	if(inDimensionality != 0) reset(inDimensionality, ioRand);
}


/*!
 *  \brief Reads the state of the generator from its XML element.
 *  \param inIter XML element `<QuasiRandom>`.
 *  \param ioSystem System, whose randomizer is passed to reset() when the element
 *    is empty (a reset to dimensionality 0 draws nothing from it).
 *  \throw Beagle::IOException If the element is not `<QuasiRandom>`, or its
 *    content is not text.
 *
 *  An empty element sets the dimensionality to 0; otherwise setState() reads
 *  the text. See the class description for the format.
 */
void QuasiRandom::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "QuasiRandom"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <QuasiRandom> expected!");
	Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
	if(lChild) {
		if(lChild->getType() != Beagle::XML::eString)
			throw Beagle_IOExceptionNodeM(*lChild, "expected quasi-random state!");
		setState(lChild->getValue());
	} else
		reset(0, ioSystem.getRandomizer());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the state of the generator (getState()), or nothing at dimensionality 0.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented (unused).
 */
void QuasiRandom::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	if(getDimensionality() != 0) ioStreamer.insertStringContent(getState());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Computes a square root \f$S\f$ of a covariance matrix \f$C\f$, for getGaussianVector().
 *  \param outSqRootCovar Square root \f$S\f$, such that \f$S S^T = C\f$.
 *  \param inCovar Covariance matrix \f$C\f$ (symmetric; only its lower triangle is read).
 *
 *  \f$S = Z D^{1/2}\f$, where the columns of \f$Z\f$ are the unit eigenvectors of
 *  \f$C\f$ and \f$D\f$ holds its eigenvalues. A failed eigendecomposition is
 *  detected in Debug builds only (assertion); \f$C\f$ must be positive
 *  semidefinite, or the square roots of negative eigenvalues are NaN.
 *
 *  The columns are in decreasing order of eigenvalue, the order
 *  PACC::Matrix::computeEigens produced before 4.0, so that component i of the
 *  quasi-random vector still goes along the i-th largest axis. Eigen's
 *  SelfAdjointEigenSolver gives them in increasing order; they are reversed here.
 *  The signs of the eigenvectors may differ from PACC's, which leaves
 *  \f$S S^T = C\f$ unchanged.
 */
void QuasiRandom::computeSqRootCovar(Eigen::MatrixXd& outSqRootCovar, const Eigen::MatrixXd& inCovar)
{
	Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> lSolver(inCovar);
	// Checked in Debug builds only; a Release build goes on after a failure, as PACC did.
	Beagle_AssertM(lSolver.info() == Eigen::Success); // computeSqRootCovar() eigen decomposition failed
	const Eigen::VectorXd lValues = lSolver.eigenvalues().reverse();
	outSqRootCovar = lSolver.eigenvectors().rowwise().reverse();
	for(Eigen::Index j = 0; j < lValues.size(); ++j) {
		outSqRootCovar.col(j) *= std::sqrt(lValues[j]);
	}
}

/*!
 *  \brief Advances to the next point and returns its components as integer fractions.
 *  \param outValues Numerator \f$v_d\f$ of each component, one per base (the
 *    dimensionality rounded up to even).
 *  \param outMaxValues Denominator \f$b_d^{\,k}\f$ of each component: component
 *    \f$d\f$ is \f$v_d / b_d^{\,k} \in [0, 1)\f$.
 *
 *  For each base, increments the base-\f$b_d\f$ counter (with carry), then reads
 *  its digits from the most significant to the least significant, applying the
 *  permutation, so that the least significant digit gets the largest weight:
 *  the scrambled radical inverse of the class description. When a denominator
 *  comes near \c LONG_MAX, the counters and the point count restart at 0 after
 *  the point is computed, so that the next point is the first of the sequence.
 */
void QuasiRandom::generateSequence(std::vector<unsigned long>& outValues, std::vector<unsigned long>& outMaxValues)
{
	outValues.resize(mBases.size());
	outMaxValues.resize(mBases.size());
	bool lShouldReset = false;
	for(unsigned int i = 0; i < mBases.size(); ++i) {

		// Increment the counter values according to their basis.
		unsigned int lIndex = 0;
		while((lIndex < mCounters[i].size()) && (mCounters[i][lIndex] == (mBases[i] - 1))) {
			mCounters[i][lIndex] = 0;
			++lIndex;
		}
		if(lIndex == mCounters[i].size())
			mCounters[i].push_back(1);
		else
			++mCounters[i][lIndex];

		// Unscramble the counter value and convert it from its prime basis.
		const unsigned int lCountSizeI = mCounters[i].size();
		unsigned long      lBasesPow = mBases[i];
		outValues[i] = mPermutations[i][mCounters[i][lCountSizeI - 1]];
		for(unsigned int j = lCountSizeI - 1; j >= 1; --j) {
			outValues[i] += (mPermutations[i][mCounters[i][j - 1]] * lBasesPow);
			lBasesPow *= mBases[i];
		}
		outMaxValues[i] = lBasesPow;

		// Check if we should reset counters.
		if(lBasesPow >= (LONG_MAX / mBases[i])) lShouldReset = true;
	}

	// Reset counters when we are getting near LONG_MAX on one component.
	if(lShouldReset) {
		// PACC::QRandSequencer cleared the outer vector mCounters here instead of
		// each mCounters[i], and the next draw indexed the empty vector (undefined
		// behaviour). Reached only when a base power gets near LONG_MAX, after
		// about 1e15 draws or more with the bases reset() picks.
		for(unsigned int i = 0; i < mCounters.size(); ++i) mCounters[i].clear();
		mCount = 0;
	} else
		++mCount;
}

/*!
 *  \brief Draws the next point as a standard normal vector, \f$N(0, I)\f$.
 *  \param outVector Vector drawn, resized to the dimensionality.
 *
 *  Components \f$x_{2i}\f$ and \f$x_{2i+1}\f$ of the point give, by the
 *  Box-Muller method, \f$r \cos\phi\f$ and \f$r \sin\phi\f$ with
 *  \f$r = \sqrt{-2 \ln(1 - x_{2i})}\f$ and \f$\phi = 2 \pi x_{2i+1}\f$. With an odd
 *  dimensionality, the last value is dropped.
 */
void QuasiRandom::getGaussianVector(Eigen::VectorXd& outVector)
{
	std::vector<unsigned long> lValues, lMaxValues;
	generateSequence(lValues, lMaxValues);
	Beagle_AssertM((lValues.size() % 2) == 0 && (lMaxValues.size() % 2) == 0); // getGaussianVector() internal error
	outVector.resize(lValues.size());
	// Box-Muller method to get gaussian distributions.
	for(unsigned int i = 0; i < lValues.size(); i += 2) {
		const double lX1 = double(lValues[i]) / double(lMaxValues[i]);
		const double lX2 = double(lValues[i + 1]) / double(lMaxValues[i + 1]);
		const double lR = std::sqrt(-2.0 * std::log(1.0 - lX1));
		const double lPhi = 2.0 * M_PI * lX2;
		outVector[i] = lR * std::cos(lPhi);
		outVector[i + 1] = lR * std::sin(lPhi);
	}
	outVector.conservativeResize(mDimensionality);
}

/*!
 *  \brief Draws the next point as a normal vector around a center; see the warning on the scaling.
 *  \param outVector Vector drawn, of the dimensionality.
 *  \param inCenter Center of the distribution; its size must be the
 *    dimensionality (checked in Debug builds).
 *  \param inStDev Standard deviations; its size must be the dimensionality
 *    (checked in Debug builds).
 *
 *  \warning Meant to give \f$N(c, \mathrm{diag}(\sigma)^2)\f$, it scales the
 *  whole standard normal vector by the product of all the \p inStDev values
 *  instead of component \f$i\f$ by \f$\sigma_i\f$, a defect kept from PACC so
 *  that the draws stay identical. The result is \p inCenter +
 *  \f$(\prod_i \sigma_i)\, z\f$. No operator of the library calls this overload.
 */
void QuasiRandom::getGaussianVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inCenter, const Eigen::VectorXd& inStDev)
{
	Beagle_AssertM(inCenter.size() == mDimensionality); // getGaussianVector() invalid size for the center vector
	Beagle_AssertM(inStDev.size() == mDimensionality); // getGaussianVector() invalid size for the stdev vector

	// generate N(0,I) vector
	getGaussianVector(outVector);
	// apply scales
	// Known PACC defect, kept as is so that results stay identical to
	// PACC::QRandSequencer: this multiplies the whole vector by every inStDev[i]
	// (the product of all the standard deviations) instead of scaling component i
	// by inStDev[i]. No operator of the library calls this overload.
	for(unsigned int i = 0; i < outVector.size(); ++i) outVector *= inStDev[i];
	// apply translation
	outVector += inCenter;
}

/*!
 *  \brief Draws the next point as a normal vector with a given center and covariance, \f$N(c, C)\f$.
 *  \param outVector Vector drawn: \p inCenter + \f$S z\f$, with \f$z\f$ the
 *    standard normal vector of getGaussianVector(Eigen::VectorXd&).
 *  \param inCenter Center \f$c\f$; its size must be the dimensionality (checked in
 *    Debug builds).
 *  \param inSqRootCovar Square root \f$S\f$ of the covariance (\f$S S^T = C\f$),
 *    as computeSqRootCovar() gives it; square, of the dimensionality (checked in
 *    Debug builds).
 */
void QuasiRandom::getGaussianVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inCenter, const Eigen::MatrixXd& inSqRootCovar)
{
	Beagle_AssertM(inCenter.size() == mDimensionality); // getGaussianVector() invalid size for the center vector
	Beagle_AssertM((inSqRootCovar.cols() == mDimensionality) && (inSqRootCovar.rows() == mDimensionality)); // getGaussianVector() invalid size for the covariance matrix

	// generate N(0,I) vector
	getGaussianVector(outVector);
	// apply transform matrix
	outVector = inCenter + (inSqRootCovar * outVector);
}

/*!
 *  \brief Draws the next point as an integer vector, every component in [\p inMinValue, \p inMaxValue).
 *  \param outSequence Vector drawn, resized to the dimensionality.
 *  \param inMinValue Smallest value, included.
 *  \param inMaxValue Upper bound, excluded; must exceed \p inMinValue (checked in
 *    Debug builds). Callers that want an inclusive bound pass the maximum plus 1.
 */
void QuasiRandom::getIntegerSequence(std::vector<long>& outSequence, long inMinValue, long inMaxValue)
{
	Beagle_AssertM(inMinValue < inMaxValue); // getIntegerSequence() min value must be less than max value

	std::vector<long> lMinValues(mDimensionality, inMinValue);
	std::vector<long> lMaxValues(mDimensionality, inMaxValue);
	getIntegerSequence(outSequence, lMinValues, lMaxValues);
}

/*!
 *  \brief Draws the next point as an integer vector, component \f$i\f$ in [\p inMinValues[i], \p inMaxValues[i]).
 *  \param outSequence Vector drawn, resized to the dimensionality.
 *  \param inMinValues Smallest value of each component, included; its size must
 *    be the dimensionality (checked in Debug builds).
 *  \param inMaxValues Upper bound of each component, excluded; must exceed the
 *    corresponding minimum (checked in Debug builds).
 *
 *  Component \f$i\f$ is \f$\mathit{min}_i + \lfloor (v_i / b_i^{\,k})\,
 *  (\mathit{max}_i - \mathit{min}_i) \rfloor\f$, computed in integers when the range is below
 *  \c LONG_MAX / 20000 and in double precision otherwise (see the limits in the
 *  class description).
 */
void QuasiRandom::getIntegerSequence(std::vector<long>& outSequence, const std::vector<long>& inMinValues, const std::vector<long>& inMaxValues)
{
	Beagle_AssertM(inMinValues.size() == mDimensionality); // getIntegerSequence() invalid min value vector size
	Beagle_AssertM(inMaxValues.size() == mDimensionality); // getIntegerSequence() invalid max value vector size

	std::vector<unsigned long> lValues, lMaxValues;
	generateSequence(lValues, lMaxValues);
	outSequence.resize(mDimensionality);
	for(unsigned int i = 0; i < mDimensionality; ++i) {
		Beagle_AssertM(inMinValues[i] < inMaxValues[i]); // getIntegerSequence() min value must be less than max value
		const unsigned long lMaxMinRange = inMaxValues[i] - inMinValues[i];
		if(lMaxMinRange < (LONG_MAX / 20000)) {
			outSequence[i] = (lValues[i] * lMaxMinRange) / lMaxValues[i];
		} else {
			outSequence[i] = (long)std::floor(double(lValues[i]) / double(lMaxValues[i]) * double(lMaxMinRange));
		}
		outSequence[i] += inMinValues[i];
	}
}

/*!
 *  \brief Returns the state of the generator as text.
 *  \return The dimensionality, each base followed by its permutation (without
 *    the leading 0), and the number of points drawn, separated by commas; an
 *    empty string at dimensionality 0. See the class description.
 */
std::string QuasiRandom::getState(void) const
{
	if(mBases.size() == 0) return std::string("");
	std::ostringstream lOSS;
	lOSS << mDimensionality << ',';
	for(unsigned int i = 0; i < mBases.size(); ++i) {
		lOSS << mBases[i] << ',';
		for(unsigned int j = 1; j < mBases[i]; ++j) lOSS << mPermutations[i][j] << ',';
	}
	lOSS << mCount;
	return lOSS.str();
}

/*!
 *  \brief Draws the next point as a real vector, every component in [\p inMinValue, \p inMaxValue).
 *  \param outVector Vector drawn, resized to the dimensionality.
 *  \param inMinValue Lower end, included.
 *  \param inMaxValue Upper end, excluded; must exceed \p inMinValue (checked in
 *    Debug builds).
 */
void QuasiRandom::getUniformVector(Eigen::VectorXd& outVector, double inMinValue, double inMaxValue)
{
	Beagle_AssertM(inMinValue < inMaxValue); // getUniformVector() min value must be less than max value

	const Eigen::VectorXd lMinValues = Eigen::VectorXd::Constant(mDimensionality, inMinValue);
	const Eigen::VectorXd lMaxValues = Eigen::VectorXd::Constant(mDimensionality, inMaxValue);
	getUniformVector(outVector, lMinValues, lMaxValues);
}

/*!
 *  \brief Draws the next point as a real vector, component \f$i\f$ in [\p inMinValues[i], \p inMaxValues[i]).
 *  \param outVector Vector drawn, resized to the dimensionality.
 *  \param inMinValues Lower end of each component, included; its size must be
 *    the dimensionality (checked in Debug builds).
 *  \param inMaxValues Upper end of each component, excluded; must exceed the
 *    corresponding lower end (checked in Debug builds).
 */
void QuasiRandom::getUniformVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inMinValues, const Eigen::VectorXd& inMaxValues)
{
	Beagle_AssertM(inMinValues.size() == mDimensionality); // getUniformVector() invalid min value vector size
	Beagle_AssertM(inMaxValues.size() == mDimensionality); // getUniformVector() invalid max value vector size

	std::vector<unsigned long> lValues, lMaxValues;
	generateSequence(lValues, lMaxValues);
	outVector.resize(mDimensionality);
	for(unsigned int i = 0; i < mDimensionality; ++i) {
		Beagle_AssertM(inMinValues[i] < inMaxValues[i]); // getUniformVector() min value must be less than max value
		const double lMaxMinRange = inMaxValues[i] - inMinValues[i];
		outVector[i] = lMaxMinRange * (double(lValues[i]) / double(lMaxValues[i]));
		outVector[i] += inMinValues[i];
	}
}

/*!
 *  \brief Restarts the sequence with a given dimensionality and new random bases and permutations.
 *  \param inDimensionality Dimensionality of the vectors generated, at most 1000
 *    (checked in Debug builds).
 *  \param ioRand Randomizer used to scramble the bases and the permutations.
 *
 *  Takes the first \f$m\f$ primes, \f$m\f$ the dimensionality rounded up to even,
 *  shuffles their order with Beagle::randomShuffle(), then for each base draws
 *  a permutation of its digits 1 to \f$b - 1\f$ (0 stays in place), component
 *  by component. The counters and the point count restart at 0.
 */
void QuasiRandom::reset(unsigned int inDimensionality, Randomizer& ioRand)
{
	// 1000 first prime numbers.
	static const unsigned short l1000FirstPrimes[1000] = {
		2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127,
		131, 137, 139, 149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239, 241, 251, 257,
		263, 269, 271, 277, 281, 283, 293, 307, 311, 313, 317, 331, 337, 347, 349, 353, 359, 367, 373, 379, 383, 389, 397, 401,
		409, 419, 421, 431, 433, 439, 443, 449, 457, 461, 463, 467, 479, 487, 491, 499, 503, 509, 521, 523, 541, 547, 557, 563,
		569, 571, 577, 587, 593, 599, 601, 607, 613, 617, 619, 631, 641, 643, 647, 653, 659, 661, 673, 677, 683, 691, 701, 709,
		719, 727, 733, 739, 743, 751, 757, 761, 769, 773, 787, 797, 809, 811, 821, 823, 827, 829, 839, 853, 857, 859, 863, 877,
		881, 883, 887, 907, 911, 919, 929, 937, 941, 947, 953, 967, 971, 977, 983, 991, 997, 1009, 1013, 1019, 1021, 1031,
		1033, 1039, 1049, 1051, 1061, 1063, 1069, 1087, 1091, 1093, 1097, 1103, 1109, 1117, 1123, 1129, 1151, 1153, 1163,
		1171, 1181, 1187, 1193, 1201, 1213, 1217, 1223, 1229, 1231, 1237, 1249, 1259, 1277, 1279, 1283, 1289, 1291, 1297,
		1301, 1303, 1307, 1319, 1321, 1327, 1361, 1367, 1373, 1381, 1399, 1409, 1423, 1427, 1429, 1433, 1439, 1447, 1451,
		1453, 1459, 1471, 1481, 1483, 1487, 1489, 1493, 1499, 1511, 1523, 1531, 1543, 1549, 1553, 1559, 1567, 1571, 1579,
		1583, 1597, 1601, 1607, 1609, 1613, 1619, 1621, 1627, 1637, 1657, 1663, 1667, 1669, 1693, 1697, 1699, 1709, 1721,
		1723, 1733, 1741, 1747, 1753, 1759, 1777, 1783, 1787, 1789, 1801, 1811, 1823, 1831, 1847, 1861, 1867, 1871, 1873,
		1877, 1879, 1889, 1901, 1907, 1913, 1931, 1933, 1949, 1951, 1973, 1979, 1987, 1993, 1997, 1999, 2003, 2011, 2017,
		2027, 2029, 2039, 2053, 2063, 2069, 2081, 2083, 2087, 2089, 2099, 2111, 2113, 2129, 2131, 2137, 2141, 2143, 2153,
		2161, 2179, 2203, 2207, 2213, 2221, 2237, 2239, 2243, 2251, 2267, 2269, 2273, 2281, 2287, 2293, 2297, 2309, 2311,
		2333, 2339, 2341, 2347, 2351, 2357, 2371, 2377, 2381, 2383, 2389, 2393, 2399, 2411, 2417, 2423, 2437, 2441, 2447,
		2459, 2467, 2473, 2477, 2503, 2521, 2531, 2539, 2543, 2549, 2551, 2557, 2579, 2591, 2593, 2609, 2617, 2621, 2633,
		2647, 2657, 2659, 2663, 2671, 2677, 2683, 2687, 2689, 2693, 2699, 2707, 2711, 2713, 2719, 2729, 2731, 2741, 2749,
		2753, 2767, 2777, 2789, 2791, 2797, 2801, 2803, 2819, 2833, 2837, 2843, 2851, 2857, 2861, 2879, 2887, 2897, 2903,
		2909, 2917, 2927, 2939, 2953, 2957, 2963, 2969, 2971, 2999, 3001, 3011, 3019, 3023, 3037, 3041, 3049, 3061, 3067,
		3079, 3083, 3089, 3109, 3119, 3121, 3137, 3163, 3167, 3169, 3181, 3187, 3191, 3203, 3209, 3217, 3221, 3229, 3251,
		3253, 3257, 3259, 3271, 3299, 3301, 3307, 3313, 3319, 3323, 3329, 3331, 3343, 3347, 3359, 3361, 3371, 3373, 3389,
		3391, 3407, 3413, 3433, 3449, 3457, 3461, 3463, 3467, 3469, 3491, 3499, 3511, 3517, 3527, 3529, 3533, 3539, 3541,
		3547, 3557, 3559, 3571, 3581, 3583, 3593, 3607, 3613, 3617, 3623, 3631, 3637, 3643, 3659, 3671, 3673, 3677, 3691,
		3697, 3701, 3709, 3719, 3727, 3733, 3739, 3761, 3767, 3769, 3779, 3793, 3797, 3803, 3821, 3823, 3833, 3847, 3851,
		3853, 3863, 3877, 3881, 3889, 3907, 3911, 3917, 3919, 3923, 3929, 3931, 3943, 3947, 3967, 3989, 4001, 4003, 4007,
		4013, 4019, 4021, 4027, 4049, 4051, 4057, 4073, 4079, 4091, 4093, 4099, 4111, 4127, 4129, 4133, 4139, 4153, 4157,
		4159, 4177, 4201, 4211, 4217, 4219, 4229, 4231, 4241, 4243, 4253, 4259, 4261, 4271, 4273, 4283, 4289, 4297, 4327,
		4337, 4339, 4349, 4357, 4363, 4373, 4391, 4397, 4409, 4421, 4423, 4441, 4447, 4451, 4457, 4463, 4481, 4483, 4493,
		4507, 4513, 4517, 4519, 4523, 4547, 4549, 4561, 4567, 4583, 4591, 4597, 4603, 4621, 4637, 4639, 4643, 4649, 4651,
		4657, 4663, 4673, 4679, 4691, 4703, 4721, 4723, 4729, 4733, 4751, 4759, 4783, 4787, 4789, 4793, 4799, 4801, 4813,
		4817, 4831, 4861, 4871, 4877, 4889, 4903, 4909, 4919, 4931, 4933, 4937, 4943, 4951, 4957, 4967, 4969, 4973, 4987,
		4993, 4999, 5003, 5009, 5011, 5021, 5023, 5039, 5051, 5059, 5077, 5081, 5087, 5099, 5101, 5107, 5113, 5119, 5147,
		5153, 5167, 5171, 5179, 5189, 5197, 5209, 5227, 5231, 5233, 5237, 5261, 5273, 5279, 5281, 5297, 5303, 5309, 5323,
		5333, 5347, 5351, 5381, 5387, 5393, 5399, 5407, 5413, 5417, 5419, 5431, 5437, 5441, 5443, 5449, 5471, 5477, 5479,
		5483, 5501, 5503, 5507, 5519, 5521, 5527, 5531, 5557, 5563, 5569, 5573, 5581, 5591, 5623, 5639, 5641, 5647, 5651,
		5653, 5657, 5659, 5669, 5683, 5689, 5693, 5701, 5711, 5717, 5737, 5741, 5743, 5749, 5779, 5783, 5791, 5801, 5807,
		5813, 5821, 5827, 5839, 5843, 5849, 5851, 5857, 5861, 5867, 5869, 5879, 5881, 5897, 5903, 5923, 5927, 5939, 5953,
		5981, 5987, 6007, 6011, 6029, 6037, 6043, 6047, 6053, 6067, 6073, 6079, 6089, 6091, 6101, 6113, 6121, 6131, 6133,
		6143, 6151, 6163, 6173, 6197, 6199, 6203, 6211, 6217, 6221, 6229, 6247, 6257, 6263, 6269, 6271, 6277, 6287, 6299,
		6301, 6311, 6317, 6323, 6329, 6337, 6343, 6353, 6359, 6361, 6367, 6373, 6379, 6389, 6397, 6421, 6427, 6449, 6451,
		6469, 6473, 6481, 6491, 6521, 6529, 6547, 6551, 6553, 6563, 6569, 6571, 6577, 6581, 6599, 6607, 6619, 6637, 6653,
		6659, 6661, 6673, 6679, 6689, 6691, 6701, 6703, 6709, 6719, 6733, 6737, 6761, 6763, 6779, 6781, 6791, 6793, 6803,
		6823, 6827, 6829, 6833, 6841, 6857, 6863, 6869, 6871, 6883, 6899, 6907, 6911, 6917, 6947, 6949, 6959, 6961, 6967,
		6971, 6977, 6983, 6991, 6997, 7001, 7013, 7019, 7027, 7039, 7043, 7057, 7069, 7079, 7103, 7109, 7121, 7127, 7129,
		7151, 7159, 7177, 7187, 7193, 7207, 7211, 7213, 7219, 7229, 7237, 7243, 7247, 7253, 7283, 7297, 7307, 7309, 7321,
		7331, 7333, 7349, 7351, 7369, 7393, 7411, 7417, 7433, 7451, 7457, 7459, 7477, 7481, 7487, 7489, 7499, 7507, 7517,
		7523, 7529, 7537, 7541, 7547, 7549, 7559, 7561, 7573, 7577, 7583, 7589, 7591, 7603, 7607, 7621, 7639, 7643, 7649,
		7669, 7673, 7681, 7687, 7691, 7699, 7703, 7717, 7723, 7727, 7741, 7753, 7757, 7759, 7789, 7793, 7817, 7823, 7829,
		7841, 7853, 7867, 7873, 7877, 7879, 7883, 7901, 7907, 7919};

	// Get prime numbers used as basis.
	Beagle_AssertM(inDimensionality <= 1000); // reset() dimensionality cannot exceed 1000
	const unsigned int lDim = inDimensionality + (inDimensionality % 2);
	mBases.resize(lDim);
	for(unsigned int i = 0; i < lDim; ++i) mBases[i] = l1000FirstPrimes[i];
	randomShuffle(mBases.begin(), mBases.end(), ioRand);
	// Reset counters to 0.
	mCounters.resize(lDim);
	for(unsigned int i = 0; i < lDim; ++i) mCounters[i].clear();
	// Set permutations for the different basis.
	mPermutations.resize(lDim);
	for(unsigned int i = 0; i < lDim; ++i) {
		mPermutations[i].resize(mBases[i]);
		for(unsigned int j = 0; j < mPermutations[i].size(); ++j) mPermutations[i][j] = j;
		randomShuffle(mPermutations[i].begin() + 1, mPermutations[i].end(), ioRand);
	}
	// Set dimensionality and counter values.
	mDimensionality = inDimensionality;
	mCount = 0;
}

/*!
 *  \brief Sets the state of the generator from the text getState() writes.
 *  \param inState State text. An empty string (the state getState() writes at
 *    dimensionality 0) empties the bases, counters and permutations and sets
 *    the dimensionality and the point count to 0.
 *
 *  Reads the dimensionality, the bases, the permutations and the point count,
 *  then rebuilds each base's counter from the count (its base-\f$b\f$ digits), so
 *  that the next point drawn is the one that followed when the state was
 *  saved.
 *  \throw Beagle::RunTimeException If the text is malformed (since 4.0; it gave
 *    undefined results): a field that is not a non-negative integer, a base
 *    below 2, a permutation that is not one of 1 to its base minus 1, or too
 *    few or too many numbers. The generator is then left unchanged.
 */
void QuasiRandom::setState(const std::string& inState)
{
	// An empty state is dimensionality 0, as written by getState().
	if(inState.empty()) {
		mBases.clear();
		mCounters.clear();
		mPermutations.clear();
		mDimensionality = 0;
		mCount = 0;
		return;
	}

	// Split the comma-separated numbers, each read strictly.
	std::vector<unsigned int> lNumbers;
	std::string::size_type    lBegin = 0;
	while(true) {
		const std::string::size_type lComma = inState.find(',', lBegin);
		const std::string            lField = inState.substr(lBegin, (lComma == std::string::npos) ? std::string::npos : (lComma - lBegin));
		unsigned int                 lValue = 0;
		if(!detail::parseWrappedValue(lField, lValue))
			throw Beagle_RunTimeExceptionM("QuasiRandom::setState(): invalid number '" + lField + "' in state '" + inState + "'");
		lNumbers.push_back(lValue);
		if(lComma == std::string::npos) break;
		lBegin = lComma + 1;
	}

	// Dimensionality, then for each base the base and its permutation of 1..b-1,
	// then the point count; validated before the generator is changed.
	const std::string  lInvalid = "QuasiRandom::setState(): invalid state '" + inState + "': ";
	std::size_t        lPos = 0;
	const unsigned int lDimensionality = lNumbers[lPos++];
	const std::size_t  lDim = std::size_t(lDimensionality) + (lDimensionality % 2);
	// Each base takes at least two numbers, its value and one digit.
	if((2 * lDim) > lNumbers.size()) throw Beagle_RunTimeExceptionM(lInvalid + "too few numbers");
	std::vector<unsigned int>              lBases(lDim);
	std::vector<std::vector<unsigned int>> lPermutations(lDim);
	for(std::size_t i = 0; i < lDim; ++i) {
		if(lPos >= lNumbers.size()) throw Beagle_RunTimeExceptionM(lInvalid + "too few numbers");
		lBases[i] = lNumbers[lPos++];
		if(lBases[i] < 2) throw Beagle_RunTimeExceptionM(lInvalid + "a base is below 2");
		if((lNumbers.size() - lPos) < lBases[i]) throw Beagle_RunTimeExceptionM(lInvalid + "too few numbers");
		lPermutations[i].assign(lBases[i], 0);
		std::vector<bool> lSeen(lBases[i], false);
		for(unsigned int j = 1; j < lBases[i]; ++j) {
			const unsigned int lDigit = lNumbers[lPos++];
			if((lDigit == 0) || (lDigit >= lBases[i]) || lSeen[lDigit])
				throw Beagle_RunTimeExceptionM(lInvalid + "a permutation is not one of 1 to its base minus 1");
			lSeen[lDigit] = true;
			lPermutations[i][j] = lDigit;
		}
	}
	if(lPos >= lNumbers.size()) throw Beagle_RunTimeExceptionM(lInvalid + "too few numbers");
	const unsigned int lCount = lNumbers[lPos++];
	if(lPos != lNumbers.size()) throw Beagle_RunTimeExceptionM(lInvalid + "too many numbers");

	mDimensionality = lDimensionality;
	mBases = lBases;
	mPermutations = lPermutations;
	mCount = lCount;

	// Set counters values.
	mCounters.resize(lDim);
	for(std::size_t i = 0; i < lDim; ++i) {
		mCounters[i].clear();
		unsigned int lCounterI = mCount;
		while(lCounterI > 0) {
			const unsigned int lRemaining = lCounterI % mBases[i];
			mCounters[i].push_back(lRemaining);
			lCounterI = (lCounterI - lRemaining) / mBases[i];
		}
	}
}
