/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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
 *  \file   Beagle/GP/BatchT.hpp
 *  \brief  Definition and implementation of the class template GP::BatchT and of
 *    the batch traits GP::BatchTraits.
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::BatchT, the datum that holds the values of an expression
 *  on a fixed number of fitness cases, its traits Beagle::GP::BatchTraits, the
 *  reduction Beagle::GP::sumSquaredErrors() and the overload of
 *  Beagle::absolute() for batches. Also defines the documentation group
 *  BatchGP. Since 4.1.0.
 */

/*!
 *  \defgroup BatchGP Batch evaluation of GP programs
 *  \ingroup GPF
 *  \brief Running a GP program once on many fitness cases: batch data, batch
 *    primitives, chunking and reduction helpers (since 4.1.0).
 *
 *  The usual GP evaluation (Beagle::GP::EvaluationOp) runs a tree once per
 *  fitness case: each run walks the tree node by node, with a virtual call, an
 *  argument fetch and a type cast per node, to compute one number. In a batch
 *  evaluation, the datum of a node holds the values of the node on a block of
 *  fitness cases, its lanes, and the tree runs once per block: the per-node work
 *  is paid once for all the lanes, and the arithmetic of each primitive is a
 *  loop over the lanes that the compiler can vectorize.
 *
 *  \par Datum types
 *  - Beagle::GP::BatchT<T, W>: W values of type T (W = 32 by default), stored in
 *    the object itself, so that a datum on the stack needs no allocation.
 *    Beagle::GP::BatchDouble is BatchT<double, 32>.
 *  - Beagle::GP::BitBatchT<W>: 64 W Boolean values packed in W 64-bit words
 *    (W = 32, 2048 cases, by default); the Boolean operations work on whole
 *    words. Beagle::GP::BitBatch is BitBatchT<32>.
 *
 *  Beagle::GP::BatchTraits tells the templates of the library whether a type is
 *  a batch, and gives its element type and width.
 *
 *  \par Primitives
 *  The templates Beagle::GP::AddT, Beagle::GP::SubtractT,
 *  Beagle::GP::MultiplyT, Beagle::GP::DivideT (protected lane by lane),
 *  Beagle::GP::AbsT, Beagle::GP::IfThenElseT and Beagle::GP::TokenT work on a
 *  BatchT unchanged. The unary functions are Beagle::GP::UnaryMathT and its
 *  forms Beagle::GP::SinT, Beagle::GP::CosT, Beagle::GP::ExpT and
 *  Beagle::GP::LogT, which share their guards with Beagle::GP::Sin,
 *  Beagle::GP::Cos, Beagle::GP::Exp and Beagle::GP::Log. The Boolean
 *  operations on a BitBatchT are Beagle::GP::LogicalBatchT (AND, OR, NOT,
 *  NAND, NOR, XOR), and Beagle::GP::IfThenElseT works on it too. The ephemeral
 *  constant is Beagle::GP::EphemeralBatchT, which draws and writes a scalar
 *  value and broadcasts it to every lane. Beagle::GP::PrimitiveSuperSet::addBatchPrimitives()
 *  puts the batch versions under the predefined names of the primitive super
 *  set (`ADD`, ..., `ARG`, `AND`, ..., `ARGB`), so that configuration files that
 *  name primitives, ADFs and modules work on batches.
 *
 *  \par Evaluation
 *  Beagle::GP::BatchDataT holds the columns of a data set cut into chunks of W
 *  cases, the last chunk padded, and
 *  Beagle::GP::EvaluationOp::runChunks() sets the input columns of each chunk,
 *  runs the individual once per chunk and hands each result to a reduction,
 *  for example Beagle::GP::sumSquaredErrors() or Beagle::GP::countEqual().
 *
 *  \par Equivalence with the scalar evaluation
 *  Each batch primitive computes, lane by lane, the operation of its scalar
 *  version, with the same guards, so each lane holds the value the scalar
 *  evaluation computes for that case. Reductions are plain sums in lane order;
 *  the compiler may vectorize or contract them (fused multiply-add) differently
 *  from the scalar loop of an evaluation operator, so a fitness computed by a
 *  batch evaluation may differ from the scalar one in its last bits. The batch
 *  path is equivalent to the scalar one, not bit-identical; compare them with a
 *  tolerance. Counts (Beagle::GP::countEqual()) are exact.
 *
 *  \par Execution limits
 *  The node-count and time limits of Beagle::GP::Context apply to each run of a
 *  tree, that is to each chunk: Beagle::GP::Individual::run() resets them at each
 *  call. A batch run executes every node once per chunk, and a conditional
 *  (Beagle::GP::IfThenElseT on a batch) executes both of its branches, since
 *  different lanes take different branches: the count of a batch run is the
 *  number of nodes in the tree (plus the called trees), where a scalar run counts
 *  only the branches taken.
 *
 *  \par What does not batch
 *  A primitive with side effects (the moves of the ant example) or whose control
 *  flow depends on the values (loops, lazy branches with effects) cannot be
 *  evaluated lane by lane in one pass; keep such problems on the scalar path.
 */

#ifndef Beagle_GP_BatchT_hpp
#define Beagle_GP_BatchT_hpp

#include <cmath>
#include <limits>
#include <sstream>
#include <string>
#include <type_traits>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class BatchTraits Beagle/GP/BatchT.hpp "Beagle/GP/BatchT.hpp"
 *  \brief Tells whether a datum type is a batch (Beagle::GP::BatchT or
 *    Beagle::GP::BitBatchT); this primary template is for the other types.
 *  \tparam T Datum type.
 *  \ingroup GPF
 *  \ingroup BatchGP
 *
 *  The library primitives that work on scalar and batch data
 *  (Beagle::GP::DivideT, Beagle::GP::IfThenElseT, Beagle::GP::UnaryMathT) test
 *  `BatchTraits<T>::IsBatch` at compile time to choose their lane-by-lane code.
 *  The specializations for the batch types also give `Value`, the element type
 *  (`bool` for a Beagle::GP::BitBatchT), and `Width`, the number of lanes. Since
 *  4.1.0.
 */
template <class T>
struct BatchTraits
{
	static constexpr bool IsBatch = false;     //!< False: \p T holds one value.
	static constexpr bool IsBitBatch = false;  //!< False: \p T is not a bit-packed batch.
};


/*!
 *  \class BatchT Beagle/GP/BatchT.hpp "Beagle/GP/BatchT.hpp"
 *  \brief Values of a GP expression on W fitness cases (lanes), one value of type
 *    \p T per lane.
 *  \tparam T Element type, an arithmetic type (double for Beagle::GP::BatchDouble).
 *  \tparam W Number of lanes, the chunk width (32 by default).
 *  \ingroup GPF
 *  \ingroup BatchGP
 *
 *  The datum of batch evaluation (see the group BatchGP). The W values are a
 *  plain array inside the object, so a batch on the stack (the temporaries of the
 *  primitives) needs no allocation; a BatchDouble takes 256 bytes plus the
 *  Beagle::Object header. The compound assignments `+=`, `-=`, `*=` and `/=`
 *  work lane by lane, which is what lets Beagle::GP::AddT,
 *  Beagle::GP::SubtractT and Beagle::GP::MultiplyT work on batches unchanged.
 *
 *  \par Initial values
 *  The default constructor leaves the lanes indeterminate when the object is
 *  default-initialized (`BatchT<double> lArg;`), which is what the temporaries of
 *  the primitives want: the child writes every lane. A value-initialized object
 *  (`BatchT<double>()`, `new BatchT<double>()`) has every lane 0, since the
 *  constructor is defaulted; this is what Beagle::GP::TokenT uses for a token
 *  built without a value. Read a lane only after it was written.
 *
 *  \par Padding
 *  When a data set does not fill its last chunk, Beagle::GP::BatchDataT repeats
 *  the last case in the remaining lanes. A program computes them like the
 *  others, and the reductions skip them, given the number of valid lanes.
 *
 *  \par XML
 *  write() writes the lanes as text separated by commas, with enough digits to
 *  read a floating-point value back exactly (as Beagle::ArrayT does), for the
 *  debug log of Beagle::GP::EvaluationOp::setValue(). A batch is not read from
 *  XML and does not appear in configuration files or milestones.
 *
 *  \par Threading
 *  A batch is a value: share none between threads that write it.
 *
 *  \sa Beagle::GP::BitBatchT, Beagle::GP::BatchDataT, Beagle::GP::BatchTraits
 */
template <class T, unsigned int W = 32>
class BatchT : public Object
{

	static_assert(W > 0, "A batch has at least one lane");
	static_assert(std::is_arithmetic<T>::value, "The element type of a GP::BatchT is an arithmetic type");

public:

	//! GP::BatchT allocator type.
	typedef AllocatorT<BatchT<T, W>, Object::Alloc>
		Alloc;
	//! GP::BatchT handle type.
	typedef PointerT<BatchT<T, W>, Object::Handle>
		Handle;
	//! GP::BatchT bag type.
	typedef ContainerT<BatchT<T, W>, Object::Bag>
		Bag;

	//! Element type of the lanes.
	typedef T Value;

	//! Number of lanes.
	static constexpr unsigned int Width = W;

	//! Constructs a batch whose lanes are indeterminate, or 0 when value-initialized (see the class description).
	BatchT() = default;

	/*!
	 *  \brief Constructs a batch with every lane set to a value.
	 *  \param inValue Value of every lane.
	 */
	explicit BatchT(const T& inValue)
	{
		fill(inValue);
	}

	/*!
	 *  \brief Returns a lane.
	 *  \param inLane Index of the lane, less than W (checked in Debug builds only).
	 *  \return The value of the lane, which may be changed.
	 */
	inline T& operator[](unsigned int inLane)
	{
		Beagle_AssertM(inLane < W);
		return mValues[inLane];
	}

	/*!
	 *  \brief Returns a lane (const version).
	 *  \param inLane Index of the lane, less than W (checked in Debug builds only).
	 *  \return The value of the lane.
	 */
	inline const T& operator[](unsigned int inLane) const
	{
		Beagle_AssertM(inLane < W);
		return mValues[inLane];
	}

	/*!
	 *  \brief Sets every lane to a value.
	 *  \param inValue Value of every lane.
	 */
	inline void fill(const T& inValue)
	{
		for(unsigned int k = 0; k < W; ++k) mValues[k] = inValue;
	}

	/*!
	 *  \brief Adds another batch, lane by lane.
	 *  \param inRight Batch added.
	 *  \return This batch.
	 */
	inline BatchT& operator+=(const BatchT& inRight)
	{
		for(unsigned int k = 0; k < W; ++k) mValues[k] += inRight.mValues[k];
		return *this;
	}

	/*!
	 *  \brief Subtracts another batch, lane by lane.
	 *  \param inRight Batch subtracted.
	 *  \return This batch.
	 */
	inline BatchT& operator-=(const BatchT& inRight)
	{
		for(unsigned int k = 0; k < W; ++k) mValues[k] -= inRight.mValues[k];
		return *this;
	}

	/*!
	 *  \brief Multiplies by another batch, lane by lane.
	 *  \param inRight Batch of the factors.
	 *  \return This batch.
	 */
	inline BatchT& operator*=(const BatchT& inRight)
	{
		for(unsigned int k = 0; k < W; ++k) mValues[k] *= inRight.mValues[k];
		return *this;
	}

	/*!
	 *  \brief Divides by another batch, lane by lane, without protection.
	 *  \param inRight Batch of the divisors.
	 *  \return This batch.
	 *
	 *  The primitive Beagle::GP::DivideT does not use it: it protects each lane
	 *  against small divisors.
	 */
	inline BatchT& operator/=(const BatchT& inRight)
	{
		for(unsigned int k = 0; k < W; ++k) mValues[k] /= inRight.mValues[k];
		return *this;
	}

	/*!
	 *  \brief Tests whether every lane equals the lane of another batch.
	 *  \param inRightObj Batch compared; must be a BatchT<T, W> (checked in Debug
	 *    builds, see castObjectT()).
	 *  \return True if the W lanes are equal with `==` (a NaN lane is never equal).
	 */
	virtual bool isEqual(const Object& inRightObj) const
	{
		Beagle_StackTraceBeginM();
		const BatchT& lRight = castObjectT<const BatchT&>(inRightObj);
		for(unsigned int k = 0; k < W; ++k) {
			if(!(mValues[k] == lRight.mValues[k])) return false;
		}
		return true;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Writes the lanes as text, separated by commas.
	 *  \param ioStreamer Streamer whose open element receives the text.
	 *  \param inIndent Unused.
	 *
	 *  Floating-point values are written with std::numeric_limits<T>::max_digits10
	 *  significant digits (detail::writeFloatingValue()).
	 */
	virtual void write(Beagle::XML::Streamer& ioStreamer, [[maybe_unused]] bool inIndent = true) const
	{
		Beagle_StackTraceBeginM();
		std::ostringstream lOSS;
		if constexpr(std::is_floating_point<T>::value) lOSS.precision(std::numeric_limits<T>::max_digits10);
		for(unsigned int k = 0; k < W; ++k) {
			if constexpr(std::is_floating_point<T>::value)
				detail::writeFloatingValue(lOSS, mValues[k]);
			else
				lOSS << mValues[k];
			if(k != (W - 1)) lOSS << ',';
		}
		ioStreamer.insertStringContent(lOSS.str());
		Beagle_StackTraceEndM();
	}

private:

	T mValues[W];  //!< Values of the lanes, lane 0 first.
};


/*!
 *  \brief Batch of 32 double values, the usual datum of batch symbolic regression.
 *  \ingroup BatchGP
 */
typedef BatchT<double, 32>
	BatchDouble;


/*!
 *  \brief Traits of a Beagle::GP::BatchT: a batch of W values of type \p T.
 *  \tparam T Element type.
 *  \tparam W Number of lanes.
 *  \ingroup BatchGP
 */
template <class T, unsigned int W>
struct BatchTraits<BatchT<T, W>>
{
	static constexpr bool         IsBatch = true;      //!< True: a batch.
	static constexpr bool         IsBitBatch = false;  //!< False: one element per lane.
	static constexpr unsigned int Width = W;           //!< Number of lanes.
	typedef T                     Value;               //!< Element type.
};


/*!
 *  \brief Sum of the squared differences between the first lanes of two batches.
 *  \tparam T Element type.
 *  \tparam W Number of lanes.
 *  \param inResult Values computed by a program.
 *  \param inTarget Expected values.
 *  \param inCount Number of lanes summed, the valid lanes of the chunk (at most W,
 *    checked in Debug builds only); the padding lanes after them are skipped.
 *  \return \f$\sum_{k < \mathrm{inCount}} (\mathrm{inTarget}_k - \mathrm{inResult}_k)^2\f$,
 *    summed in lane order, starting from 0.
 *  \ingroup BatchGP
 *
 *  A plain sum: the compiler may vectorize the differences and squares, or fuse
 *  a product and a sum, as it does for any loop, so the result may differ in its
 *  last bits from the same sum computed by a scalar evaluation operator (see the
 *  group BatchGP, Equivalence with the scalar evaluation).
 */
template <class T, unsigned int W>
inline T sumSquaredErrors(const BatchT<T, W>& inResult, const BatchT<T, W>& inTarget, unsigned int inCount)
{
	Beagle_AssertM(inCount <= W);
	T lSum = T(0);
	for(unsigned int k = 0; k < inCount; ++k) {
		const T lError = inTarget[k] - inResult[k];
		lSum += lError * lError;
	}
	return lSum;
}

}


/*!
 *  \brief Returns the absolute value of each lane of a batch.
 *  \tparam T Element type.
 *  \tparam W Number of lanes.
 *  \param inValue Batch.
 *  \return A batch whose lane \e k is Beagle::absolute() of lane \e k of \p inValue.
 *
 *  The overload that lets Beagle::GP::AbsT work on batches unchanged.
 */
template <class T, unsigned int W>
inline GP::BatchT<T, W> absolute(const GP::BatchT<T, W>& inValue)
{
	GP::BatchT<T, W> lResult;
	for(unsigned int k = 0; k < W; ++k) lResult[k] = Beagle::absolute(inValue[k]);
	return lResult;
}

}

#endif // Beagle_GP_BatchT_hpp
