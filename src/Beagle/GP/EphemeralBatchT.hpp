/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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
 *  \file   Beagle/GP/EphemeralBatchT.hpp
 *  \brief  Definition and implementation of the class template GP::EphemeralBatchT.
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::EphemeralBatchT, the ephemeral constant of batch
 *  evaluation, which broadcasts a scalar value to every lane. Since 4.1.0.
 */

#ifndef Beagle_GP_EphemeralBatchT_hpp
#define Beagle_GP_EphemeralBatchT_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/InternalException.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"
#include "Beagle/GP/EphemeralDouble.hpp"
#include "Beagle/GP/BatchT.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \class EphemeralBatchT Beagle/GP/EphemeralBatchT.hpp "Beagle/GP/EphemeralBatchT.hpp"
 *  \brief Ephemeral random constant of a batch tree: a scalar ephemeral whose
 *    value is copied to every lane.
 *  \tparam B Batch type of the value of the node, a Beagle::GP::BatchT.
 *  \tparam E Scalar ephemeral class it extends: a subclass of
 *    Beagle::GP::EphemeralT on a Beagle::WrapperT (Beagle::GP::EphemeralDouble
 *    by default), constructible from a value handle and a name.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *  \ingroup BatchGP
 *
 *  The constant of a batch tree is the same number on every fitness case, so it
 *  is a scalar ephemeral of class \p E in all but its type: the draw is that of
 *  E::generate(), the value is held and written in XML as \p E does
 *  (`<E value="0.57033052993938327"/>`), and an ephemeral mutation operator of
 *  \p E (Beagle::GP::MutationEphemeralDoubleOp for the default) finds and
 *  replaces it, since it is an \p E. Only two things change: with RTTI, the
 *  value has type \p B, and execute() copies the value into every lane of the
 *  result (a broadcast). A tree of batch primitives and one of scalar
 *  primitives with the same names and draws are therefore the same tree, with
 *  the same XML.
 *
 *  generate() calls E::generate() for the draw and keeps the value it drew,
 *  which allocates the scalar constant that E::generate() returns in addition
 *  to the batch one; this happens when a node is created, not during
 *  evaluation.
 *
 *  \par Threading
 *  As Beagle::GP::EphemeralT: a constant is only read during execution.
 *
 *  \sa Beagle::GP::EphemeralT, Beagle::GP::EphemeralDouble, Beagle::GP::BatchT
 */
template <class B, class E = GP::EphemeralDouble>
class EphemeralBatchT : public E
{

	static_assert(BatchTraits<B>::IsBatch && !BatchTraits<B>::IsBitBatch,
	              "GP::EphemeralBatchT broadcasts to a GP::BatchT");

public:

	//! GP::EphemeralBatchT allocator type.
	typedef AllocatorT<EphemeralBatchT<B, E>, typename E::Alloc>
		Alloc;
	//! GP::EphemeralBatchT handle type.
	typedef PointerT<EphemeralBatchT<B, E>, typename E::Handle>
		Handle;
	//! GP::EphemeralBatchT bag type.
	typedef ContainerT<EphemeralBatchT<B, E>, typename E::Bag>
		Bag;

	/*!
	 *  \brief Constructs a generator or a constant.
	 *  \param inValue Value of the constant; NULL (the default) makes a generator
	 *    (see Beagle::GP::EphemeralT). The handle is kept, not copied.
	 *  \param inName Name of the primitive, used in primitive sets and as XML tag.
	 */
	explicit EphemeralBatchT(typename E::Value::Handle inValue = NULL, std::string inName = "E") :
		E(inValue, inName)
	{ }

	//! Destructor.
	virtual ~EphemeralBatchT()
	{ }

	/*!
	 *  \brief Draws a value as E::generate() does and returns a new constant holding it.
	 *  \param inName Name to give the new instance.
	 *  \param ioContext Evolutionary context; its randomizer is used by E::generate().
	 *  \return Handle to a new EphemeralBatchT in the constant state.
	 */
	virtual GP::Primitive::Handle generate(std::string inName, GP::Context& ioContext)
	{
		Beagle_StackTraceBeginM();
		GP::Primitive::Handle     lScalar = E::generate(inName, ioContext);
		typename E::Value::Handle lValue = new typename E::Value;
		lScalar->getValue(*lValue);
		return new EphemeralBatchT<B, E>(lValue, inName);
		Beagle_StackTraceEndM();
	}

#ifdef BEAGLE_HAVE_RTTI
	/*!
	 *  \brief Returns the type of the value (strongly typed GP).
	 *  \param ioContext Unused.
	 *  \return The type_info of \p B.
	 */
	virtual const std::type_info* getReturnType([[maybe_unused]] GP::Context& ioContext) const
	{
		Beagle_StackTraceBeginM();
		return &typeid(B);
		Beagle_StackTraceEndM();
	}
#endif // BEAGLE_HAVE_RTTI

	/*!
	 *  \brief Copies the value of the constant into every lane of the result.
	 *  \param outDatum Receives the value; it must be a \p B.
	 *  \param ioContext Context of the interpretation; not used.
	 *  \throw Beagle::InternalException If the instance is a generator (no value).
	 */
	virtual void execute(GP::Datum& outDatum, [[maybe_unused]] GP::Context& ioContext)
	{
		Beagle_StackTraceBeginM();
		if(!this->mValue) throw Beagle_InternalExceptionM("Could not execute as the constant value is missing!");
		B& lResult = castObjectT<B&>(outDatum);
		lResult.fill(static_cast<typename BatchTraits<B>::Value>(this->mValue->getWrappedValue()));
		Beagle_StackTraceEndM();
	}
};

}
}

#endif // Beagle_GP_EphemeralBatchT_hpp
