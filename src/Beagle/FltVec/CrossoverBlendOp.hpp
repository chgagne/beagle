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
 *  \file   Beagle/FltVec/CrossoverBlendOp.hpp
 *  \brief  Definition of the class FltVec::CrossoverBlendOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::FltVec::CrossoverBlendOp, the BLX-alpha crossover of float vectors.
 */

#ifndef Beagle_FltVec_CrossoverBlendOp_hpp
#define Beagle_FltVec_CrossoverBlendOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec/FloatVector.hpp"


namespace Beagle
{

namespace FltVec
{


/*!
 *  \class CrossoverBlendOp Beagle/FltVec/CrossoverBlendOp.hpp "Beagle/FltVec/CrossoverBlendOp.hpp"
 *  \brief Blend crossover (BLX-\f$\alpha\f$): each child value is drawn on the segment between the parents' values, extended by \f$\alpha\f$ on each side.
 *  \ingroup FltVecF
 *  \ingroup Op
 *
 *  A real-valued crossover in the sense of Eshelman and Schaffer (1993): instead of
 *  exchanging values, it creates new ones between and around those of the
 *  parents, so that the spread of the children follows the spread of the
 *  population. It is used in the maxfctfloat configurations. Pairing, the mating
 *  probability, fitness invalidation and History come from
 *  Beagle::EC::CrossoverOp; it works as a deme operator or as a breeder with two
 *  parents; this class implements mate().
 *
 *  \par Algorithm
 *  For each pair of vectors of the two individuals (as many pairs as the shorter
 *  genotype count) and each position \e i of the shorter vector, with parent
 *  values \f$x_1\f$ and \f$x_2\f$:
 *  -# draw \f$u_i\f$ uniformly in [0, 1) and set
 *     \f$\gamma_i = (1 + 2\alpha)\,u_i - \alpha\f$, uniform in
 *     \f$[-\alpha, 1 + \alpha)\f$;
 *  -# set the children's values to
 *     \f[ y_1 = (1 - \gamma_i)\,x_1 + \gamma_i\,x_2, \qquad
 *         y_2 = \gamma_i\,x_1 + (1 - \gamma_i)\,x_2; \f]
 *  -# clamp each to [`fltvec.float.minvalue`, `fltvec.float.maxvalue`] and round
 *     it to the `fltvec.float.inc` grid (see \ref FltVecF).
 *
 *  \par
 *  Before the bounds are applied, \f$y_1\f$ is uniform on
 *  \f$[\min(x_1,x_2) - \alpha I, \max(x_1,x_2) + \alpha I]\f$, with
 *  \f$I = |x_1 - x_2|\f$, and \f$y_2 = x_1 + x_2 - y_1\f$ is its mirror image
 *  about the parents' midpoint. For example, with \f$x_1 = 1\f$,
 *  \f$x_2 = 3\f$ and \f$\alpha = 0.5\f$, the children fall in [0, 4], and a
 *  draw \f$\gamma = 0.25\f$ gives \f$y_1 = 1.5\f$ and \f$y_2 = 2.5\f$. With
 *  \f$\alpha = 0\f$ the children stay between the parents; equal parent values
 *  give equal children. The departure from the original BLX-\f$\alpha\f$, which
 *  draws each child independently, is that the second child mirrors the first.
 *  One draw is made per position, and mate() returns true whenever both
 *  individuals have at least one genotype.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.cxblend.prob` | Double | 0.3 | Mating probability: per individual as a deme operator, branch weight in a breeder tree (see Beagle::EC::CrossoverOp). |
 *  | `fltvec.cxblend.alpha` | Double | 0.5 | Extension \f$\alpha\f$ of the parents' interval, on each side, as a fraction of its length. |
 *  | `fltvec.float.maxvalue` | DoubleArray | `DBL_MAX` | Upper bound of each position (see \ref FltVecF for per-position arrays). |
 *  | `fltvec.float.minvalue` | DoubleArray | `-DBL_MAX` | Lower bound of each position. |
 *  | `fltvec.float.inc` | DoubleArray | 0.0 | Grid step of each position; 0 for none. |
 *  The mating probability key is the constructor's first argument; the XML
 *  attribute `matingpb` replaces it. The bound and increment keys are shared
 *  with Beagle::FltVec::MutationGaussianOp and Beagle::FltVec::CrossoverSBXOp.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-CrossoverBlendOp>
 *    <SelectTournamentOp/>
 *    <SelectTournamentOp/>
 *  </FltVec-CrossoverBlendOp>
 *  \endcode
 *
 *  \sa Beagle::FltVec::CrossoverSBXOp, Beagle::EC::CrossoverOp
 */
class CrossoverBlendOp : public EC::CrossoverOp
{

public:

	//! FltVec::CrossoverBlendOp allocator type.
	typedef AllocatorT<CrossoverBlendOp, EC::CrossoverOp::Alloc>
		Alloc;
	//! FltVec::CrossoverBlendOp handle type.
	typedef PointerT<CrossoverBlendOp, EC::CrossoverOp::Handle>
		Handle;
	//! FltVec::CrossoverBlendOp bag type.
	typedef ContainerT<CrossoverBlendOp, EC::CrossoverOp::Bag>
		Bag;

	explicit CrossoverBlendOp(std::string inMatingPbName = "fltvec.cxblend.prob",
	                          std::string inName = "FltVec-CrossoverBlendOp");
	//! Destructor.
	virtual ~CrossoverBlendOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);

protected:

	DoubleArray::Handle mMaxValue;  //!< Upper bounds, `fltvec.float.maxvalue`.
	DoubleArray::Handle mMinValue;  //!< Lower bounds, `fltvec.float.minvalue`.
	DoubleArray::Handle mIncValue;  //!< Grid steps, `fltvec.float.inc`.
	Double::Handle      mAlpha;     //!< Extension \f$\alpha\f$, `fltvec.cxblend.alpha`.
};

}
}


#endif // Beagle_FltVec_CrossoverBlendOp_hpp
