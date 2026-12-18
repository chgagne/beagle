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
 *  \file   Beagle/FltVec/MutationGaussianOp.hpp
 *  \brief  Definition of the class FltVec::MutationGaussianOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::FltVec::MutationGaussianOp, the Gaussian mutation of float vectors.
 */

#ifndef Beagle_FltVec_MutationGaussianOp_hpp
#define Beagle_FltVec_MutationGaussianOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class MutationGaussianOp Beagle/FltVec/MutationGaussianOp.hpp "Beagle/FltVec/MutationGaussianOp.hpp"
 *  \brief Gaussian mutation: adds normal noise to some values of a float vector.
 *  \ingroup FltVecF
 *  \ingroup Op
 *
 *  The default `MutationOp` concept of Beagle::FltVec::Package. Like every
 *  Beagle::EC::MutationOp, it works as a deme operator (each individual of the
 *  deme is mutated with probability `fltvec.mutgauss.indpb`) or as a breeder
 *  (the individual produced by its child is always mutated, and
 *  `fltvec.mutgauss.indpb` is the weight of this branch of the breeder tree).
 *  The base class invalidates the fitness of a mutated individual and traces it
 *  in the History; this class implements mutate().
 *
 *  \par Algorithm
 *  For every float vector of the individual and every position \e j:
 *  -# draw \e u uniformly in [0, 1); if \f$u \le p\f$, with \e p =
 *     `fltvec.mutgauss.floatpb`, the value is mutated, otherwise it is left as is
 *     and the next position follows;
 *  -# add a draw of \f$\mathcal{N}(\mu_j, \sigma_j^2)\f$, with \f$\mu_j\f$ and
 *     \f$\sigma_j\f$ the elements of `fltvec.mutgauss.mu` and
 *     `fltvec.mutgauss.sigma` for that position;
 *  -# clamp the value to [`fltvec.float.minvalue`, `fltvec.float.maxvalue`] and
 *     round it to the `fltvec.float.inc` grid (see \ref FltVecF).
 *
 *  \par
 *  On average \e p times the vector size values are mutated. A nonzero mean
 *  \f$\mu\f$ gives the mutation a drift. mutate() returns true if at least one
 *  value was mutated, even if clamping or rounding brought it back to where it
 *  was. The deviation is fixed: for self-adaptive or adapted step sizes, see the
 *  ES, SAES and CMA libraries.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.mutgauss.indpb` | Double | 1.0 | Mutation probability: per individual as a deme operator, branch weight in a breeder tree. |
 *  | `fltvec.mutgauss.floatpb` | Float | 0.1 | Probability \e p of mutating each value. |
 *  | `fltvec.mutgauss.mu` | DoubleArray | 0.0 | Mean \f$\mu\f$ of the noise, per position (see \ref FltVecF). |
 *  | `fltvec.mutgauss.sigma` | DoubleArray | 0.1 | Standard deviation \f$\sigma\f$ of the noise, per position; must not be negative (Beagle::ValidationException, in every build since 4.0). |
 *  | `fltvec.float.maxvalue` | DoubleArray | `DBL_MAX` | Upper bound of each position. |
 *  | `fltvec.float.minvalue` | DoubleArray | `-DBL_MAX` | Lower bound of each position. |
 *  | `fltvec.float.inc` | DoubleArray | 0.0 | Grid step of each position; 0 for none. |
 *  The first four keys are constructor arguments, and the XML attributes
 *  `mutationpb`, `mutfloatpb`, `mutgaussmu` and `mutgausssigma` replace them.
 *  The bound and increment keys are fixed and shared with the crossovers. The
 *  default of 1.0 for the individual probability, registered before
 *  Beagle::EC::MutationOp registers its own default of 0.1, is the one that
 *  applies.
 *
 *  \par XML
 *  All four attributes are optional and are written back:
 *  \code{.xml}
 *  <FltVec-MutationGaussianOp mutationpb="fltvec.mutgauss.indpb" mutfloatpb="fltvec.mutgauss.floatpb"
 *                             mutgaussmu="fltvec.mutgauss.mu" mutgausssigma="fltvec.mutgauss.sigma"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As a deme operator, Beagle::EC::MutationOp::operate() mutates the individuals
 *  in parallel under OpenMP, each thread with its own context and randomizer;
 *  the result is reproducible with `BEAGLE_OMP_MODE=STATIC` for a given seed and
 *  thread count.
 *
 *  \sa Beagle::FltVec::MutationGaussianQROp, Beagle::EC::MutationOp
 */
class MutationGaussianOp : public EC::MutationOp
{

public:

	//! FltVec::MutationGaussianOp allocator type.
	typedef AllocatorT<MutationGaussianOp, EC::MutationOp::Alloc>
		Alloc;
	//! FltVec::MutationGaussianOp handle type.
	typedef PointerT<MutationGaussianOp, EC::MutationOp::Handle>
		Handle;
	//! FltVec::MutationGaussianOp bag type.
	typedef ContainerT<MutationGaussianOp, EC::MutationOp::Bag>
		Bag;

	explicit MutationGaussianOp(std::string inMutationPbName = "fltvec.mutgauss.indpb",
	                            std::string inMutateFloatPbName = "fltvec.mutgauss.floatpb",
	                            std::string inMutateGaussMuName = "fltvec.mutgauss.mu",
	                            std::string inMutateGaussSigmaName = "fltvec.mutgauss.sigma",
	                            std::string inName = "FltVec-MutationGaussianOp");
	//! Destructor.
	virtual ~MutationGaussianOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	DoubleArray::Handle mMaxValue;             //!< Upper bounds, `fltvec.float.maxvalue`.
	DoubleArray::Handle mMinValue;             //!< Lower bounds, `fltvec.float.minvalue`.
	DoubleArray::Handle mIncValue;             //!< Grid steps, `fltvec.float.inc`.
	Float::Handle       mMutateFloatPb;        //!< Probability of mutating each value.
	DoubleArray::Handle mMutateGaussMu;        //!< Means of the noise, per position.
	DoubleArray::Handle mMutateGaussSigma;     //!< Standard deviations of the noise, per position.
	std::string         mMutateFloatPbName;    //!< Register key of the value probability (XML attribute `mutfloatpb`).
	std::string         mMutateGaussMuName;    //!< Register key of the means (XML attribute `mutgaussmu`).
	std::string         mMutateGaussSigmaName; //!< Register key of the deviations (XML attribute `mutgausssigma`).
};

}
}

#endif // Beagle_FltVec_MutationGaussianOp_hpp
