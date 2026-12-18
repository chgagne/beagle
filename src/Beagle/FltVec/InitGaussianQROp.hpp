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
 *  \file   Beagle/FltVec/InitGaussianQROp.hpp
 *  \brief  Definition of the class FltVec::InitGaussianQROp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::FltVec::InitGaussianQROp, the quasi-random Gaussian
 *  initialization of float vectors.
 */

#ifndef Beagle_FltVec_InitGaussianQROp_hpp
#define Beagle_FltVec_InitGaussianQROp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec/InitGaussianOp.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class InitGaussianQROp Beagle/FltVec/InitGaussianQROp.hpp "Beagle/FltVec/InitGaussianQROp.hpp"
 *  \brief Initializes each individual with one float vector of quasi-random Gaussian values.
 *  \ingroup FltVecF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  A derandomized version of Beagle::FltVec::InitGaussianOp: the standard
 *  normal draws are replaced by points of a low-discrepancy (scrambled Halton)
 *  sequence transformed into normal variates, so that the initial population
 *  samples the distribution more evenly. It takes the place of
 *  Beagle::FltVec::InitGaussianOp in the bootstrap set and reads the same
 *  parameters.
 *
 *  \par Algorithm
 *  The individual's genotypes are replaced by one float vector, allocated
 *  through the factory's `Genotype` concept, of `fltvec.init.vectorsize`
 *  values. Beagle::QuasiRandom::getGaussianVector() takes the next point of the
 *  sequence and turns each pair of its coordinates \f$(u_1, u_2)\f$ into two
 *  standard normal values by the Box-Muller transform,
 *  \f$z_1 = r\cos\phi\f$ and \f$z_2 = r\sin\phi\f$ with
 *  \f$r = \sqrt{-2\ln(1 - u_1)}\f$ and \f$\phi = 2\pi u_2\f$. Value \e j is
 *  then \f$x_j = \mu_j + \sigma_j z_j\f$, with the mean `fltvec.initgauss.mean`
 *  and the deviation `fltvec.initgauss.stdev` for position \e j, clamped to
 *  [`fltvec.initgauss.minvalue`, `fltvec.initgauss.maxvalue`] and rounded to the
 *  `fltvec.float.inc` grid (see \ref FltVecF).
 *
 *  \par
 *  The component's dimension must equal the vector size; initIndividual() throws
 *  a Beagle::RunTimeException otherwise (since 4.0 in every build; before, only
 *  Debug builds checked it, and a component of a smaller dimension, set up by
 *  another operator or read from a milestone written with another vector size,
 *  made Release builds read past the end of the quasi-random point).
 *
 *  \par Register parameters
 *  Those of Beagle::FltVec::InitGaussianOp: `fltvec.init.vectorsize`,
 *  `fltvec.initgauss.mean`, `fltvec.initgauss.stdev`,
 *  `fltvec.initgauss.maxvalue`, `fltvec.initgauss.minvalue` and
 *  `fltvec.float.inc`, plus the parameters of Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  \code{.xml}
 *  <FltVec-InitGaussianQROp/>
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
 *  \sa Beagle::FltVec::InitGaussianOp, Beagle::QuasiRandom,
 *      Beagle::FltVec::InitUniformQROp
 */
class InitGaussianQROp : public FltVec::InitGaussianOp
{

public:

	//! FltVec::InitGaussianQROp allocator type.
	typedef AllocatorT<InitGaussianQROp, FltVec::InitGaussianOp::Alloc>
		Alloc;
	//! FltVec::InitGaussianQROp handle type.
	typedef PointerT<InitGaussianQROp, FltVec::InitGaussianOp::Handle>
		Handle;
	//! FltVec::InitGaussianQROp bag type.
	typedef ContainerT<InitGaussianQROp, FltVec::InitGaussianOp::Bag>
		Bag;

	explicit InitGaussianQROp(unsigned int inFloatVectorSize = 0,
	                          std::string  inReproProbaName = "ec.repro.prob",
	                          std::string  inName = "FltVec-InitGaussianQROp");
	//! Destructor.
	virtual ~InitGaussianQROp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual void initIndividual(Individual& outIndividual, Context& ioContext);
};

}
}

#endif // Beagle_FltVec_InitGaussianQROp_hpp
