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
 *  \file   Beagle/FltVec/InitUniformQROp.hpp
 *  \brief  Definition of the class FltVec::InitUniformQROp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::FltVec::InitUniformQROp, the quasi-random uniform
 *  initialization of float vectors.
 */

#ifndef Beagle_FltVec_InitUniformQROp_hpp
#define Beagle_FltVec_InitUniformQROp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec/InitUniformOp.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class InitUniformQROp Beagle/FltVec/InitUniformQROp.hpp "Beagle/FltVec/InitUniformQROp.hpp"
 *  \brief Initializes each individual with one float vector taken from a quasi-random sequence in the initialization box.
 *  \ingroup FltVecF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  A derandomized version of Beagle::FltVec::InitUniformOp: the initial vectors
 *  are successive points of a low-discrepancy (scrambled Halton) sequence
 *  scaled to the initialization box, so that a small population already covers
 *  the box evenly, without the clusters and gaps of independent draws. It takes
 *  the place of Beagle::FltVec::InitUniformOp in the bootstrap set, for example
 *  in `maxfctfloat-qr.conf`, and reads the same parameters.
 *
 *  \par Algorithm
 *  The individual's genotypes are replaced by one float vector, allocated
 *  through the factory's `Genotype` concept, of `fltvec.init.vectorsize`
 *  values. The next point \e q of the sequence, in \f$[0, 1)^n\f$, gives the
 *  values \f$x_j = a_j + (b_j - a_j)\,q_j\f$, with \f$a_j\f$ and \f$b_j\f$ the
 *  bounds `fltvec.initunif.minvalue` and `fltvec.initunif.maxvalue` for
 *  position \e j; each value is then rounded to the `fltvec.float.inc` grid and
 *  stepped back inside the bounds if the rounding left them (see \ref FltVecF).
 *
 *  \par
 *  The component's dimension must equal the vector size; initIndividual() throws
 *  a Beagle::RunTimeException otherwise (since 4.0 in every build; before, only
 *  Debug builds checked it, and a component of a smaller dimension, set up by
 *  another operator or read from a milestone written with another vector size,
 *  made Release builds read past the end of the quasi-random point).
 *
 *  \par Register parameters
 *  Those of Beagle::FltVec::InitUniformOp: `fltvec.init.vectorsize`,
 *  `fltvec.initunif.maxvalue`, `fltvec.initunif.minvalue` and
 *  `fltvec.float.inc`, plus the parameters of Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-InitUniformQROp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() adds a Beagle::QuasiRandom component named `QuasiRandom` to
 *  the System if there is none (Beagle::FltVec::Package already adds one).
 *  init(), which runs after the register and the configuration file are read,
 *  sets the component up with the dimension `fltvec.init.vectorsize` and bases
 *  scrambled with the system's randomizer, unless it already has a dimension:
 *  set by another quasi-random operator, or read from a milestone on a restart,
 *  in which case the sequence continues where it stopped. The component is
 *  shared by all the quasi-random operators of the System; each point is taken
 *  inside the OpenMP critical section `Beagle_QuasiRandom`. Initialization runs
 *  on one thread, so the points go to the individuals in order and a run is
 *  reproducible for a given seed.
 *
 *  \sa Beagle::FltVec::InitUniformOp, Beagle::QuasiRandom,
 *      Beagle::FltVec::InitGaussianQROp
 */
class InitUniformQROp : public FltVec::InitUniformOp
{

public:

	//! FltVec::InitUniformQROp allocator type.
	typedef AllocatorT<InitUniformQROp, FltVec::InitUniformOp::Alloc>
		Alloc;
	//! FltVec::InitUniformQROp handle type.
	typedef PointerT<InitUniformQROp, FltVec::InitUniformOp::Handle>
		Handle;
	//! FltVec::InitUniformQROp bag type.
	typedef ContainerT<InitUniformQROp, FltVec::InitUniformOp::Bag>
		Bag;

	explicit InitUniformQROp(unsigned int inFloatVectorSize = 0,
	                         std::string  inReproProbaName = "ec.repro.prob",
	                         std::string  inName = "FltVec-InitUniformQROp");
	//! Destructor.
	virtual ~InitUniformQROp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual void initIndividual(Individual& outIndividual, Context& ioContext);
};

}
}

#endif // Beagle_FltVec_InitUniformQROp_hpp
