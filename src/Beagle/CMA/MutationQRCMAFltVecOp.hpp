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
 *  \file   Beagle/CMA/MutationQRCMAFltVecOp.hpp
 *  \brief  Definition of the class CMA::MutationQRCMAFltVecOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::CMA::MutationQRCMAFltVecOp, the CMA-ES mutation with
 *  quasi-random draws.
 */

#ifndef Beagle_CMA_MutationQRCMAFltVecOp_hpp
#define Beagle_CMA_MutationQRCMAFltVecOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/MutationOp.hpp"
#include "Beagle/CMA/MutationCMAFltVecOp.hpp"


namespace Beagle
{
namespace CMA
{

/*!
 *  \class MutationQRCMAFltVecOp Beagle/CMA/MutationQRCMAFltVecOp.hpp "Beagle/CMA/MutationQRCMAFltVecOp.hpp"
 *  \brief CMA-ES mutation whose Gaussian vector \f$z\f$ comes from a quasi-random (low-discrepancy) sequence.
 *  \ingroup CMA
 *  \ingroup Op
 *
 *  Same operator as Beagle::CMA::MutationCMAFltVecOp (same state, bounds,
 *  parameters and use in the breeder tree of
 *  Beagle::CMA::MuWCommaLambdaCMAFltVecOp), except for the draw of \f$z\f$:
 *  instead of \e n independent pseudo-random normal numbers, each mutation takes
 *  the next point of the system's Beagle::QuasiRandom component, a scrambled
 *  Halton sequence turned into a standard normal vector by the Box-Muller
 *  method. Successive children then cover the space of \f$z\f$ more evenly than
 *  independent draws; the `maxfctfloat-cmaes-qr.conf` example uses it. The step is
 *  \f$x \leftarrow x + B (\sigma D \circ z)\f$, with an element of \f$z\f$ set
 *  to 0 where \f$\sigma D_i\f$ is NaN or negative, followed by the same
 *  clamping.
 *
 *  \par Life cycle
 *  registerParams() adds a Beagle::QuasiRandom component named `QuasiRandom`
 *  to the system if there is none. init() sets its dimensionality to
 *  `fltvec.init.vectorsize`, scrambled with the system's randomizer, unless
 *  another operator already set a dimensionality; the component is shared by
 *  every quasi-random operator of the system, so they must agree on it. The
 *  component's state is saved in milestones, so a restart continues the
 *  sequence. Under OpenMP, the draws from the component are serialized by the
 *  critical section `Beagle_QuasiRandom`; as a deme operator,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in the calling
 *  thread, in index order (isOperateSerial() returns true), so that which point
 *  goes to which individual does not depend on the timing of the threads.
 *
 *  \par Register parameters
 *  Those of Beagle::CMA::MutationCMAFltVecOp; also reads
 *  `fltvec.init.vectorsize` in init().
 *
 *  \par XML
 *  \code{.xml}
 *  <CMA-MutationQRCMAFltVecOp>
 *    <SelectRandomOp/>
 *  </CMA-MutationQRCMAFltVecOp>
 *  \endcode
 *  The legacy name `GA-MutationQRCMAFltVecOp` is also accepted.
 *
 *  \sa Beagle::CMA::MutationCMAFltVecOp, Beagle::QuasiRandom
 */
class MutationQRCMAFltVecOp : public MutationCMAFltVecOp
{

public:

	//! CMA::MutationQRCMAFltVecOp allocator type.
	typedef AllocatorT<MutationQRCMAFltVecOp, MutationCMAFltVecOp::Alloc>
		Alloc;
	//! CMA::MutationQRCMAFltVecOp handle type.
	typedef PointerT<MutationQRCMAFltVecOp, MutationCMAFltVecOp::Handle>
		Handle;
	//! CMA::MutationQRCMAFltVecOp bag type.
	typedef ContainerT<MutationQRCMAFltVecOp, MutationCMAFltVecOp::Bag>
		Bag;

	explicit MutationQRCMAFltVecOp(std::string inMutationPbName = "cma.mutpb",
	                               std::string inName = "CMA-MutationQRCMAFltVecOp");
	//! Destructor.
	virtual ~MutationQRCMAFltVecOp()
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

#endif // Beagle_CMA_MutationQRCMAFltVecOp_hpp
