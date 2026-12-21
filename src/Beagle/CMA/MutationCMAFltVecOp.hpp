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
 *  \file   Beagle/CMA/MutationCMAFltVecOp.hpp
 *  \brief  Definition of the class CMA::MutationCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::CMA::MutationCMAFltVecOp, the CMA-ES mutation, which samples
 *  a child from the deme's search distribution.
 */

#ifndef Beagle_CMA_MutationCMAFltVecOp_hpp
#define Beagle_CMA_MutationCMAFltVecOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/MutationOp.hpp"
#include "Beagle/CMA/CMAHolder.hpp"


namespace Beagle
{
namespace CMA
{

/*!
 *  \class MutationCMAFltVecOp Beagle/CMA/MutationCMAFltVecOp.hpp "Beagle/CMA/MutationCMAFltVecOp.hpp"
 *  \brief CMA-ES mutation: adds \f$\sigma B D z\f$, \f$z \sim N(0, I)\f$, to a float vector.
 *  \ingroup CMA
 *  \ingroup Op
 *
 *  This operator samples a child from the search distribution of the deme. It
 *  sits in the breeder tree of Beagle::CMA::MuWCommaLambdaCMAFltVecOp, which
 *  hands it a copy of the mean \f$m\f$, so that the child is
 *  \f[ x = m + \sigma B D z, \qquad z \sim N(0, I), \f]
 *  a draw from \f$N(m, \sigma^2 C)\f$ with \f$C = B D^2 B^T\f$. The operator
 *  reads \f$\sigma\f$, \f$B\f$ and \f$D\f$ from the deme's entry of the
 *  Beagle::CMA::CMAHolder component and changes none of them: the replacement
 *  strategy does all the adaptation.
 *
 *  \par Algorithm
 *  For each element \e i, draws \f$\sigma D_i z_i\f$ with the system's
 *  randomizer (Beagle::Randomizer::rollGaussian() with standard deviation
 *  \f$\sigma D_i\f$); if \f$\sigma D_i\f$ is NaN or negative, that element of
 *  the draw is 0 and a warning is logged at the basic level. Then adds
 *  \f$B (\sigma D z)\f$ to the vector and clamps each element \e i to
 *  [`fltvec.float.minvalue`, `fltvec.float.maxvalue`] (the element \e i of
 *  these arrays, or their last element when they are shorter than the vector).
 *  The draws come in the order of \f$D\f$, largest axis first (see
 *  Beagle::CMA::CMAValues::decompose()).
 *
 *  \par
 *  Individuals must hold exactly one Beagle::FltVec::FloatVector of the size of
 *  the state. Used outside a breeder tree, as a deme operator,
 *  Beagle::EC::MutationOp::operate() mutates each individual of the deme with
 *  probability `cma.mutpb`, which then moves each individual, not the mean.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `fltvec.float.maxvalue` | DoubleArray | DBL_MAX | Upper bound of each element, or of all elements if a single value. |
 *  | `fltvec.float.minvalue` | DoubleArray | -DBL_MAX | Lower bound, likewise. |
 *  Beagle::EC::MutationOp registers the mutation probability under the name given
 *  to the constructor, `cma.mutpb` by default (Double, 0.1). In a breeder tree it
 *  is the breeding probability of the branch, that is its weight in the
 *  replacement strategy's roulette; with a single branch, as in the shipped
 *  configurations, every child is mutated whatever its value.
 *
 *  \par XML
 *  \code{.xml}
 *  <CMA-MutationCMAFltVecOp>
 *    <SelectRandomOp/>
 *  </CMA-MutationCMAFltVecOp>
 *  \endcode
 *  The optional attribute `mutationpb` gives the register key of the
 *  probability (default `cma.mutpb`). The legacy name `GA-MutationCMAFltVecOp`
 *  is also accepted.
 *
 *  \par Threading and life cycle
 *  init() keeps a handle to the system's `CMAHolder` component, so that
 *  mutate() does not look it up by name for each child; if the system has no
 *  component of that name then, or one of another type, mutate() looks it up
 *  at each call, as before 4.1.0 (and throws if it is still missing or of
 *  another type). The kept holder is used only with contexts of the system
 *  given to init(): with a context of another system (an operator shared
 *  between Systems, or reused for another run without init()), mutate()
 *  looks the component up in that system at each call. The system is
 *  compared by address only; call init() again when an operator moves to a
 *  new system. The library never replaces the component: a milestone is
 *  read into the existing one (`-OBrestart`). Code that replaces the
 *  `CMAHolder` of a system after init() must call init() again; Debug builds
 *  check it at each call. The entry of the deme is found again at each call,
 *  since the replacement strategy can create it, and reading a milestone can
 *  replace the entries. mutate() writes no member: it keeps the draw and the
 *  step \f$B D z\f$ on the stack (up to MaxStackDimension elements, in heap
 *  vectors local to the call above), so that several threads can mutate at
 *  once (parallel breeding, Beagle::EC::MutationOp::operate()), each with its
 *  own randomizer. The holder and the deme's values are only read meanwhile.
 *
 *  \sa Beagle::CMA::MutationQRCMAFltVecOp, Beagle::CMA::MuWCommaLambdaCMAFltVecOp,
 *      Beagle::CMA::CMAHolder
 */
class MutationCMAFltVecOp : public EC::MutationOp
{

public:

	//! CMA::MutationCMAFltVecOp allocator type.
	typedef AllocatorT<MutationCMAFltVecOp, EC::MutationOp::Alloc>
		Alloc;
	//! CMA::MutationCMAFltVecOp handle type.
	typedef PointerT<MutationCMAFltVecOp, EC::MutationOp::Handle>
		Handle;
	//! CMA::MutationCMAFltVecOp bag type.
	typedef ContainerT<MutationCMAFltVecOp, EC::MutationOp::Bag>
		Bag;

	explicit MutationCMAFltVecOp(std::string inMutationPbName = "cma.mutpb",
	                             std::string inName = "CMA-MutationCMAFltVecOp");
	//! Destructor.
	virtual ~MutationCMAFltVecOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);

protected:

	//! Largest dimension whose draw and step mutate() keeps on the stack (two arrays of doubles).
	static constexpr unsigned int MaxStackDimension = 64;

	CMA::CMAValues& getDemeValues(Context& ioContext);

	CMA::CMAHolder::Handle mHolder;                //!< The system's `CMAHolder` component, kept by init(); null if it had none (or one of another type) then.
	const System*          mHolderSystem = nullptr;  //!< System given to init(), compared by address only (never dereferenced): mHolder is used only with its contexts.
	DoubleArray::Handle    mMaxValue;    //!< Upper bounds of the elements (`fltvec.float.maxvalue`).
	DoubleArray::Handle    mMinValue;    //!< Lower bounds of the elements (`fltvec.float.minvalue`).
};

}
}

#endif // Beagle_CMA_MutationCMAFltVecOp_hpp
