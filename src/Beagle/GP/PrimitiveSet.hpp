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
 *  \file   Beagle/GP/PrimitiveSet.hpp
 *  \brief  Definition of the type GP::PrimitiveSet.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::PrimitiveSet, the primitives a GP tree may use, with their
 *  selection biases.
 */

#ifndef Beagle_GP_PrimitiveSet_hpp
#define Beagle_GP_PrimitiveSet_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/RouletteT.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveMap.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \class PrimitiveSet Beagle/GP/PrimitiveSet.hpp "Beagle/GP/PrimitiveSet.hpp"
 *  \brief The primitives a GP tree may use, each with a selection bias, and the
 *    random draw of one of them.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup GPSys
 *
 *  A primitive set is a bag of primitives (Beagle::GP::Primitive::Bag), in insertion
 *  order, with a bias per primitive and an index by name. Each tree of an
 *  individual names its set by an index in the Beagle::GP::PrimitiveSuperSet; the
 *  main tree and each ADF usually have their own. The initialization and mutation
 *  operators draw the primitives of new nodes from the tree's set with select() or,
 *  with strong typing, selectWithType(); reading a tree finds its primitives with
 *  getPrimitiveByName().
 *
 *  A set is built in code, with insert(), and handed to Beagle::GP::PackageBase or to a
 *  super set; or it is read from the configuration file, where it names primitives
 *  known to the super set (see readWithContext()).
 *
 *  \par Algorithm: drawing a primitive
 *  select() is asked for a number of arguments \e n: an exact arity, or
 *  Beagle::GP::Primitive::eBranch or Beagle::GP::Primitive::eAny. Each primitive \e i
 *  of the set gets the weight \f$w_i(n) \cdot b_i\f$, where \f$w_i(n)\f$ is
 *  Beagle::GP::Primitive::getSelectionWeight() (by default 1 if the primitive's arity
 *  matches the request, 0 otherwise) and \f$b_i\f$ is its bias. A roulette wheel
 *  over the primitives of non-zero weight then draws primitive \e i with
 *  probability
 *  \f[ P(i \mid n) = \frac{w_i(n)\, b_i}{\sum_j w_j(n)\, b_j}. \f]
 *  For a set holding `ADD` (2 arguments, bias 1), `X` (terminal, bias 1) and an
 *  ephemeral `E` (terminal, bias 2):
 *  | Request | Candidates and weights | Probabilities |
 *  |---|---|---|
 *  | 0 (eTerminal) | X: 1, E: 2 | X 1/3, E 2/3 |
 *  | eBranch | ADD: 1 | ADD 1 |
 *  | eAny | ADD: 1, X: 1, E: 2 | 1/4, 1/4, 1/2 |
 *  | 3 | none | NULL handle |
 *
 *  \par
 *  The roulette of each request is kept in a map keyed by the number of arguments.
 *  It is built at the first request; if every primitive of the set says its
 *  weight is stable for that request
 *  (Beagle::GP::Primitive::isSelectionWeightStable()), the roulette is kept and
 *  reordered by decreasing weight to shorten the draws; otherwise it is rebuilt at
 *  every request, since the weights of generic arguments and invokers depend on the
 *  tree being built. insert() and readWithContext() clear the roulettes, so the
 *  next draw rebuilds them over the new primitives.
 *
 *  \par
 *  A stable roulette is also published: copied, unchanged, to a second map that
 *  select() reads without the critical section (see Threading). Publishing happens
 *  only outside parallel regions: at the draw that builds or finds the roulette
 *  when that draw runs outside a parallel region, and in setNumberOfThreads(),
 *  which publishes every stable roulette built so far. A published roulette is the
 *  one select() would have used anyway, and the calling thread still draws once
 *  from its own randomizer, so the draws are the same as with the locked path.
 *  insert() and readWithContext() clear the published roulettes with the others.
 *  selectWithType() keeps no roulette: it builds one at each call, over the
 *  primitives whose return type matches.
 *
 *  \par XML
 *  A set is written with its primitives' names and biases, in insertion order:
 *  \code{.xml}
 *  <GP-PrimitiveSet>
 *    <GP-Primitive name="ADD" bias="1"/>
 *    <GP-Primitive name="X" bias="1"/>
 *  </GP-PrimitiveSet>
 *  \endcode
 *  `bias` is optional on reading (default 1). The root type and the aliases are
 *  not written: they are set in code.
 *
 *  \par Strongly typed GP
 *  With RTTI, the set can hold a root type, the type the trees using it must
 *  return (constructor or setRootType()); NULL means any type. A tree's
 *  Beagle::GP::Tree::getRootType() returns it unless the tree has its own.
 *
 *  \par Threading
 *  select() may be called from several OpenMP threads (mutation and crossover run
 *  in parallel), and draws with the calling thread's randomizer. A published
 *  roulette is read without any lock: the published map is written only outside
 *  parallel regions, and the implicit flush at the start of a parallel region
 *  makes it visible to the team. Any other request (a roulette not yet published,
 *  or weights that are not stable) builds and reads the shared roulettes inside a
 *  named critical section, as in 4.0.0. selectWithType() uses only local data.
 *  insert(), readWithContext() and setNumberOfThreads() must be called outside
 *  parallel regions. A set must not be shared by Systems that run at the same
 *  time in different threads (each System has its own super set).
 *
 *  \sa Beagle::GP::PrimitiveSuperSet, Beagle::GP::Primitive, Beagle::RouletteT
 */
class PrimitiveSet : public Primitive::Bag
{

public:

	//! GP::PrimitiveSet allocator type.
	typedef AllocatorT<PrimitiveSet, Primitive::Bag::Alloc>
		Alloc;
	//! GP::PrimitiveSet handle type.
	typedef PointerT<PrimitiveSet, Primitive::Bag::Handle>
		Handle;
	//! GP::PrimitiveSet mixed bag type.
	typedef ContainerT<PrimitiveSet, Primitive::Bag::Bag>
		Bag;

#ifdef BEAGLE_HAVE_RTTI
	explicit PrimitiveSet(const std::type_info* inRootType = NULL);
#else  // BEAGLE_HAVE_RTTI
	//! Constructs an empty primitive set (builds without RTTI).
	PrimitiveSet()
	{ }
#endif // BEAGLE_HAVE_RTTI

	//! Destructor.
	virtual ~PrimitiveSet()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getRootType() const;
#endif // BEAGLE_HAVE_RTTI

	virtual void              registerParams(System& ioSystem);
	virtual void              setNumberOfThreads(unsigned int inCount);
	virtual void              insert(Primitive::Handle inPrimitive, double inBias = 1.0);
	virtual Primitive::Handle select(unsigned int inNumberArguments, GP::Context& ioContext);

#ifdef BEAGLE_HAVE_RTTI
	virtual Primitive::Handle selectWithType(unsigned int          inNumberArguments,
	                                         const std::type_info* inDesiredType,
	                                         GP::Context&          ioContext);
#endif // BEAGLE_HAVE_RTTI

	virtual void readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Declares \p inLegacyName as another name of the primitive named \p inName.
	 *  \param inLegacyName Name used by files written before a primitive was renamed.
	 *  \param inName Current name of the primitive.
	 *
	 *  The alias is consulted only when no primitive has the name looked up, by
	 *  getPrimitiveByName() and readWithContext(), so that milestones written with the
	 *  old name still load. Files are always written with the current name. The
	 *  spambase example declares `0` and `1` as the old names of `FALSE` and `TRUE`.
	 *  The aliases are kept when the super set replaces the set by one read from a
	 *  file (Beagle::GP::PrimitiveSuperSet::readWithSystem()).
	 */
	inline void addAlias(const std::string& inLegacyName, const std::string& inName)
	{
		Beagle_StackTraceBeginM();
		mAliases[inLegacyName] = inName;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the aliases of the set.
	 *  \return The aliases declared with addAlias(), legacy name -> current name.
	 */
	inline const std::map<std::string, std::string>& getAliases() const
	{
		return mAliases;
	}

	/*!
	 *  \brief Returns the primitive of a name.
	 *  \param inName Name of the primitive, or an alias declared with addAlias().
	 *  \return Handle to the primitive of the set (the shared instance, not a reference
	 *    from Beagle::GP::Primitive::giveReference()), or a NULL handle if no primitive of
	 *    the set has this name or alias.
	 */
	inline GP::Primitive::Handle getPrimitiveByName(std::string inName) const
	{
		Beagle_StackTraceBeginM();
		GP::PrimitiveMap::const_iterator lMapIter = mNames.find(inName);
		if(lMapIter == mNames.end()) {
			std::map<std::string, std::string>::const_iterator lAlias = mAliases.find(inName);
			if(lAlias == mAliases.end()) return GP::Primitive::Handle(NULL);
			lMapIter = mNames.find(lAlias->second);
		}
		if(lMapIter == mNames.end()) return GP::Primitive::Handle(NULL);
		GP::Primitive::Handle lPrimitive = castHandleT<GP::Primitive>(lMapIter->second);
		return lPrimitive;
		Beagle_StackTraceEndM();
	}

#ifdef BEAGLE_HAVE_RTTI
	/*!
	 *  \brief Sets the root type of the trees using the set (strongly typed GP).
	 *  \param inRootType Type the root of these trees must return; NULL for any type.
	 */
	inline void setRootType(const std::type_info* inRootType)
	{
		Beagle_StackTraceBeginM();
		mRootType = inRootType;
		Beagle_StackTraceEndM();
	}
#endif // BEAGLE_HAVE_RTTI

protected:

	//! Roulette of one request: (all weights stable, roulette of primitive indices).
	typedef std::pair<bool, RouletteT<unsigned int>> RoulettePair;
	//! Roulettes by number of arguments requested.
	typedef std::map<unsigned int, RoulettePair, std::less<unsigned int>>
		RouletteMap;
	//! Published roulettes: copies of the stable roulettes of mRoulettes, by number of arguments requested.
	typedef std::map<unsigned int, RouletteT<unsigned int>, std::less<unsigned int>>
		StableRouletteMap;

	std::vector<double>                mSelectionBiases;  //!< Bias of each primitive, same order as the bag.
	GP::PrimitiveMap                   mNames;            //!< Primitives of the set by name.
	RouletteMap                        mRoulettes;        //!< Roulettes built by select(), by number of arguments requested.
	StableRouletteMap                  mStableRoulettes;  //!< Published stable roulettes, read by select() without the critical section; written only outside parallel regions.
	std::map<std::string, std::string> mAliases; //!< Legacy name -> current name (addAlias()).


#ifdef BEAGLE_HAVE_RTTI
	const std::type_info* mRootType;       //!< Root type of the trees using the set; NULL for any. Used only with STGP.
#endif // BEAGLE_HAVE_RTTI

	void invalidateRoulettes();

private:

	void publishStableRoulettes();
};

}
}

#endif // Beagle_GP_PrimitiveSet_hpp
