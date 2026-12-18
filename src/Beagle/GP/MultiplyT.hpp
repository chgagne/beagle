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
 *  \file   Beagle/GP/MultiplyT.hpp
 *  \brief  Definition and implementation of the class template GP::MultiplyT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::MultiplyT, the multiplication primitive, and its Double
 *  form Beagle::GP::Multiply.
 */

#ifndef Beagle_GP_MultiplyT_hpp
#define Beagle_GP_MultiplyT_hpp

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
 *  \class MultiplyT Beagle/GP/MultiplyT.hpp "Beagle/GP/MultiplyT.hpp"
 *  \brief Multiplication of two values: \f$a \times b\f$.
 *  \tparam T Type of the values, a default-constructible Beagle::Object with
 *    `operator*=` (for example Beagle::Double or Beagle::Int).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of two arguments, named `MUL` by default. It evaluates its first
 *  child into the result, its second child into a temporary, and multiplies the
 *  first by the second. With RTTI, both arguments and the value are of type
 *  \p T. deparse() writes `(a*b)`. The primitive super set predefines `MUL` on
 *  Double values and `MULI` on Int values.
 *
 *  \sa Beagle::GP::Multiply, Beagle::GP::DivideT
 */
template <class T>
class MultiplyT : public Primitive
{

public:

	//! GP::MultiplyT allocator type.
	typedef AllocatorT<MultiplyT<T>, Primitive::Alloc>
		Alloc;
	//! GP::MultiplyT handle type.
	typedef PointerT<MultiplyT<T>, Primitive::Handle>
		Handle;
	//! GP::MultiplyT bag type.
	typedef ContainerT<MultiplyT<T>, Primitive::Bag>
		Bag;

	explicit MultiplyT(std::string inName = "MUL");
	//! Destructor.
	virtual ~MultiplyT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string deparse(std::vector<std::string>& lSubTrees) const;
	virtual void        execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext);
};


/*!
 *  \brief Multiplication of Double values, named `MUL`.
 */
typedef MultiplyT<Double>
	Multiply;

}
}


/*!
 *  \brief Constructs a multiplication primitive of two arguments.
 *  \param inName Name of the primitive.
 */
template <class T>
Beagle::GP::MultiplyT<T>::MultiplyT(std::string inName) :
	Beagle::GP::Primitive(2, inName)
{ }


/*!
 *  \brief Writes the multiplication as an infix expression.
 *  \param lSubTrees Expressions of the two children.
 *  \return `(` first `*` second `)`, for example `(X*0.5)`.
 */
template <class T>
std::string Beagle::GP::MultiplyT<T>::deparse(std::vector<std::string>& lSubTrees) const
{
	Beagle_AssertM(getNumberArguments() == 2);
	Beagle_AssertM(lSubTrees.size() == 2);
	std::ostringstream lOSS;
	lOSS << "(" << lSubTrees[0] << "*" << lSubTrees[1] << ")";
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
const std::type_info* Beagle::GP::MultiplyT<T>::getArgType([[maybe_unused]] unsigned int inN,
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
const std::type_info* Beagle::GP::MultiplyT<T>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(T);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Computes the product of the two children.
 *  \param outResult Receives the product; it must be a \p T.
 *  \param ioContext Context of the interpretation, set to this node.
 */
template <class T>
void Beagle::GP::MultiplyT<T>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	T& lResult = castObjectT<T&>(outResult);
	T  lArg2;
	get1stArgument(lResult, ioContext);
	get2ndArgument(lArg2, ioContext);
	lResult *= lArg2;
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_MultiplyT_hpp
