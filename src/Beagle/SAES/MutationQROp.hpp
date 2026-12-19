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
 *  \file   Beagle/SAES/MutationQROp.hpp
 *  \brief  Definition of the class SAES::MutationQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::SAES::MutationQROp, the self-adaptive mutation driven by a
 *  quasi-random sequence.
 */

#ifndef Beagle_SAES_MutationQROp_hpp
#define Beagle_SAES_MutationQROp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/SAES/MutationOp.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \class MutationQROp Beagle/SAES/MutationQROp.hpp "Beagle/SAES/MutationQROp.hpp"
 *  \brief Self-adaptive mutation like Beagle::SAES::MutationOp, with the N(0,1)
 *    draws taken from a quasi-random sequence.
 *  \ingroup SAESF
 *  \ingroup Op
 *
 *  The update rule, the bounds, the parameters and the XML are those of
 *  Beagle::SAES::MutationOp. Only the source of the Gaussian numbers changes:
 *  for each genotype of \e n pairs, the operator takes one point
 *  \f$q = (q_0, \dots, q_{2n})\f$ of the system's Beagle::QuasiRandom component
 *  (N(0,1) per component, see Beagle::SAES::InitializationQROp) and uses
 *  \verbatim
    q[0]     ... q[n-1]     N_1 ... N_n   individual strategy factors
    q[n]                    N             common strategy factor
    q[n+1]   ... q[2n]      Z_1 ... Z_n   steps of the values
    \endverbatim
 *  so one point needs \f$2n+1\f$ components; extra components of a larger point
 *  are ignored. Since 4.0.0 the steps \f$Z_i\f$ use their own components
 *  (\f$2n+1\f$ instead of \f$n+1\f$), independent of \f$N_i\f$.
 *
 *  \par
 *  init() sizes the shared component from `saes.init.vectorsize`, so every
 *  genotype must have at most that many pairs: mutate() throws a
 *  Beagle::RunTimeException for a longer one (since 4.0; before, Debug builds
 *  failed an assertion and other builds read past the end of the drawn
 *  vector). Vectors
 *  of the length set by Beagle::SAES::InitializationOp or
 *  Beagle::SAES::InitializationQROp, and recombinations of them, meet this.
 *
 *  \par Threading and life cycle
 *  registerParams() adds the QuasiRandom component if the system has none;
 *  init() enlarges it to at least \f$2n+1\f$ dimensions. Draws are made inside
 *  the OpenMP critical section `Beagle_QuasiRandom`. As a deme operator,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in the calling
 *  thread, in index order, also under OpenMP (isOperateSerial() returns true):
 *  when several threads mutate at once, which point goes to which individual
 *  depends on their timing.
 *
 *  \sa Beagle::SAES::MutationOp, Beagle::SAES::InitializationQROp,
 *      Beagle::QuasiRandom
 */
class MutationQROp : public SAES::MutationOp
{

public:

	//! SAES::MutationQROp allocator type.
	typedef AllocatorT<MutationQROp, SAES::MutationOp::Alloc>
		Alloc;
	//! SAES::MutationQROp handle type.
	typedef PointerT<MutationQROp, SAES::MutationOp::Handle>
		Handle;
	//! SAES::MutationQROp bag type.
	typedef ContainerT<MutationQROp, SAES::MutationOp::Bag>
		Bag;

	explicit MutationQROp(std::string inMutationPbName = "saes.mut.prob",
	                      std::string inMinStrategyName = "saes.mut.minstrategy",
	                      std::string inName = "SAES-MutationQROp");
	//! Destructor.
	virtual ~MutationQROp()
	{ }

	virtual void init(System& ioSystem);
	virtual bool mutate(Individual& ioIndividual, Context& ioContext);
	virtual void registerParams(System& ioSystem);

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

#endif // Beagle_SAES_MutationQROp_hpp
