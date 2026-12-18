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
 *  \file   Beagle/CMA/InitCMAFltVecOp.hpp
 *  \brief  Definition of the class CMA::InitCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::CMA::InitCMAFltVecOp, the CMA-ES initialization operator,
 *  which starts each deme from a single float vector.
 */

#ifndef Beagle_CMA_InitCMAFltVecOp_hpp
#define Beagle_CMA_InitCMAFltVecOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/CMA/InitCMAFltVecOp.hpp"


namespace Beagle
{
namespace CMA
{

/*!
 *  \class InitCMAFltVecOp Beagle/CMA/InitCMAFltVecOp.hpp "Beagle/CMA/InitCMAFltVecOp.hpp"
 *  \brief CMA-ES initialization: each deme starts with one Gaussian float vector, the initial mean.
 *  \ingroup CMA
 *  \ingroup Op
 *
 *  CMA-ES starts from one point, the mean of its first search distribution, not
 *  from a population. This operator is Beagle::FltVec::InitGaussianOp, with the
 *  same draw, except that operate() replaces each deme by a single individual,
 *  whatever `ec.pop.size` says. At generation 1,
 *  Beagle::CMA::MuWCommaLambdaCMAFltVecOp takes that individual as the mean
 *  \f$m\f$ and samples its \f$\lambda\f$ children around it; from then on the deme
 *  holds the \f$\mu\f$ = `ec.pop.size` selected individuals (the children, and the
 *  elite parents that survive when `ec.elite.keepsize` is set, see that class).
 *
 *  The vector has `fltvec.init.vectorsize` elements, each drawn from a normal
 *  distribution of mean `fltvec.initgauss.mean` and standard deviation
 *  `fltvec.initgauss.stdev`, clamped to [`fltvec.initgauss.minvalue`,
 *  `fltvec.initgauss.maxvalue`] and rounded to a multiple of `fltvec.float.inc`
 *  when it is not 0 (see Beagle::FltVec::InitGaussianOp, which registers these
 *  keys). With a seeds file (`ec.init.seedsfile`), the first individual of the
 *  file is the starting point instead and is not drawn.
 *
 *  Another initialization operator can be used with the CMA replacement
 *  strategy: the starting mean is then the weighted mean of the initial deme,
 *  sorted by fitness (the `maxfctfloat-cmaes-non-breeder.conf` example uses
 *  FltVec-InitUniformOp).
 *
 *  \par Register parameters
 *  None of its own; the keys above are registered by
 *  Beagle::FltVec::InitGaussianOp and Beagle::EC::InitializationOp
 *  (`ec.pop.size`, `ec.init.seedsfile`, `ec.repro.prob`).
 *
 *  \par XML
 *  \code{.xml}
 *  <CMA-InitCMAFltVecOp/>
 *  \endcode
 *  The legacy name `GA-InitCMAFltVecOp` is also accepted.
 *
 *  \sa Beagle::FltVec::InitGaussianOp, Beagle::CMA::MuWCommaLambdaCMAFltVecOp
 */
class InitCMAFltVecOp : public FltVec::InitGaussianOp
{

public:

	//! CMA::InitCMAFltVecOp allocator type.
	typedef AllocatorT<InitCMAFltVecOp, FltVec::InitGaussianOp::Alloc>
		Alloc;
	//! CMA::InitCMAFltVecOp handle type.
	typedef PointerT<InitCMAFltVecOp, FltVec::InitGaussianOp::Handle>
		Handle;
	//! CMA::InitCMAFltVecOp bag type.
	typedef ContainerT<InitCMAFltVecOp, FltVec::InitGaussianOp::Bag>
		Bag;

	explicit InitCMAFltVecOp(unsigned int inFloatVectorSize = 0,
	                         std::string  inReproProbaName = "ec.repro.prob",
	                         std::string  inName = "CMA-InitCMAFltVecOp");
	//! Destructor.
	virtual ~InitCMAFltVecOp()
	{ }

	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
};

}
}

#endif // Beagle_CMA_InitCMAFltVecOp_hpp
