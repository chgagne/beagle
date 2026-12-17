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
 *  \file   Beagle/EC/MuPlusLambdaOp.hpp
 *  \brief  Definition of the class MuPlusLambdaOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::MuPlusLambdaOp, the (Mu+Lambda) replacement strategy.
 */


#ifndef Beagle_EC_MuPlusLambdaOp_hpp
#define Beagle_EC_MuPlusLambdaOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MuPlusLambdaOp Beagle/EC/MuPlusLambdaOp.hpp "Beagle/EC/MuPlusLambdaOp.hpp"
 *  \brief (Mu+Lambda) replacement strategy: the next deme is the best of parents and offspring.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A replacement strategy (Beagle::ReplacementStrategyOp) builds a new deme
 *  with the breeder trees given as its children. MuPlusLambdaOp implements the
 *  plus selection of evolution strategies (Schwefel, 1981; Beyer and
 *  Schwefel, 2002): from a deme of \f$\mu\f$ parents it breeds \f$\lambda\f$
 *  offspring and keeps the \f$\mu\f$ best of the \f$\mu + \lambda\f$ parents
 *  and offspring. A parent survives as long as it stays among the \f$\mu\f$
 *  best, so the best individual of the deme never gets worse.
 *
 *  \par Algorithm
 *  With \f$\mu\f$ the current deme size and \e r the ratio
 *  (`ec.mulambda.ratio` by default), operate():
 *  -# puts the \f$\mu\f$ parents (the same individuals, not copies) in the
 *     pool;
 *  -# breeds \f$\lambda = \lceil r\,\mu \rceil\f$ offspring: for each one, it
 *     draws one of its breeder trees with a roulette on their breeding
 *     probabilities (Beagle::BreederOp::getBreedingProba()) and calls its
 *     breed() with the deme as breeding pool, so all offspring come from the
 *     unchanged parents;
 *  -# if any of the \f$\mu + \lambda\f$ individuals of the pool has an invalid
 *     fitness (no evaluation operator in the breeder tree), replaces the deme
 *     by the whole pool and stops: the deme then holds \f$\mu + \lambda\f$
 *     individuals, to be evaluated and cut back later (see the shrinking mode);
 *  -# otherwise replaces the deme by the \f$\mu\f$ best individuals of the
 *     pool, from the best to the worst.
 *
 *  \par Shrinking mode
 *  Without breeder tree (an empty element), operate() only keeps the best
 *  individuals of the deme, as many as its entry of `ec.pop.size`, which must
 *  be registered (else a Beagle::ValidationException is thrown). A
 *  configuration can thus enlarge the deme with Beagle::EC::OversizeOp,
 *  evaluate the new individuals, then cut the deme back with an empty
 *  MuPlusLambdaOp (see maxfctes-plus-non-breeder.conf in the maxfctes
 *  example).
 *
 *  \par Edge cases
 *  An empty deme is left as it is, with a warning in the log. The ratio must be
 *  at least 1, otherwise a Beagle::ValidationException is thrown.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.mulambda.ratio` | Float | 7.0 | Ratio \f$\lambda/\mu\f$; at least 1. The key is the name given to the constructor or by the XML attribute `ratio_name`. |
 *  The ratio key is shared with Beagle::EC::MuCommaLambdaOp.
 *
 *  \par XML
 *  The optional attribute `ratio_name` gives the register key of the ratio;
 *  the children are the breeder trees:
 *  \code{.xml}
 *  <MuPlusLambdaOp>
 *    <MaxFctESEvalOp>
 *      <SAES-MutationOp>
 *        <SelectRandomOp/>
 *      </SAES-MutationOp>
 *    </MaxFctESEvalOp>
 *  </MuPlusLambdaOp>
 *  \endcode
 *  write() always writes `ratio_name`.
 *
 *  \sa Beagle::EC::MuCommaLambdaOp, Beagle::ReplacementStrategyOp
 */
class MuPlusLambdaOp : public Beagle::ReplacementStrategyOp
{

public:

	//! MuPlusLambdaOp allocator type.
	typedef Beagle::AllocatorT<MuPlusLambdaOp, Beagle::ReplacementStrategyOp::Alloc>
		Alloc;
	//! MuPlusLambdaOp handle type.
	typedef Beagle::PointerT<MuPlusLambdaOp, Beagle::ReplacementStrategyOp::Handle>
		Handle;
	//! MuPlusLambdaOp bag type.
	typedef Beagle::ContainerT<MuPlusLambdaOp, Beagle::ReplacementStrategyOp::Bag>
		Bag;

	explicit MuPlusLambdaOp(std::string inLMRatioName = "ec.mulambda.ratio",
	                        std::string inName = "MuPlusLambdaOp");
	//! Destructor.
	virtual ~MuPlusLambdaOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Beagle::Float::Handle mLMRatio;         //!< Ratio Lambda/Mu, the value of the key #mLMRatioName.
	std::string           mLMRatioName;     //!< Register key of the ratio (`ec.mulambda.ratio` by default).
};

}

}

#endif // Beagle_EC_MuPlusLambdaOp_hpp
