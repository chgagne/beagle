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
 *  \file   Beagle/EC/MuCommaLambdaOp.hpp
 *  \brief  Definition of the class MuCommaLambdaOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::MuCommaLambdaOp, the (Mu,Lambda) replacement strategy.
 */


#ifndef Beagle_EC_MuCommaLambdaOp_hpp
#define Beagle_EC_MuCommaLambdaOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MuCommaLambdaOp Beagle/EC/MuCommaLambdaOp.hpp "Beagle/EC/MuCommaLambdaOp.hpp"
 *  \brief (Mu,Lambda) replacement strategy: the next deme is the best of the offspring.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A replacement strategy (Beagle::ReplacementStrategyOp) builds a new deme
 *  with the breeder trees given as its children. MuCommaLambdaOp implements
 *  the comma selection of evolution strategies (Schwefel, 1981; Beyer and
 *  Schwefel, 2002): from a deme of \f$\mu\f$ parents it breeds
 *  \f$\lambda > \mu\f$ offspring and keeps the \f$\mu\f$ best of them, so
 *  that each parent lives one generation. Unlike the textbook strategy, it
 *  can keep elite parents: see the departure below.
 *
 *  \par Algorithm
 *  With \f$\mu\f$ the current deme size, \e r the ratio (`ec.mulambda.ratio`
 *  by default) and \e k = `ec.elite.keepsize`, operate():
 *  -# copies the \e k best parents into the offspring pool (with a
 *     Beagle::History component, each copy gets a new identifier and an
 *     `elitism` trace);
 *  -# breeds \f$\lambda = \lceil r\,\mu \rceil\f$ offspring: for each one, it
 *     draws one of its breeder trees with a roulette on their breeding
 *     probabilities (Beagle::BreederOp::getBreedingProba()) and calls its
 *     breed() with the deme as breeding pool, so all offspring come from the
 *     unchanged parents;
 *  -# if any of the \f$k + \lambda\f$ individuals of the pool has an invalid
 *     fitness (no evaluation operator in the breeder tree), replaces the deme
 *     by the whole pool and stops: the deme then holds \f$k + \lambda\f$
 *     individuals, to be evaluated and cut back later (see the shrinking mode);
 *  -# otherwise replaces the deme by the \f$\mu\f$ best individuals of the
 *     pool, from the best to the worst.
 *
 *  \par Departure from the reference
 *  With \e k > 0, the \e k best parents compete with the offspring for the
 *  \f$\mu\f$ places, so the best individual of a deme never gets worse: the
 *  strategy is elitist. The default \e k is 1, so the default behaviour is not
 *  a pure comma strategy; set `ec.elite.keepsize` to 0 for one. Since 4.0.0
 *  the default is 0 in a system with Beagle::SAES::Package, and
 *  Beagle::CMA::MuWCommaLambdaCMAFltVecOp registers its own default of 0. With
 *  \e k = \f$\mu\f$ it is the plus strategy of Beagle::EC::MuPlusLambdaOp.
 *
 *  \par Shrinking mode
 *  Without breeder tree (an empty element), operate() only keeps the best
 *  individuals of the deme, as many as its entry of `ec.pop.size`, which must
 *  be registered (else a Beagle::ValidationException is thrown). A
 *  configuration can thus breed with a first MuCommaLambdaOp, evaluate the
 *  offspring with a standard operator, then cut the deme back with a second,
 *  empty one (see maxfctes-comma-non-breeder.conf in the maxfctes example).
 *  This mode does not distinguish parents from offspring: the elite copies
 *  kept in the deme at step 3 compete like the others.
 *
 *  \par Edge cases
 *  An empty deme is left as it is, with a warning in the log. The ratio must be
 *  at least 1 and \e k at most the deme size, otherwise a
 *  Beagle::ValidationException is thrown. In a debug build, the pool must
 *  be larger than the deme, so \e r = 1 with \e k = 0 stops on an assertion.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.mulambda.ratio` | Float | 7.0 | Ratio \f$\lambda/\mu\f$; at least 1. The key is the name given to the constructor or by the XML attribute `ratio_name`. |
 *  | `ec.elite.keepsize` | UInt | 1 | Number of best parents copied into the offspring pool; at most the deme size. |
 *  `ec.elite.keepsize` is shared with Beagle::EC::GenerationalOp,
 *  Beagle::EC::SteadyStateOp and Beagle::CMA::MuWCommaLambdaCMAFltVecOp (the
 *  first operator to register it sets its default), and the ratio key with
 *  Beagle::EC::MuPlusLambdaOp.
 *
 *  \par XML
 *  The optional attribute `ratio_name` gives the register key of the ratio;
 *  the children are the breeder trees:
 *  \code{.xml}
 *  <MuCommaLambdaOp>
 *    <MaxFctESEvalOp>
 *      <SAES-MutationOp>
 *        <SelectRandomOp/>
 *      </SAES-MutationOp>
 *    </MaxFctESEvalOp>
 *  </MuCommaLambdaOp>
 *  \endcode
 *  write() always writes `ratio_name`.
 *
 *  \sa Beagle::EC::MuPlusLambdaOp, Beagle::ReplacementStrategyOp
 */
class MuCommaLambdaOp : public Beagle::ReplacementStrategyOp
{

public:

	//! MuCommaLambdaOp allocator type.
	typedef Beagle::AllocatorT<MuCommaLambdaOp, Beagle::ReplacementStrategyOp::Alloc>
		Alloc;
	//! MuCommaLambdaOp handle type.
	typedef Beagle::PointerT<MuCommaLambdaOp, Beagle::ReplacementStrategyOp::Handle>
		Handle;
	//! MuCommaLambdaOp bag type.
	typedef Beagle::ContainerT<MuCommaLambdaOp, Beagle::ReplacementStrategyOp::Bag>
		Bag;

	MuCommaLambdaOp(std::string inLMRatioName = "ec.mulambda.ratio",
	                std::string inName = "MuCommaLambdaOp");
	//! Destructor.
	virtual ~MuCommaLambdaOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Beagle::UInt::Handle  mElitismKeepSize;  //!< Number of best parents copied into the offspring pool (`ec.elite.keepsize`).
	Beagle::Float::Handle mLMRatio;          //!< Ratio Lambda/Mu, the value of the key #mLMRatioName.
	std::string           mLMRatioName;      //!< Register key of the ratio (`ec.mulambda.ratio` by default).
};

}

}

#endif // Beagle_EC_MuCommaLambdaOp_hpp
