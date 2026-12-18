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
 *  \file   Beagle/IntVec/InitializationQROp.hpp
 *  \brief  Definition of the class IntVec::InitializationQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::InitializationQROp, which initializes integer
 *  vectors from a quasi-random sequence.
 */

#ifndef Beagle_IntVec_InitializationQROp_hpp
#define Beagle_IntVec_InitializationQROp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace IntVec
{

/*!
 *  \class InitializationQROp Beagle/IntVec/InitializationQROp.hpp "Beagle/IntVec/InitializationQROp.hpp"
 *  \brief Initializes integer vectors with the points of a quasi-random sequence, scaled to per-position ranges.
 *  \ingroup IntVecF
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  Like Beagle::IntVec::InitializationOp, with the uniform draws replaced by the
 *  successive points of a low-discrepancy sequence (scrambled Halton, the
 *  system's Beagle::QuasiRandom component). The points of such a sequence cover
 *  the search space more evenly than independent random draws, so the initial
 *  population is spread more regularly.
 *
 *  \par Algorithm
 *  Each call of initIndividual() takes the next point of the sequence, a vector
 *  of dimension \e n, and scales its coordinate \e j to an integer of
 *  \f$[\mathit{min}_j, \mathit{max}_j]\f$, bounds included, the ranges being
 *  built from `intvec.init.minvalue` and `intvec.init.maxvalue` as in
 *  Beagle::IntVec::InitializationOp. The upper bound is passed to
 *  Beagle::QuasiRandom::getIntegerSequence(), which draws from
 *  \f$[\mathit{min}, \mathit{max})\f$, as \f$\mathit{max}_j + 1\f$ (since
 *  4.0; before, the upper bound was excluded and equal bounds were rejected).
 *
 *  \pre The dimensionality of the QuasiRandom component equals
 *    `intvec.init.vectorsize`. init() sets it so when the component is not yet
 *    set up; if another operator set it up first with another dimensionality,
 *    initIndividual() throws Beagle::RunTimeException (since 4.0; before, Debug
 *    builds failed an assertion and Release builds read out of bounds).
 *
 *  \par Register parameters
 *  The keys of Beagle::IntVec::InitializationOp (`intvec.init.vectorsize`,
 *  `intvec.init.minvalue`, `intvec.init.maxvalue`) and of
 *  Beagle::EC::InitializationOp.
 *
 *  \par XML
 *  As for Beagle::EC::InitializationOp: the operator's name with an optional
 *  `repropb` attribute.
 *  \code{.xml}
 *  <IntVec-InitializationQROp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() adds a Beagle::QuasiRandom component to the system if there
 *  is none (the IntVec package adds one too). init(), which runs after the
 *  configuration is read, sets up the component with the dimensionality
 *  `intvec.init.vectorsize` and the system's randomizer, unless it already has a
 *  dimensionality (set by another operator, or read from a milestone). The
 *  component is shared by every thread and every operator that uses it: each
 *  point is taken inside the OpenMP critical section `Beagle_QuasiRandom`.
 *
 *  \sa Beagle::IntVec::MutationUniformQROp, Beagle::QuasiRandom
 */
class InitializationQROp : public IntVec::InitializationOp
{

public:

	//! IntVec::InitializationQROp allocator type.
	typedef AllocatorT<InitializationQROp, IntVec::InitializationOp::Alloc>
		Alloc;
	//! IntVec::InitializationQROp handle type.
	typedef PointerT<InitializationQROp, IntVec::InitializationOp::Handle>
		Handle;
	//! IntVec::InitializationQROp bag type.
	typedef ContainerT<InitializationQROp, IntVec::InitializationOp::Bag>
		Bag;

	explicit InitializationQROp(unsigned int inIntVectorSize = 0,
	                            std::string  inReproProbaName = "ec.repro.prob",
	                            std::string  inName = "IntVec-InitializationQROp");
	//! Destructor.
	virtual ~InitializationQROp()
	{ }

	virtual void init(System& ioSystem);
	virtual void initIndividual(Individual& outIndividual, Context& ioContext);
	virtual void registerParams(System& ioSystem);
};

}
}

#endif // Beagle_IntVec_InitializationQROp_hpp
