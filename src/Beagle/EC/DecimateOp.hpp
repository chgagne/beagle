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
 *  \file   Beagle/EC/DecimateOp.hpp
 *  \brief  Definition of the class DecimateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::DecimateOp, which shrinks a deme to its best individuals.
 */

#ifndef Beagle_EC_DecimateOp_hpp
#define Beagle_EC_DecimateOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{


/*!
 *  \class DecimateOp Beagle/EC/DecimateOp.hpp "Beagle/EC/DecimateOp.hpp"
 *  \brief Deme operator that keeps only the best individuals of a deme.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  DecimateOp is the counterpart of Beagle::EC::OversizeOp: one enlarges a deme
 *  with new individuals, the other cuts it back to its best ones. Together they
 *  make a (\f$\mu + \lambda\f$)-style truncation in a sequence of deme
 *  operators, or a large random start, as in the hill-climbing configurations
 *  of the symbreg and spambase examples, whose bootstrap set makes 100 random
 *  individuals (`ec.pop.size` 1, then 99 more from Beagle::EC::OversizeOp with
 *  `ec.oversize.ratio` 100, which makes the deme 100 times larger), evaluates
 *  them and keeps the best one:
 *  \code{.xml}
 *  <GP-InitHalfOp/>
 *  <OversizeOp><GP-InitHalfOp/></OversizeOp>
 *  <SymbRegEvalOp/>
 *  <DecimateOp/>
 *  \endcode
 *
 *  \par Algorithm
 *  Let \e n be the deme size, \e r the ratio (`ec.decimation.ratio`) and \e P the
 *  deme's entry in `ec.pop.size`. The number of individuals kept is
 *  - \e P if \e r = -1 (the default);
 *  - otherwise \f$\mu = \lceil r \, n \rceil\f$, replaced by \e P when it
 *    is within one of it (\f$|P - \mu| \le 1\f$), to absorb rounding.
 *
 *  \par
 *  If that number exceeds \e n, the deme is left as it is and a warning is
 *  logged at the basic level; nothing is thrown. Otherwise the deme is replaced by
 *  its \f$\mu\f$ best individuals (Beagle::Individual::isLess(), so by fitness,
 *  which must be valid), in order from best to worst. The individuals are kept,
 *  not copied. Ties are broken by the heap order, not by position. The deme's
 *  statistics are not invalidated.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.decimation.ratio` | Float | -1 | Fraction of the deme to keep, from 0 to 1 (checked); -1 means "down to `ec.pop.size`". |
 *  | `ec.pop.size` | UIntArray | 100 | Size of each deme, used as the target \e P; must have an entry for the deme (checked). |
 *  The ratio's key is the constructor argument `inDecimationRatioName`. A
 *  negative ratio other than -1 stops with a Beagle::ValidationException.
 *
 *  \par XML
 *  The element has the operator's name and no attribute: `<DecimateOp/>`.
 *
 *  \sa Beagle::EC::OversizeOp, Beagle::EC::MuPlusLambdaOp
 */
class DecimateOp : public Beagle::Operator
{

public:

	//! DecimateOp allocator type.
	typedef Beagle::AllocatorT<DecimateOp, Beagle::Operator::Alloc>
		Alloc;
	//! DecimateOp handle type.
	typedef Beagle::PointerT<DecimateOp, Beagle::Operator::Handle>
		Handle;
	//! DecimateOp bag type.
	typedef Beagle::ContainerT<DecimateOp, Beagle::Operator::Bag>
		Bag;

	explicit DecimateOp(std::string inDecimationRatioName = "ec.decimation.ratio",
	                    std::string inName = "DecimateOp");
	//! Destructor.
	virtual ~DecimateOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

protected:

	Beagle::UIntArray::Handle mPopSize;              //!< Size of each deme (`ec.pop.size`).
	Beagle::Float::Handle     mDecimationRatio;      //!< Fraction of the deme to keep, or -1 (`ec.decimation.ratio`).
	std::string               mDecimationRatioName;  //!< Register key of the decimation ratio.
};

}

}

#endif // Beagle_EC_DecimateOp_hpp
