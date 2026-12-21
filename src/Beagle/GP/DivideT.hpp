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
 *  \file   Beagle/GP/DivideT.hpp
 *  \brief  Definition and implementation of the class template GP::DivideT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::DivideT, the protected division primitive, and its Double
 *  form Beagle::GP::Divide.
 */

#ifndef Beagle_GP_DivideT_hpp
#define Beagle_GP_DivideT_hpp

#include <cmath>
#include <string>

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
 *  \class DivideT Beagle/GP/DivideT.hpp "Beagle/GP/DivideT.hpp"
 *  \brief Protected division of two values: \f$a / b\f$, or 1 when \f$b\f$ is
 *    near 0.
 *  \tparam T Type of the values, a Beagle::Object constructible from a double,
 *    with `operator/=`, `operator<` and `operator==` (for example Beagle::Double).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of two arguments, named `DIV` by default. Division by zero would
 *  give an infinity or a NaN that spreads through the whole tree, so the division
 *  is protected (Koza, 1992):
 *  \f[
 *    \mathrm{DIV}(a, b) = \left\{ \begin{array}{ll}
 *      1 & \mbox{if } -0.001 < b < 0.001 \mbox{ or } b = 0, \\
 *      a / b & \mbox{otherwise.}
 *    \end{array} \right.
 *  \f]
 *  Both children are always evaluated. The bounds \f$\pm 0.001\f$ are computed
 *  in \p T as \f$\pm 1\f$ divided by 1000. For an integer type they are 0, so only a
 *  denominator of exactly 0 gives 1, and the division truncates. With RTTI, both
 *  arguments and the value are of type \p T. deparse() writes `(a/b)`, without
 *  the protection.
 *
 *  Since 4.1.0, \p T may also be a Beagle::GP::BatchT: the rule is applied to
 *  each lane (see execute()).
 *
 *  The primitive super set predefines `DIV` on Double values only.
 *
 *  \sa Beagle::GP::Divide, Beagle::GP::MultiplyT
 */
template <class T>
class DivideT : public Primitive
{

public:

	//! GP::DivideT allocator type.
	typedef AllocatorT<DivideT<T>, Primitive::Alloc>
		Alloc;
	//! GP::DivideT handle type.
	typedef PointerT<DivideT<T>, Primitive::Handle>
		Handle;
	//! GP::DivideT bag type.
	typedef ContainerT<DivideT<T>, Primitive::Bag>
		Bag;

	explicit DivideT(std::string inName = "DIV");
	//! Destructor.
	virtual ~DivideT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string deparse(std::vector<std::string>& lSubTrees) const;
	virtual void        execute(GP::Datum& outResult, GP::Context& ioContext);
};


/*!
 *  \brief Protected division of Double values, named `DIV`.
 */
typedef DivideT<Double>
	Divide;


/*!
 *  \brief Protected division of one value, the rule of Beagle::GP::DivideT.
 *  \tparam V Type of the values (Beagle::Double for GP::Divide, double for a lane of
 *    a Beagle::GP::BatchDouble).
 *  \param ioNumerator Numerator; receives the quotient, or \p inOne.
 *  \param inDenominator Denominator.
 *  \param inLowerBound Lower bound of the protected interval (-0.001 in \p V).
 *  \param inUpperBound Upper bound of the protected interval (0.001 in \p V).
 *  \param inZero Zero in \p V.
 *  \param inOne One in \p V.
 *  \ingroup MathPrimit
 *
 *  Sets \p ioNumerator to \p inOne if \p inDenominator is strictly between the
 *  bounds or equal to zero, and divides it by \p inDenominator otherwise. The
 *  scalar and the batch forms of Beagle::GP::DivideT both call it, so they share
 *  the guard. Since 4.1.0.
 */
template <class V>
inline void protectedDivide(V&       ioNumerator,
                            const V& inDenominator,
                            const V& inLowerBound,
                            const V& inUpperBound,
                            const V& inZero,
                            const V& inOne)
{
	if(((inDenominator < inUpperBound) && (inLowerBound < inDenominator)) || (inDenominator == inZero))
		ioNumerator = inOne;
	else
		ioNumerator /= inDenominator;
}

}
}


/*!
 *  \brief Constructs a protected division primitive of two arguments.
 *  \param inName Name of the primitive.
 */
template <class T>
Beagle::GP::DivideT<T>::DivideT(std::string inName) :
	Beagle::GP::Primitive(2, inName)
{ }


/*!
 *  \brief Writes the division as an infix expression.
 *  \param lSubTrees Expressions of the two children.
 *  \return `(` first `/` second `)`. The protection against small denominators is
 *    not written.
 */
template <class T>
std::string Beagle::GP::DivideT<T>::deparse(std::vector<std::string>& lSubTrees) const
{
	Beagle_AssertM(getNumberArguments() == 2);
	Beagle_AssertM(lSubTrees.size() == 2);
	std::ostringstream lOSS;
	lOSS << "(" << lSubTrees[0] << "/" << lSubTrees[1] << ")";
	return lOSS.str();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument (strongly typed GP).
 *  \param inN Index of the argument, 0 or 1 (checked in Debug builds only).
 *  \param ioContext Unused.
 *  \return The type_info of \p T.
 */
template <class T>
const std::type_info* Beagle::GP::DivideT<T>::getArgType([[maybe_unused]] unsigned int inN,
                                                         Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < 2);
	return &typeid(T);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Unused.
 *  \return The type_info of \p T.
 */
template <class T>
const std::type_info* Beagle::GP::DivideT<T>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(T);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Computes the protected quotient of the two children (see the class
 *    description).
 *  \param outResult Receives the quotient, or 1; it must be a \p T.
 *  \param ioContext Context of the interpretation, set to this node.
 *
 *  Both children are evaluated, then protectedDivide() applies the rule. For a
 *  Beagle::GP::BatchT (since 4.1.0), it applies it to each lane, with the bounds
 *  computed in the element type, so each lane gets the value DivideT on the
 *  scalar type computes for that case.
 */
template <class T>
void Beagle::GP::DivideT<T>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	T& lResult = castObjectT<T&>(outResult);
	T  lArg2;
	get1stArgument(lResult, ioContext);
	get2ndArgument(lArg2, ioContext);
	if constexpr(BatchTraits<T>::IsBatch) {
		static_assert(!BatchTraits<T>::IsBitBatch, "GP::DivideT does not apply to Boolean batches");
		typedef typename BatchTraits<T>::Value V;
		const V                                lUpperBound = V(1.0) / V(1000.0);
		const V                                lLowerBound = V(-1.0) / V(1000.0);
		const V                                lZero(0.0);
		const V                                lOne(1.0);
		for(unsigned int k = 0; k < BatchTraits<T>::Width; ++k)
			protectedDivide(lResult[k], lArg2[k], lLowerBound, lUpperBound, lZero, lOne);
	} else {
		// The bounds +/-0.001 are computed with operator/=, so that an integer T has no
		// conversion of 0.001 to 0; they are then 0, and the test on zero keeps the
		// division protected. The constants are built once, at the first execution
		// (thread-safe initialization of function-local statics), with the same
		// values and operations as when they were built at each execution.
		static const T lUpperBound = []() {
			T lBound(1.0);
			lBound /= T(1000.0);
			return lBound;
		}();
		static const T lLowerBound = []() {
			T lBound(-1.0);
			lBound /= T(1000.0);
			return lBound;
		}();
		static const T lZero(0.0);
		static const T lOne(1.0);
		protectedDivide(lResult, lArg2, lLowerBound, lUpperBound, lZero, lOne);
	}
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_DivideT_hpp
