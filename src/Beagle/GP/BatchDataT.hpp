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
 *  \file   Beagle/GP/BatchDataT.hpp
 *  \brief  Definition and implementation of the class template GP::BatchDataT.
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::BatchDataT, the columns of a data set cut into chunks of
 *  batch width. Since 4.1.0.
 */

#ifndef Beagle_GP_BatchDataT_hpp
#define Beagle_GP_BatchDataT_hpp

#include <sstream>
#include <string>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/RunTimeException.hpp"
#include "Beagle/GP/BatchT.hpp"
#include "Beagle/GP/BitBatchT.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class BatchDataT Beagle/GP/BatchDataT.hpp "Beagle/GP/BatchDataT.hpp"
 *  \brief Columns of a data set (inputs and expected outputs), cut into chunks of
 *    the width of a batch type.
 *  \tparam B Batch type of the chunks, a Beagle::GP::BatchT or a
 *    Beagle::GP::BitBatchT.
 *  \ingroup GPF
 *  \ingroup BatchGP
 *
 *  A batch evaluation operator builds one BatchDataT from its data set, usually
 *  in init(), and runs each individual on it with
 *  Beagle::GP::EvaluationOp::runChunks(). Each column holds one value per
 *  fitness case: an input column has a name, the name of the primitives
 *  (Beagle::GP::TokenT on \p B) that receive its values, and a column without
 *  a name (an expected output, a weight) is only read by the reduction.
 *
 *  \par Layout
 *  With N cases and the width W of \p B (`BatchTraits<B>::Width`), each column
 *  is cut into \f$\lceil N / W \rceil\f$ chunks: chunk \e c holds cases
 *  \f$cW\f$ to \f$cW + W - 1\f$ in its lanes 0 to W - 1. When W does not divide N,
 *  the last chunk has \f$N - (\lceil N/W \rceil - 1)W\f$ valid lanes
 *  (getChunkSize()), and its other lanes, the padding, repeat the last case, so
 *  that they hold ordinary values for the primitives; reductions skip them. For
 *  example, 20 cases with W = 32 make one chunk of 20 valid lanes; 2048 Boolean
 *  cases with a 32-word Beagle::GP::BitBatchT make one full chunk.
 *
 *  \par Threading
 *  The chunks are only read during evaluation, so the threads that evaluate a
 *  deme share one BatchDataT. Fill it outside parallel regions.
 *
 *  \sa Beagle::GP::EvaluationOp::runChunks(), Beagle::GP::BatchT
 */
template <class B>
class BatchDataT
{

	static_assert(BatchTraits<B>::IsBatch, "GP::BatchDataT needs a batch type (GP::BatchT or GP::BitBatchT)");

public:

	//! Element type of the cases (bool for a Beagle::GP::BitBatchT).
	typedef typename BatchTraits<B>::Value Value;

	//! Constructs empty data: no column, no case.
	BatchDataT() :
		mNumberCases(0)
	{ }

	//! Removes every column; the number of cases is set again by the next column added.
	void clear()
	{
		mNames.clear();
		mChunks.clear();
		mNumberCases = 0;
	}

	/*!
	 *  \brief Adds a column, cut into chunks.
	 *  \param inValues Value of each case, in case order.
	 *  \param inName Name of the primitives that receive the column
	 *    (Beagle::GP::EvaluationOp::runChunks() sets them); empty (the default) for a
	 *    column that is not an input, such as the expected outputs.
	 *  \return Index of the column, for getChunk().
	 *  \throw Beagle::RunTimeException If \p inValues is empty, or if its size
	 *    differs from that of the columns already added.
	 */
	unsigned int addColumn(const std::vector<Value>& inValues, const std::string& inName = "")
	{
		Beagle_StackTraceBeginM();
		if(inValues.empty()) throw Beagle_RunTimeExceptionM("Could not add an empty column to the batch data!");
		if(mChunks.empty())
			mNumberCases = (unsigned int)inValues.size();
		else if(inValues.size() != mNumberCases) {
			std::ostringstream lOSS;
			lOSS << "Could not add a column of " << inValues.size() << " cases to batch data of ";
			lOSS << mNumberCases << " cases!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		const unsigned int lWidth = BatchTraits<B>::Width;
		const unsigned int lChunks = (mNumberCases + lWidth - 1) / lWidth;
		std::vector<B>     lColumn(lChunks);
		for(unsigned int i = 0; i < lChunks * lWidth; ++i) {
			const Value lValue = inValues[(i < mNumberCases) ? i : (mNumberCases - 1)];
			if constexpr(BatchTraits<B>::IsBitBatch)
				lColumn[i / lWidth].set(i % lWidth, lValue);
			else
				lColumn[i / lWidth][i % lWidth] = lValue;
		}
		mNames.push_back(inName);
		mChunks.push_back(lColumn);
		return (unsigned int)(mChunks.size() - 1);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of fitness cases.
	 *  \return The size of the columns; 0 before the first column.
	 */
	inline unsigned int getNumberCases() const
	{
		return mNumberCases;
	}

	/*!
	 *  \brief Returns the number of chunks of each column.
	 *  \return \f$\lceil N / W \rceil\f$ for N cases and width W; 0 without columns.
	 */
	inline unsigned int getNumberChunks() const
	{
		return (mNumberCases + BatchTraits<B>::Width - 1) / BatchTraits<B>::Width;
	}

	/*!
	 *  \brief Returns the number of columns.
	 *  \return The number of columns added since construction or clear().
	 */
	inline unsigned int getNumberColumns() const
	{
		return (unsigned int)mChunks.size();
	}

	/*!
	 *  \brief Returns the number of valid lanes of a chunk.
	 *  \param inChunk Index of the chunk, less than getNumberChunks() (checked in
	 *    Debug builds only).
	 *  \return The width of the batch type, or fewer for a last chunk that the
	 *    cases do not fill; the lanes after it are padding (see the class
	 *    description).
	 */
	inline unsigned int getChunkSize(unsigned int inChunk) const
	{
		Beagle_AssertM(inChunk < getNumberChunks());
		const unsigned int lFirst = inChunk * BatchTraits<B>::Width;
		const unsigned int lLeft = mNumberCases - lFirst;
		return (lLeft < BatchTraits<B>::Width) ? lLeft : BatchTraits<B>::Width;
	}

	/*!
	 *  \brief Returns a chunk of a column.
	 *  \param inColumn Index of the column, as addColumn() returned it (checked in
	 *    Debug builds only).
	 *  \param inChunk Index of the chunk (checked in Debug builds only).
	 *  \return The batch of the cases of the chunk.
	 */
	inline const B& getChunk(unsigned int inColumn, unsigned int inChunk) const
	{
		Beagle_AssertM(inColumn < mChunks.size());
		Beagle_AssertM(inChunk < mChunks[inColumn].size());
		return mChunks[inColumn][inChunk];
	}

	/*!
	 *  \brief Returns the name of a column.
	 *  \param inColumn Index of the column (checked in Debug builds only).
	 *  \return The name of the primitives the column is an input of; empty for a
	 *    column that is not an input.
	 */
	inline const std::string& getColumnName(unsigned int inColumn) const
	{
		Beagle_AssertM(inColumn < mNames.size());
		return mNames[inColumn];
	}

private:

	std::vector<std::string>    mNames;        //!< Name of each column; empty for a column that is not an input.
	std::vector<std::vector<B>> mChunks;       //!< Chunks of each column: mChunks[column][chunk].
	unsigned int                mNumberCases;  //!< Number of cases of every column.
};

}
}

#endif // Beagle_GP_BatchDataT_hpp
