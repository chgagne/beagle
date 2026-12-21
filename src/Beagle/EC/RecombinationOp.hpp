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
 *  \file   Beagle/EC/RecombinationOp.hpp
 *  \brief  Definition of the class RecombinationOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::RecombinationOp, the abstract base class of the operators
 *  that build one child from several parents.
 */

#ifndef Beagle_EC_RecombinationOp_hpp
#define Beagle_EC_RecombinationOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class RecombinationOp Beagle/EC/RecombinationOp.hpp "Beagle/EC/RecombinationOp.hpp"
 *  \brief Abstract base class of the operators that build one child from several
 *    parents.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  Where a crossover exchanges material between two individuals, a recombination
 *  operator combines \e n parents into a single new individual, as the
 *  intermediate and weighted recombinations of evolution strategies do
 *  (Beagle::ES::RecombinationOp, Beagle::SAES::RecombinationOp and their weighted
 *  variants). A subclass implements recombine(); RecombinationOp gathers the
 *  parents and handles the fitness and the history, as a breeder or as a standard
 *  operator.
 *
 *  \par Algorithm
 *  The number of parents is \f$n = \min(m, P)\f$, where \e m is the value of
 *  `ec.recomb.nbrind` and \e P the size of the pool (the breeding pool, or the
 *  deme); \f$m = 0\f$ means \f$n = P\f$.
 *  - **As a breeder** (breed()), with a child breeder: the child breeder is called
 *    \e n times, and the \e n individuals it returns (copies, for a selection
 *    operator) are the parents. Without a child breeder: the parents are \e n
 *    distinct individuals of the pool drawn at random (a random permutation of the
 *    indices, of which the first \e n are kept), or the whole pool when \f$n = P\f$;
 *    they are the pool's own individuals, not copies.
 *  - **As a standard operator** (operate()): for each slot \e i of the deme, with
 *    the recombination probability, a child is made from \e n distinct parents
 *    of the deme, drawn at random as above, or the whole deme when \f$n = P\f$.
 *    The children are kept aside and replace their
 *    slots only at the end, so that all the parents come from the deme as it was
 *    before the operator ran.
 *
 *  The child returned by recombine() gets an invalid fitness. With a History
 *  component it gets a trace, with the action "recombination", whose parents are
 *  the history identifiers of all the parents.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.recomb.prob` | Double | 0.5 | Probability that a slot of the deme is replaced by a recombined child (standard operator), or weight of this breeder (breeder); must not be negative. |
 *  | `ec.recomb.nbrind` | UInt | 0 | Number of parents of each child; 0 means the whole pool. |
 *  The two keys are names given to the constructor, or by the XML attributes
 *  `recombpb` and `nbrindrecomb`; the subclasses pass their own keys
 *  (`es.recomb.prob` and `es.recomb.nbind` for Beagle::ES::RecombinationOp, for
 *  example). The legacy keys `ec.rec.prob` and `ec.rec.nbrind` are read as
 *  `ec.recomb.prob` and `ec.recomb.nbrind` (Beagle::EC::Package).
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the register
 *  keys of the two parameters; write() always writes both. As a breeder it may
 *  hold one child breeder, or none, as in the maxfctes example, where the parents
 *  are drawn from the breeding pool and the child is then mutated:
 *  \code{.xml}
 *  <SAES-MutationOp>
 *    <SAES-RecombinationOp/>
 *  </SAES-MutationOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  readWithSystem() runs before registerParams(), so that the keys named by the
 *  attributes are the ones registered. operate() and breed() run in the calling
 *  thread, with the system's randomizer.
 *
 *  \sa Beagle::ES::RecombinationOp, Beagle::SAES::RecombinationOp,
 *      Beagle::EC::MutationOp, Beagle::BreederOp
 */
class RecombinationOp : public Beagle::BreederOp
{

public:

	//! RecombinationOp allocator type.
	typedef Beagle::AbstractAllocT<RecombinationOp, Beagle::BreederOp::Alloc> Alloc;
	//! RecombinationOp handle type.
	typedef Beagle::PointerT<RecombinationOp, Beagle::BreederOp::Handle> Handle;
	//! RecombinationOp bag type.
	typedef Beagle::ContainerT<RecombinationOp, Beagle::BreederOp::Bag> Bag;

	explicit RecombinationOp(std::string inRecombProbaName = "ec.recomb.prob",
	                         std::string inNumberRecombName = "ec.recomb.nbrind",
	                         std::string inName = "RecombinationOp");
	//! Destructor.
	virtual ~RecombinationOp()
	{ }

	/*!
	 *  \brief Builds one child from a set of parents.
	 *  \param inIndivPool Parents to recombine. They may be individuals of the deme
	 *    itself (see the class description) and must not be modified.
	 *  \param ioContext Evolutionary context.
	 *  \return The child, a new individual; the caller invalidates its fitness.
	 */
	virtual Beagle::Individual::Handle recombine(Beagle::Individual::Bag& inIndivPool, Beagle::Context& ioContext) = 0;

	virtual Beagle::Individual::Handle breed(Beagle::Individual::Bag&           inBreedingPool,
	                                         const Beagle::BreederNode::Handle& inChild,
	                                         Beagle::Context&                   ioContext) override;
	virtual double                     getBreedingProba(const Beagle::BreederNode::Handle& inChild) override;
	virtual void                       registerParams(Beagle::System& ioSystem) override;
	virtual void                       operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;
	virtual void                       readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem) override;
	virtual void                       writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const override;

protected:

	Beagle::Double::Handle mRecombProba;       //!< Single individual recombination probability.
	std::string            mRecombProbaName;   //!< Single individual recombination probability parameter name.
	Beagle::UInt::Handle   mNumberRecomb;      //!< Number of individuals recombined.
	std::string            mNumberRecombName;  //!< Number of individuals recombined parameter name.
};

}

}

#endif // Beagle_EC_RecombinationOp_hpp
