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
 *  \file   Beagle/EC/OversizeOp.hpp
 *  \brief  Definition of the class OversizeOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::OversizeOp, the replacement strategy that adds bred
 *  individuals to a deme.
 */


#ifndef Beagle_EC_OversizeOp_hpp
#define Beagle_EC_OversizeOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{


/*!
 *  \class OversizeOp Beagle/EC/OversizeOp.hpp "Beagle/EC/OversizeOp.hpp"
 *  \brief Replacement strategy that enlarges the deme with bred individuals.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  Unlike the other replacement strategies (Beagle::ReplacementStrategyOp), it
 *  replaces nothing: it breeds \f$\lambda\f$ new individuals from the deme and
 *  appends them, so that the deme grows from \e N to \f$N + \lambda\f$. An
 *  operator placed after it brings the deme back to its size, which gives the
 *  \f$(\mu + \lambda)\f$ and \f$(\mu, \lambda)\f$ patterns without breeders
 *  inside the replacement operator: for example, in maxfctes-plus-non-breeder.conf,
 *  OversizeOp breeds, the evaluation operator evaluates the whole deme and
 *  Beagle::EC::MuPlusLambdaOp keeps the best `ec.pop.size` individuals; in
 *  symbreg-hillclimbing.conf, the bootstrap set enlarges a deme of one random
 *  individual to 100 and Beagle::EC::DecimateOp reduces it again.
 *
 *  \par Algorithm
 *  With \e r = the oversize ratio and \e N the current deme size:
 *  - \f$r \geq 1\f$: \f$\lambda = \lceil (r - 1) N \rceil\f$, so the deme holds
 *    about \f$rN\f$ individuals afterwards (\f$r = 7\f$ turns 15 individuals into
 *    105);
 *  - \f$r = -1\f$: \f$\lambda\f$ is the difference between the deme's size in
 *    `ec.pop.size` and its current size, so the deme grows back to its configured
 *    size. A configured size smaller than the current one throws
 *    Beagle::RunTimeException (use Beagle::EC::DecimateOp to shrink a deme).
 *
 *  Each of the \f$\lambda\f$ individuals is bred by a child breeder drawn with the
 *  probabilities of the replacement strategy
 *  (Beagle::ReplacementStrategyOp::buildRoulette()), from the deme as it was before the operator ran; they are appended only after
 *  all have been bred. They are not evaluated unless the breeder tree contains an
 *  evaluation operator.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.oversize.ratio` | Float | 7.0 | Oversize ratio \e r; must be at least 1, or exactly -1 (checked at each call). |
 *  The key is the name given to the constructor, or by the XML attribute
 *  `ratio_name`. With \e r = -1, `ec.pop.size` (registered by the evolver) is read.
 *
 *  \par XML
 *  The element holds the breeder trees, as any replacement strategy, and an
 *  optional attribute `ratio_name`, the register key of the ratio; write()
 *  always writes it. From symbreg-hillclimbing.conf:
 *  \code{.xml}
 *  <OversizeOp>
 *    <GP-InitHalfOp/>
 *  </OversizeOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  readWithSystem() runs before registerParams(), so the key named by
 *  `ratio_name` is the one registered. operate() runs in the evolver's thread;
 *  in an OpenMP build it may breed the offspring in parallel (Beagle::ReplacementStrategyOp::breedOffspring()).
 *
 *  \sa Beagle::ReplacementStrategyOp, Beagle::EC::DecimateOp,
 *      Beagle::EC::MuPlusLambdaOp, Beagle::EC::MuCommaLambdaOp
 */
class OversizeOp : public Beagle::ReplacementStrategyOp
{

public:

	//! OversizeOp allocator type.
	typedef Beagle::AllocatorT<OversizeOp, Beagle::ReplacementStrategyOp::Alloc> Alloc;
	//! OversizeOp handle type.
	typedef Beagle::PointerT<OversizeOp, Beagle::ReplacementStrategyOp::Handle> Handle;
	//! OversizeOp bag type.
	typedef Beagle::ContainerT<OversizeOp, Beagle::ReplacementStrategyOp::Bag> Bag;

	OversizeOp(std::string inOversizeRatioName = "ec.oversize.ratio",
	           std::string inName = "OversizeOp");
	//! Destructor.
	virtual ~OversizeOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Beagle::Float::Handle mOversizeRatio;        //!< Oversize ratio \e r.
	std::string           mOversizeRatioName;    //!< Register key of the oversize ratio.
};

}

}


#endif // Beagle_EC_OversizeOp_hpp
