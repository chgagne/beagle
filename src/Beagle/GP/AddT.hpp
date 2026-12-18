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
 *  \file   Beagle/GP/AddT.hpp
 *  \brief  Definition and implementation of the class template GP::AddT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::AddT, the addition primitive, and its Double form
 *  Beagle::GP::Add. Also defines the documentation group MathPrimit.
 */

/*!
 *  \defgroup MathPrimit Mathematical GP Primitives
 *  \ingroup Primit
 *  \brief Arithmetic and elementary functions, for symbolic regression and other
 *    numerical problems.
 *
 *  The group holds the arithmetic primitives, templated on the value type
 *  (Beagle::GP::AddT, Beagle::GP::SubtractT, Beagle::GP::MultiplyT,
 *  Beagle::GP::DivideT, Beagle::GP::AbsT), and the functions of one Double
 *  argument (Beagle::GP::Sin, Beagle::GP::Cos, Beagle::GP::Exp, Beagle::GP::Log).
 *  Each primitive evaluates its children with Beagle::GP::Primitive::getArgument()
 *  and its relatives and computes its value in place, in the result object it is
 *  given. Division, logarithm and exponential are protected (Koza, 1992): where
 *  the plain operation would give an infinity or a NaN, or overflow (a
 *  denominator near 0, the logarithm of a value near 0, the exponential of 80 or
 *  more), they return 1; the logarithm is taken of the absolute value.
 *
 *  The primitive super set (Beagle::GP::PrimitiveSuperSet) predefines them by name,
 *  for primitive sets read from a configuration file: `ADD`, `SUB`, `MUL`, `DIV`,
 *  `ABS`, `SIN`, `COS`, `EXP`, `LOG` on Double values, and `ADDI`, `SUBI`, `MULI`,
 *  `ABSI` on Int values. With RTTI, each primitive declares the types of its
 *  arguments and value for strongly typed GP.
 */

#ifndef Beagle_GP_AddT_hpp
#define Beagle_GP_AddT_hpp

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

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \class AddT Beagle/GP/AddT.hpp "Beagle/GP/AddT.hpp"
 *  \brief Addition of two values: \f$a + b\f$.
 *  \tparam T Type of the values, a default-constructible Beagle::Object with
 *    `operator+=` (for example Beagle::Double or Beagle::Int).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of two arguments, named `ADD` by default. It evaluates its first
 *  child into the result, its second child into a temporary, and adds the
 *  second to the first. With RTTI, both arguments and the value are of type
 *  \p T. deparse() writes `(a+b)`.
 *
 *  \sa Beagle::GP::Add, Beagle::GP::SubtractT
 */
template <class T>
class AddT : public Primitive
{

public:

	//! GP::AddT allocator type.
	typedef AllocatorT<AddT<T>, Primitive::Alloc>
		Alloc;
	//! GP::AddT handle type.
	typedef PointerT<AddT<T>, Primitive::Handle>
		Handle;
	//! GP::AddT bag type.
	typedef ContainerT<AddT<T>, Primitive::Bag>
		Bag;

	explicit AddT(std::string inName = "ADD");
	//! Destructor.
	virtual ~AddT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string deparse(std::vector<std::string>& lSubTrees) const;
	virtual void        execute(GP::Datum& outResult, GP::Context& ioContext);
};


/*!
 *  \brief Addition of Double values, named `ADD`.
 */
typedef AddT<Double>
	Add;

}
}


/*!
 *  \brief Constructs an addition primitive of two arguments.
 *  \param inName Name of the primitive.
 */
template <class T>
Beagle::GP::AddT<T>::AddT(std::string inName) :
	Beagle::GP::Primitive(2, inName)
{ }


/*!
 *  \brief Writes the addition as an infix expression.
 *  \param lSubTrees Expressions of the two children.
 *  \return `(` first `+` second `)`, for example `(X+0.5)`.
 */
template <class T>
std::string Beagle::GP::AddT<T>::deparse(std::vector<std::string>& lSubTrees) const
{
	Beagle_AssertM(getNumberArguments() == 2);
	Beagle_AssertM(lSubTrees.size() == 2);
	std::ostringstream lOSS;
	lOSS << "(" << lSubTrees[0] << "+" << lSubTrees[1] << ")";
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
const std::type_info* Beagle::GP::AddT<T>::getArgType([[maybe_unused]] unsigned int inN,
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
const std::type_info* Beagle::GP::AddT<T>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(T);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Computes the sum of the two children.
 *  \param outResult Receives the sum; it must be a \p T.
 *  \param ioContext Context of the interpretation, set to this node.
 */
template <class T>
void Beagle::GP::AddT<T>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	T& lResult = castObjectT<T&>(outResult);
	get1stArgument(lResult, ioContext);
	T lArg2;
	get2ndArgument(lArg2, ioContext);
	lResult += lArg2;
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_AddT_hpp
