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
 *  \file   Beagle/GP/UnaryMathT.hpp
 *  \brief  Definition and implementation of the class template GP::UnaryMathT and
 *    of the functions it applies.
 *  \author Christian Gagne
 *
 *  Declares the functions of one value used by the unary math primitives
 *  (Beagle::GP::SinFunction, Beagle::GP::CosFunction, Beagle::GP::ExpFunction,
 *  Beagle::GP::LogFunction), the primitive Beagle::GP::UnaryMathT that applies
 *  one of them to a scalar or to every lane of a batch, and its forms
 *  Beagle::GP::SinT, Beagle::GP::CosT, Beagle::GP::ExpT and Beagle::GP::LogT.
 *  Since 4.1.0.
 */

#ifndef Beagle_GP_UnaryMathT_hpp
#define Beagle_GP_UnaryMathT_hpp

#include <cmath>
#include <string>
#include <type_traits>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"
#include "Beagle/GP/BatchT.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \brief Sine of one value, the function of Beagle::GP::Sin and Beagle::GP::SinT.
 *  \ingroup MathPrimit
 *  \ingroup BatchGP
 */
struct SinFunction
{
	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `SIN`.
	 */
	static const char* getDefaultName()
	{
		return "SIN";
	}

	/*!
	 *  \brief Computes the sine.
	 *  \param inX Argument, in radians.
	 *  \return std::sin(\p inX).
	 */
	static inline double apply(double inX)
	{
		return std::sin(inX);
	}
};


/*!
 *  \brief Cosine of one value, the function of Beagle::GP::Cos and Beagle::GP::CosT.
 *  \ingroup MathPrimit
 *  \ingroup BatchGP
 */
struct CosFunction
{
	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `COS`.
	 */
	static const char* getDefaultName()
	{
		return "COS";
	}

	/*!
	 *  \brief Computes the cosine.
	 *  \param inX Argument, in radians.
	 *  \return std::cos(\p inX).
	 */
	static inline double apply(double inX)
	{
		return std::cos(inX);
	}
};


/*!
 *  \brief Protected exponential of one value, the function of Beagle::GP::Exp and
 *    Beagle::GP::ExpT.
 *  \ingroup MathPrimit
 *  \ingroup BatchGP
 */
struct ExpFunction
{
	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `EXP`.
	 */
	static const char* getDefaultName()
	{
		return "EXP";
	}

	/*!
	 *  \brief Computes the protected exponential.
	 *  \param inX Argument.
	 *  \return \f$e^x\f$ if \p inX < 80, and 1 otherwise (a NaN argument also gives
	 *    1), so that the value stays below \f$e^{80}\f$ and never overflows.
	 */
	static inline double apply(double inX)
	{
		return (inX < 80.) ? std::exp(inX) : 1.;
	}
};


/*!
 *  \brief Protected logarithm of one value, the function of Beagle::GP::Log and
 *    Beagle::GP::LogT.
 *  \ingroup MathPrimit
 *  \ingroup BatchGP
 */
struct LogFunction
{
	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `LOG`.
	 */
	static const char* getDefaultName()
	{
		return "LOG";
	}

	/*!
	 *  \brief Computes the protected natural logarithm of the absolute value.
	 *  \param inX Argument.
	 *  \return \f$\ln |x|\f$ if \f$|x| > 10^{-6}\f$, and 1 otherwise (a NaN
	 *    argument also gives 1).
	 */
	static inline double apply(double inX)
	{
		return (std::fabs(inX) > 0.000001) ? std::log(std::fabs(inX)) : 1.;
	}
};


/*!
 *  \class UnaryMathT Beagle/GP/UnaryMathT.hpp "Beagle/GP/UnaryMathT.hpp"
 *  \brief Primitive of one argument that applies a function of one value to a
 *    scalar or to each lane of a batch.
 *  \tparam T Datum type: a Beagle::WrapperT of a floating-point type (Beagle::Double)
 *    or a Beagle::GP::BatchT of float or double (the functions compute in double;
 *    a batch of another element type is refused at compile time).
 *  \tparam F Function: a class with `static double apply(double)` and
 *    `static const char* getDefaultName()`, such as Beagle::GP::SinFunction,
 *    Beagle::GP::CosFunction, Beagle::GP::ExpFunction and
 *    Beagle::GP::LogFunction.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *  \ingroup BatchGP
 *
 *  A primitive of one argument, named `F::getDefaultName()` by default. It
 *  evaluates its child into the result and replaces each value \e x by
 *  `F::apply(x)`: one value for a scalar datum, every lane (padding included) for
 *  a batch. The scalar primitives Beagle::GP::Sin, Beagle::GP::Cos,
 *  Beagle::GP::Exp and Beagle::GP::Log apply the same functions, so a lane of
 *  a batch gets the value the scalar primitive computes for that case, guards
 *  included. Use the forms Beagle::GP::SinT, Beagle::GP::CosT,
 *  Beagle::GP::ExpT and Beagle::GP::LogT; with RTTI, the argument and the value
 *  are of type \p T. To add a function, write a class like
 *  Beagle::GP::ExpFunction and instantiate UnaryMathT with it.
 *
 *  \sa Beagle::GP::BatchT, Beagle::GP::PrimitiveSuperSet::addBatchPrimitives()
 */
template <class T, class F>
class UnaryMathT : public Primitive
{

public:

	//! GP::UnaryMathT allocator type.
	typedef AllocatorT<UnaryMathT<T, F>, Primitive::Alloc>
		Alloc;
	//! GP::UnaryMathT handle type.
	typedef PointerT<UnaryMathT<T, F>, Primitive::Handle>
		Handle;
	//! GP::UnaryMathT bag type.
	typedef ContainerT<UnaryMathT<T, F>, Primitive::Bag>
		Bag;

	explicit UnaryMathT(std::string inName = F::getDefaultName());
	//! Destructor.
	virtual ~UnaryMathT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};


/*!
 *  \brief Sine primitive on \p T (a batch or Beagle::Double), named `SIN`.
 *  \tparam T Datum type.
 *  \ingroup BatchGP
 */
template <class T>
using SinT = UnaryMathT<T, SinFunction>;

/*!
 *  \brief Cosine primitive on \p T (a batch or Beagle::Double), named `COS`.
 *  \tparam T Datum type.
 *  \ingroup BatchGP
 */
template <class T>
using CosT = UnaryMathT<T, CosFunction>;

/*!
 *  \brief Protected exponential primitive on \p T (a batch or Beagle::Double), named `EXP`.
 *  \tparam T Datum type.
 *  \ingroup BatchGP
 */
template <class T>
using ExpT = UnaryMathT<T, ExpFunction>;

/*!
 *  \brief Protected logarithm primitive on \p T (a batch or Beagle::Double), named `LOG`.
 *  \tparam T Datum type.
 *  \ingroup BatchGP
 */
template <class T>
using LogT = UnaryMathT<T, LogFunction>;

}
}


/*!
 *  \brief Constructs a primitive of one argument.
 *  \param inName Name of the primitive; `F::getDefaultName()` by default.
 */
template <class T, class F>
Beagle::GP::UnaryMathT<T, F>::UnaryMathT(std::string inName) :
	Beagle::GP::Primitive(1, inName)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of the argument (strongly typed GP).
 *  \param inN Index of the argument, 0 (checked in Debug builds only).
 *  \param ioContext Unused.
 *  \return The type_info of \p T.
 */
template <class T, class F>
const std::type_info* Beagle::GP::UnaryMathT<T, F>::getArgType([[maybe_unused]] unsigned int inN,
                                                               Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < 1);
	return &typeid(T);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Unused.
 *  \return The type_info of \p T.
 */
template <class T, class F>
const std::type_info* Beagle::GP::UnaryMathT<T, F>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(T);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Applies the function to the value of the child.
 *  \param outResult Receives the value; it must be a \p T.
 *  \param ioContext Context of the interpretation, set to this node.
 *
 *  For a batch, the function is applied to every lane, padding included.
 */
template <class T, class F>
void Beagle::GP::UnaryMathT<T, F>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	T& lResult = castObjectT<T&>(outResult);
	get1stArgument(lResult, ioContext);
	if constexpr(BatchTraits<T>::IsBatch) {
		static_assert(!BatchTraits<T>::IsBitBatch, "GP::UnaryMathT does not apply to Boolean batches");
		typedef typename BatchTraits<T>::Value Value;
		static_assert(std::is_same<Value, double>::value || std::is_same<Value, float>::value,
		              "GP::UnaryMathT applies double functions: batches of float or double only");
		for(unsigned int k = 0; k < BatchTraits<T>::Width; ++k) lResult[k] = F::apply(lResult[k]);
	} else {
		lResult = F::apply(lResult.getWrappedValue());
	}
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_UnaryMathT_hpp
