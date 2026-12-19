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
 *  \file   Beagle/IntVec/MutationUniformQROp.hpp
 *  \brief  Definition of the class IntVec::MutationUniformQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::MutationUniformQROp, the uniform mutation of
 *  integer vectors with quasi-random values.
 */

#ifndef Beagle_IntVec_MutationUniformQROp_hpp
#define Beagle_IntVec_MutationUniformQROp_hpp

#include "Beagle/IntVec.hpp"


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class MutationUniformQROp Beagle/IntVec/MutationUniformQROp.hpp "Beagle/IntVec/MutationUniformQROp.hpp"
 *  \brief Uniform mutation of integer vectors whose new values come from a quasi-random sequence.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  Like Beagle::IntVec::MutationUniformOp, with the new values taken from the
 *  system's Beagle::QuasiRandom component (scrambled Halton sequence) instead of
 *  independent uniform draws.
 *
 *  \par Algorithm
 *  For each integer vector of the individual, the next point of the sequence is
 *  taken and its coordinate \e j scaled to an integer of
 *  \f$[\mathit{min}_j, \mathit{max}_j]\f$, bounds included (built from
 *  `intvec.int.minvalue` and `intvec.int.maxvalue` as in the base class; the
 *  upper bound is passed to Beagle::QuasiRandom::getIntegerSequence() as
 *  \f$\mathit{max}_j + 1\f$, since 4.0). Then for each position \e j, a
 *  number is drawn uniformly in [0, 1) with the system's randomizer; if it is at
 *  most `intvec.mutunif.intpb`, the value takes coordinate \e j of the point. A
 *  point is consumed for each vector, even when no value is replaced. mutate()
 *  returns true if at least one value was replaced.
 *
 *  \pre The dimensionality of the QuasiRandom component equals the size of the
 *    vectors. init() sets it to `intvec.init.vectorsize` when the component is
 *    not yet set up. On a mismatch mutate() throws Beagle::RunTimeException
 *    (since 4.0; before, Debug builds failed an assertion and Release builds
 *    read out of bounds).
 *
 *  \par Register parameters
 *  Those of Beagle::IntVec::MutationUniformOp, with the same keys and defaults.
 *  init() also reads `intvec.init.vectorsize`, registered by the IntVec
 *  initialization operators.
 *
 *  \par XML
 *  As for Beagle::IntVec::MutationUniformOp (attributes `mutationpb` and
 *  `mutintpb`).
 *  \code{.xml}
 *  <IntVec-MutationUniformQROp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() adds a Beagle::QuasiRandom component to the system if there
 *  is none. init(), which runs after the configuration is read, sets up the
 *  component with the dimensionality `intvec.init.vectorsize` unless it already
 *  has one. The component is shared by every thread and every operator that
 *  uses it: each point is taken inside the OpenMP critical section
 *  `Beagle_QuasiRandom`. As a deme operator, Beagle::EC::MutationOp::operate()
 *  mutates the individuals in the calling thread, in index order, also under
 *  OpenMP (isOperateSerial() returns true), so that the individuals receive the
 *  points in the same order in every run; with several threads mutating at
 *  once, that order would depend on the scheduling of the threads.
 *
 *  \sa Beagle::IntVec::InitializationQROp, Beagle::QuasiRandom
 */
class MutationUniformQROp : public IntVec::MutationUniformOp
{

public:

	//! IntVec::MutationUniformQROp allocator type.
	typedef AllocatorT<MutationUniformQROp, IntVec::MutationUniformOp::Alloc> Alloc;
	//! IntVec::MutationUniformQROp handle type.
	typedef PointerT<MutationUniformQROp, IntVec::MutationUniformOp::Handle> Handle;
	//! IntVec::MutationUniformQROp bag type.
	typedef ContainerT<MutationUniformQROp, IntVec::MutationUniformOp::Bag> Bag;

	explicit MutationUniformQROp(std::string inMutationPbName = "intvec.mutunif.indpb",
	                             std::string inIntMutatePbName = "intvec.mutunif.intpb",
	                             std::string inName = "IntVec-MutationUniformQROp");
	//! Destructor.
	virtual ~MutationUniformQROp()
	{ }

	virtual void init(System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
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

#endif // Beagle_IntVec_MutationUniformQROp_hpp
