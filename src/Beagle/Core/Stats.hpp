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
 *  \file   Beagle/Core/Stats.hpp
 *  \brief  Definition of class Stats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Measure, the summary of one statistic, and Beagle::Stats, the
 *  statistics of a deme or of the vivarium at one generation.
 */

#ifndef Beagle_Core_Stats_hpp
#define Beagle_Core_Stats_hpp

#include <string>

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Member.hpp"
#include "Beagle/Core/HashString.hpp"
#include "Beagle/Core/AssertException.hpp"
#include "Beagle/Core/RunTimeException.hpp"

#ifdef BEAGLE_HAVE_STDTR1_UNORDEREDMAP
#include <tr1/unordered_map>
#else
#ifdef BEAGLE_HAVE_STD_UNORDEREDMAP
#include <unordered_map>
#endif // BEAGLE_HAVE_STD_UNORDEREDMAP
#endif //BEAGLE_HAVE_STDTR1_UNORDEREDMAP

namespace Beagle
{


/*!
 *  \struct Measure Beagle/Core/Stats.hpp "Beagle/Core/Stats.hpp"
 *  \brief Summary of one statistic over a population: average, standard deviation, maximum, minimum.
 *  \ingroup Core
 *  \ingroup FitStats
 *
 *  An element of Beagle::Stats, filled by the statistics operators (for example
 *  the measure `fitness` of Beagle::EC::StatsCalcFitnessSimpleOp). The structure
 *  does no computation.
 */
struct Measure
{
	std::string mID;    //!< Name of the measure, such as `fitness`.
	double      mAvg;   //!< Average of the statistic over the population.
	double      mStd;   //!< Standard deviation of the statistic over the population.
	double      mMax;   //!< Maximum of the statistic over the population.
	double      mMin;   //!< Minimum of the statistic over the population.

	explicit Measure(std::string inID = "",
	                 double      inAvg = 0.0,
	                 double      inStd = 0.0,
	                 double      inMax = 0.0,
	                 double      inMin = 0.0);
};


/*!
 *  \class Stats Beagle/Core/Stats.hpp "Beagle/Core/Stats.hpp"
 *  \brief Statistics of a deme or of the vivarium at one generation: measures and named items.
 *  \ingroup Core
 *  \ingroup FitStats
 *
 *  A Stats object is a member (Beagle::Member) of each deme and of the vivarium,
 *  created from the factory's `Stats` concept. It holds:
 *  - a header: an identifier (`deme0`, `deme1`... for the demes, `vivarium` for
 *    the vivarium), the generation, and the population size over which the
 *    statistics were taken;
 *  - a vector of Beagle::Measure, one per summarized quantity, in the order the
 *    statistics operator produces them (a single `fitness` measure for a simple
 *    fitness, one per objective for a multi-objective fitness);
 *  - items: scalar values under string keys, such as the evaluation counters
 *    `processed` (individuals evaluated in the current generation) and
 *    `total-processed` (since the start of the run).
 *
 *  \par Validity
 *  The validity flag tells whether the statistics describe the current
 *  population. The evaluation operator (Beagle::EvaluationOp) sets the stats of
 *  the deme, and of the vivarium for the first deme, invalid when it starts
 *  evaluating a new generation, and continues the evaluation counters from the
 *  `total-processed` item of the previous ones; the statistics operator
 *  (Beagle::EC::StatsCalculateOp and its subclasses) recomputes the stats of a
 *  deme when they are invalid, recomputes those of the vivarium after the last
 *  deme, and sets them valid. Invalid stats are written as `valid="no"` with no content.
 *
 *  \par XML
 *  Written by Beagle::Member::write() as an element `Stats` with the type
 *  attribute, in milestones and in the log:
 *  \code{.xml}
 *  <Stats type="Stats" id="deme0" generation="5" popsize="100">
 *    <Item key="processed">56</Item>
 *    <Item key="total-processed">392</Item>
 *    <Measure id="fitness">
 *      <Avg>33.02</Avg>
 *      <Std>2.31804515343</Std>
 *      <Max>39</Max>
 *      <Min>26</Min>
 *    </Measure>
 *  </Stats>
 *  <Stats type="Stats" valid="no"/>
 *  \endcode
 *  Items are written in key order, then measures in vector order; values have 12
 *  significant digits (Beagle::dbl2str()), so statistics restored from a milestone
 *  may differ from the computed ones in the last digits.
 *
 *  \sa Beagle::EC::StatsCalculateOp, Beagle::Deme, Beagle::Vivarium
 */
class Stats : public Member, public std::vector<Measure>
{

public:

	//! Stats allocator type.
	typedef AllocatorT<Stats, Member::Alloc> Alloc;
	//! Stats handle type.
	typedef PointerT<Stats, Member::Handle> Handle;
	//! Stats bag type.
	typedef ContainerT<Stats, Member::Bag> Bag;

	explicit Stats(std::string  inID = "",
	               unsigned int inGeneration = 0,
	               unsigned int inPopSize = 0,
	               bool         inValid = false);
	//! Destructor.
	virtual ~Stats()
	{ }

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual const std::string& getName() const;
	virtual const std::string& getType() const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Adds a new item.
	 *  \param inTag Key of the item.
	 *  \param inValue Value of the item.
	 *  \throw Beagle::RunTimeException If an item with this key exists; use
	 *    modifyItem() to set or replace one.
	 */
	inline void addItem(std::string inTag, double inValue)
	{
		Beagle_StackTraceBeginM();
		ItemMap::const_iterator lIterObj = mItemMap.find(inTag);
		if(lIterObj != mItemMap.end()) {
			throw Beagle_RunTimeExceptionM("Could not add item to statistics as it already exist!");
		}
		mItemMap.insert(std::make_pair(inTag, inValue));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Removes every item; the measures and the header are kept.
	 */
	inline void clearItems()
	{
		Beagle_StackTraceBeginM();
		mItemMap.clear();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Removes an item.
	 *  \param inTag Key of the item.
	 *  \return Value of the removed item.
	 *  \throw Beagle::RunTimeException If there is no item with this key.
	 */
	inline double deleteItem(std::string inTag)
	{
		Beagle_StackTraceBeginM();
		ItemMap::iterator lIterObj = mItemMap.find(inTag);
		if(lIterObj == mItemMap.end()) {
			std::ostringstream lOSS;
			lOSS << "Item named '" << inTag << "' is not in the statistics!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		double lValue = lIterObj->second;
		mItemMap.erase(lIterObj);
		return lValue;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the value of an item.
	 *  \param inTag Key of the item.
	 *  \return Reference to the value, which can be modified in place.
	 *  \throw Beagle::RunTimeException If there is no item with this key.
	 */
	inline double& getItem(std::string inTag)
	{
		Beagle_StackTraceBeginM();
		ItemMap::iterator lIterObj = mItemMap.find(inTag);
		if(lIterObj == mItemMap.end()) {
			std::ostringstream lOSS;
			lOSS << "Item named '" << inTag << "' is not in the statistics!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		return lIterObj->second;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the value of an item.
	 *  \param inTag Key of the item.
	 *  \return Reference to the value.
	 *  \throw Beagle::RunTimeException If there is no item with this key.
	 */
	inline const double& getItem(std::string inTag) const
	{
		Beagle_StackTraceBeginM();
		ItemMap::const_iterator lIterObj = mItemMap.find(inTag);
		if(lIterObj == mItemMap.end()) {
			std::ostringstream lOSS;
			lOSS << "Item named '" << inTag << "' is not in the statistics!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		return lIterObj->second;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \return Identifier of the stats, such as `deme0` or `vivarium`.
	 */
	inline std::string getID() const
	{
		Beagle_StackTraceBeginM();
		return mID;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \return Generation at which the statistics were taken.
	 */
	inline unsigned int getGeneration() const
	{
		Beagle_StackTraceBeginM();
		return mGeneration;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \return Number of individuals over which the statistics were taken.
	 */
	inline unsigned int getPopSize() const
	{
		Beagle_StackTraceBeginM();
		return mPopSize;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether an item exists.
	 *  \param inTag Key of the item.
	 *  \return True if there is an item with this key.
	 */
	inline bool existItem(std::string inTag) const
	{
		Beagle_StackTraceBeginM();
		ItemMap::const_iterator lIterObj = mItemMap.find(inTag);
		return (lIterObj != mItemMap.end());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \return True if the stats describe the current population (see the class
	 *    description).
	 */
	inline bool isValid() const
	{
		Beagle_StackTraceBeginM();
		return mValid;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the value of an item, adding the item if it does not exist.
	 *  \param inTag Key of the item.
	 *  \param inValue New value.
	 */
	inline void modifyItem(std::string inTag, double inValue)
	{
		Beagle_StackTraceBeginM();
		mItemMap[inTag] = inValue;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Marks the stats as out of date (see the class description).
	 */
	inline void setInvalid()
	{
		Beagle_StackTraceBeginM();
		mValid = false;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Marks the stats as up to date (see the class description).
	 */
	inline void setValid()
	{
		Beagle_StackTraceBeginM();
		mValid = true;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the header of the stats.
	 *  \param inID Identifier, such as `deme0` or `vivarium`.
	 *  \param inGeneration Generation at which the statistics are taken.
	 *  \param inPopSize Number of individuals over which they are taken.
	 *  \param inValid Validity flag.
	 *
	 *  The measures and items are not changed.
	 */
	inline void setGenerationValues(std::string  inID,
	                                unsigned int inGeneration,
	                                unsigned int inPopSize,
	                                bool         inValid = true)
	{
		Beagle_StackTraceBeginM();
		mID = inID;
		mGeneration = inGeneration;
		mPopSize = inPopSize;
		mValid = inValid;
		Beagle_StackTraceEndM();
	}

protected:

	//! Map of the items, from key to value (unordered when a hash map is available).
#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP)
	typedef std::tr1::unordered_map<std::string, double, HashString> ItemMap;
#elif defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
	typedef std::unordered_map<std::string, double, HashString> ItemMap;
#else // No hash_map found
	typedef std::map<std::string, double, std::less<std::string>> ItemMap;
#endif

	ItemMap      mItemMap;     //!< Items, by key.
	std::string  mID;          //!< Identifier, such as `deme0` or `vivarium`.
	unsigned int mGeneration;  //!< Generation at which the statistics were taken.
	unsigned int mPopSize;     //!< Number of individuals over which the statistics were taken.
	bool         mValid;       //!< Whether the statistics describe the current population.
};

}

#endif // Beagle_Core_Stats_hpp
