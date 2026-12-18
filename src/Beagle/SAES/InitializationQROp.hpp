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
 *  \file   Beagle/SAES/InitializationQROp.hpp
 *  \brief  Definition of the class SAES::InitializationQROp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::SAES::InitializationQROp, the initialization of SA-ES
 *  individuals from a quasi-random sequence.
 */

#ifndef Beagle_SAES_InitializationQROp_hpp
#define Beagle_SAES_InitializationQROp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/SAES/InitializationOp.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \class InitializationQROp Beagle/SAES/InitializationQROp.hpp "Beagle/SAES/InitializationQROp.hpp"
 *  \brief Initializes SA-ES individuals like Beagle::SAES::InitializationOp, with
 *    Gaussian values taken from a quasi-random sequence.
 *  \ingroup SAESF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  The values are \f$x_i = \mu_i + s_i z_i\f$, clamped to the bounds, and the
 *  strategies \f$\sigma_i = s_i\f$, exactly as in the base class, but
 *  \f$(z_1, \dots, z_n)\f$ is one point of the system's Beagle::QuasiRandom
 *  component (a scrambled Halton sequence, mapped to N(0,1) per component by the
 *  Box-Muller transform) instead of \e n independent pseudo-random draws.
 *  Successive individuals take successive points, so the initial population
 *  covers the space more evenly than with pseudo-random draws.
 *
 *  \par The shared QuasiRandom component
 *  A system has at most one QuasiRandom component (named `QuasiRandom`); the ES
 *  and SA-ES packages add it, and registerParams() adds it if it is missing.
 *  Its dimensionality is fixed by reset(). init() makes it at least
 *  `saes.init.vectorsize` (n); Beagle::SAES::MutationQROp makes it at least
 *  \f$2n+1\f$. Neither shrinks it, so whatever order the two operators are
 *  initialized in, the component ends with \f$2n+1\f$ components when both are
 *  used, and this operator uses the first \e n components of each point. Every
 *  operator that draws from the component advances the same sequence.
 *
 *  \par
 *  Before 4.0.0 the values were \f$\mu_i + u_i s_i\f$ with \f$u_i\f$ uniform in
 *  [0,1), all on one side of the mean.
 *
 *  \par Register parameters
 *  The same as Beagle::SAES::InitializationOp; none of its own.
 *
 *  \par XML
 *  As Beagle::SAES::InitializationOp:
 *  \code{.xml}
 *  <SAES-InitializationQROp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  Both run in Beagle::Evolver::initialize(): registerParams() adds the
 *  component when the operators register their parameters, before the
 *  register values of the configuration files and command line are read;
 *  init() sizes it after, so it sees the configured `saes.init.vectorsize`. The component is drawn
 *  from inside an OpenMP critical section (`Beagle_QuasiRandom`), so concurrent
 *  draws are safe, but when several threads draw, which point goes to which
 *  individual depends on their timing.
 *
 *  \sa Beagle::SAES::InitializationOp, Beagle::SAES::MutationQROp,
 *      Beagle::QuasiRandom
 */
class InitializationQROp : public SAES::InitializationOp
{

public:

	//! SAES::InitializationQROp allocator type.
	typedef AllocatorT<InitializationQROp, SAES::InitializationOp::Alloc>
		Alloc;
	//! SAES::InitializationQROp handle type.
	typedef PointerT<InitializationQROp, SAES::InitializationOp::Handle>
		Handle;
	//! SAES::InitializationQROp bag type.
	typedef ContainerT<InitializationQROp, SAES::InitializationOp::Bag>
		Bag;

	explicit InitializationQROp(unsigned int inVectorSize = 0,
	                            std::string  inReproProbaName = "ec.repro.prob",
	                            std::string  inName = "SAES-InitializationQROp");
	//! Destructor.
	virtual ~InitializationQROp()
	{ }

	virtual void init(System& ioSystem);
	virtual void initIndividual(Individual& outIndividual, Context& ioContext);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif // Beagle_SAES_InitializationQROp_hpp
