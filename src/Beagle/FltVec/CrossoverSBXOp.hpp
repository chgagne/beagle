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
 *  \file   Beagle/FltVec/CrossoverSBXOp.hpp
 *  \brief  Definition of the class FltVec::CrossoverSBXOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::FltVec::CrossoverSBXOp, the simulated binary crossover of float
 *  vectors.
 */

#ifndef Beagle_FltVec_CrossoverSBXOp_hpp
#define Beagle_FltVec_CrossoverSBXOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class CrossoverSBXOp Beagle/FltVec/CrossoverSBXOp.hpp "Beagle/FltVec/CrossoverSBXOp.hpp"
 *  \brief Simulated binary crossover (SBX): children spread symmetrically around the parents' midpoint.
 *  \ingroup FltVecF
 *  \ingroup Op
 *
 *  SBX (Deb and Agrawal, 1995) mimics, on real numbers, the effect of a one-point
 *  crossover on binary-coded values: children are usually close to their
 *  parents, sometimes farther, with a spread controlled by the distribution
 *  index \f$\nu\f$. Beagle::FltVec::Package makes it the default `CrossoverOp`
 *  concept; the configuration `maxfctfloat-sbx.conf` uses it. Pairing, the
 *  mating probability, fitness invalidation and History come from
 *  Beagle::EC::CrossoverOp; it works as a deme operator or as a breeder with two
 *  parents; this class implements mate().
 *
 *  \par Algorithm
 *  For each pair of vectors of the two individuals (as many pairs as the shorter
 *  genotype count) and each position \e i of the shorter vector, with parent
 *  values \f$x_1\f$ and \f$x_2\f$:
 *  -# draw \f$u_i\f$ uniformly in [0, 1) and compute the spread factor
 *     \f[ \beta_i = \begin{cases} (2u_i)^{1/(\nu+1)} & \text{if } u_i \le 0.5, \\
 *        \left(\dfrac{1}{2(1-u_i)}\right)^{1/(\nu+1)} & \text{otherwise;} \end{cases} \f]
 *  -# set the children's values to
 *     \f[ y_1 = \tfrac{1}{2}\big((1+\beta_i)\,x_1 + (1-\beta_i)\,x_2\big), \qquad
 *         y_2 = \tfrac{1}{2}\big((1-\beta_i)\,x_1 + (1+\beta_i)\,x_2\big); \f]
 *  -# clamp each to [`fltvec.float.minvalue`, `fltvec.float.maxvalue`].
 *
 *  \par
 *  The children keep the parents' midpoint, \f$y_1 + y_2 = x_1 + x_2\f$, and
 *  their distance is \f$\beta_i\f$ times the parents' distance: \f$\beta < 1\f$
 *  (half of the draws) contracts, \f$\beta > 1\f$ expands. The density of
 *  \f$\beta\f$ is \f$\tfrac12(\nu+1)\beta^{\nu}\f$ on [0, 1] and
 *  \f$\tfrac12(\nu+1)\beta^{-(\nu+2)}\f$ above 1, so a large \f$\nu\f$ keeps the
 *  children near their parents. For example, with \f$\nu = 2\f$, \f$x_1 = 1\f$,
 *  \f$x_2 = 3\f$ and \f$u = 0.0625\f$: \f$\beta = 0.125^{1/3} = 0.5\f$, and
 *  the children are 1.5 and 2.5.
 *
 *  \par
 *  Departures from Deb and Agrawal: every position is crossed (no per-variable
 *  probability), the child that receives \f$(1+\beta)\,x_1\f$ is always the
 *  first, and the bounds are applied by clamping, not by the bounded variant of
 *  SBX; `fltvec.float.inc` is not applied. \f$\nu\f$ is not checked: it must be
 *  greater than -1. mate() returns true whenever both individuals have at least
 *  one genotype.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.cxsbx.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  | `fltvec.cxsbx.nu` | Double | 2.0 | Distribution index \f$\nu\f$. |
 *  | `fltvec.float.maxvalue` | DoubleArray | `DBL_MAX` | Upper bound of each position (see \ref FltVecF for per-position arrays). |
 *  | `fltvec.float.minvalue` | DoubleArray | `-DBL_MAX` | Lower bound of each position. |
 *  The mating probability key is the constructor's first argument; the XML
 *  attribute `matingpb` replaces it.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-CrossoverSBXOp>
 *    <SelectTournamentOp/>
 *    <SelectTournamentOp/>
 *  </FltVec-CrossoverSBXOp>
 *  \endcode
 *
 *  \par References
 *  Deb, K. and Agrawal, R. B. (1995). Simulated binary crossover for continuous
 *  search space. Complex Systems, 9(2), 115-148. Deb, K. and Beyer, H.-G. (2001).
 *  Self-adaptive genetic algorithms with simulated binary crossover. Evolutionary
 *  Computation, 9(2), 197-221.
 *
 *  \sa Beagle::FltVec::CrossoverBlendOp, Beagle::EC::CrossoverOp
 */
class CrossoverSBXOp : public EC::CrossoverOp
{

public:

	//! FltVec::CrossoverSBXOp allocator type.
	typedef AllocatorT<CrossoverSBXOp, EC::CrossoverOp::Alloc>
		Alloc;
	//! FltVec::CrossoverSBXOp handle type.
	typedef PointerT<CrossoverSBXOp, EC::CrossoverOp::Handle>
		Handle;
	//! FltVec::CrossoverSBXOp bag type.
	typedef ContainerT<CrossoverSBXOp, EC::CrossoverOp::Bag>
		Bag;

	explicit CrossoverSBXOp(std::string inMatingPbName = "fltvec.cxsbx.prob",
	                        std::string inName = "FltVec-CrossoverSBXOp");
	//! Destructor.
	virtual ~CrossoverSBXOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);

protected:

	DoubleArray::Handle mMaxValue;  //!< Upper bounds, `fltvec.float.maxvalue`.
	DoubleArray::Handle mMinValue;  //!< Lower bounds, `fltvec.float.minvalue`.
	Double::Handle      mNu;             //!< Distribution index \f$\nu\f$, `fltvec.cxsbx.nu`.
};

}
}

#endif // Beagle_FltVec_CrossoverSBXOp_hpp
