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
 *  \file   Beagle/FltVec/MutationGaussianQROp.hpp
 *  \brief  Definition of the class FltVec::MutationGaussianQROp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::FltVec::MutationGaussianQROp, the quasi-random Gaussian
 *  mutation of float vectors.
 */

#ifndef Beagle_FltVec_MutationGaussianQROp_hpp
#define Beagle_FltVec_MutationGaussianQROp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec/MutationGaussianOp.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class MutationGaussianQROp Beagle/FltVec/MutationGaussianQROp.hpp "Beagle/FltVec/MutationGaussianQROp.hpp"
 *  \brief Gaussian mutation whose noise comes from a quasi-random sequence instead of the randomizer.
 *  \ingroup FltVecF
 *  \ingroup Op
 *
 *  A derandomized version of Beagle::FltVec::MutationGaussianOp, with the same
 *  parameters and XML attributes: the normal noise is taken from points of the
 *  System's low-discrepancy (scrambled Halton) sequence, transformed by
 *  Box-Muller (see Beagle::FltVec::InitGaussianQROp), so that successive
 *  mutations sample the directions around an individual more evenly. It is used
 *  in `maxfctfloat-qr.conf`.
 *
 *  \par Algorithm
 *  For every float vector of the individual:
 *  -# take the next point of the sequence as a vector \e z of standard normal
 *     values, of the component's dimension; stop with an error if the vector is
 *     longer;
 *  -# for each position \e j, draw \e u uniformly in [0, 1) from the system's
 *     randomizer; if \f$u \le p\f$ (`fltvec.mutgauss.floatpb`), add
 *     \f$\mu_j + \sigma_j z_j\f$ to the value, clamp it to the bounds and round
 *     it to the increment grid, as Beagle::FltVec::MutationGaussianOp does.
 *
 *  \par
 *  A point is consumed for each vector, even if no value of it is mutated; the
 *  choice of the mutated positions still comes from the pseudo-random
 *  randomizer. mutate() returns true if at least one value was mutated.
 *
 *  \par Register parameters
 *  Those of Beagle::FltVec::MutationGaussianOp, with the same keys and
 *  defaults. The dimension of the quasi-random component comes from
 *  `fltvec.init.vectorsize`, registered by the float vector initialization
 *  operators and set by Beagle::FltVec::Package.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-MutationGaussianQROp/>
 *  \endcode
 *  The attributes are those of Beagle::FltVec::MutationGaussianOp.
 *
 *  \par Threading and life cycle
 *  registerParams() adds a Beagle::QuasiRandom component named `QuasiRandom` to
 *  the System if there is none. init() sets it up with the dimension
 *  `fltvec.init.vectorsize` unless it already has one (set up by an
 *  initialization operator, which runs init() first in the bootstrap set, or
 *  read from a milestone). The component is shared by all the quasi-random
 *  operators of the System, and each point is taken inside the OpenMP critical
 *  section `Beagle_QuasiRandom`. As a deme operator, Beagle::EC::MutationOp::operate()
 *  mutates the individuals in the calling thread, in index order, also under
 *  OpenMP (isOperateSerial() returns true): in parallel, the threads would take
 *  the points in the order in which they reach the critical section, and which
 *  individual receives which point would vary from run to run (4.0.0 did so).
 *  In a breeder tree it is not parallel-safe (Beagle::EC::MutationOp::isBreedParallelSafe()
 *  follows isOperateSerial()), so the replacement strategy breeds serially; in both
 *  uses, runs are reproducible for a given seed and thread count.
 *
 *  \sa Beagle::FltVec::MutationGaussianOp, Beagle::QuasiRandom,
 *      Beagle::FltVec::InitGaussianQROp
 */
class MutationGaussianQROp : public FltVec::MutationGaussianOp
{

public:

	//! FltVec::MutationGaussianQROp allocator type.
	typedef AllocatorT<MutationGaussianQROp, FltVec::MutationGaussianOp::Alloc>
		Alloc;
	//! FltVec::MutationGaussianQROp handle type.
	typedef PointerT<MutationGaussianQROp, FltVec::MutationGaussianOp::Handle>
		Handle;
	//! FltVec::MutationGaussianQROp bag type.
	typedef ContainerT<MutationGaussianQROp, FltVec::MutationGaussianOp::Bag>
		Bag;

	explicit MutationGaussianQROp(std::string inMutationPbName = "fltvec.mutgauss.indpb",
	                              std::string inMutateFloatPbName = "fltvec.mutgauss.floatpb",
	                              std::string inMutateGaussMuName = "fltvec.mutgauss.mu",
	                              std::string inMutateGaussSigmaName = "fltvec.mutgauss.sigma",
	                              std::string inName = "FltVec-MutationGaussianQROp");
	//! Destructor.
	virtual ~MutationGaussianQROp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);

protected:
	/*!
	 *  \brief Makes Beagle::EC::MutationOp::operate() mutate the deme in the calling thread.
	 *  \return True: the points of the shared quasi-random sequence then go to the
	 *    individuals in index order, so that a run is reproducible for a given seed
	 *    and thread count.
	 */
	virtual bool isOperateSerial() const
	{
		return true;
	}
};

}
}

#endif // Beagle_FltVec_MutationGaussianQROp_hpp
