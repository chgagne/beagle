/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/AbsT.hpp
 *  \brief  Definition and implementation of the class template GP::AbsT.
 *  \author Matthew Walker
 *
 *  Declares Beagle::GP::AbsT, the absolute value primitive.
 */

#ifndef Beagle_GP_AbsT_hpp
#define Beagle_GP_AbsT_hpp

#include <cmath>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Bool.hpp"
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
 *  \class AbsT Beagle/GP/AbsT.hpp "Beagle/GP/AbsT.hpp"
 *  \brief Absolute value of one value: \f$|a|\f$.
 *  \tparam T Type of the value, a default-constructible Beagle::Object for which a
 *    function `Beagle::absolute(const T&)` exists (Beagle::Double, Beagle::Float,
 *    Beagle::Int, Beagle::Long, Beagle::Short).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of one argument, named `ABS` by default. The primitive super set
 *  predefines `ABS` on Double values and `ABSI` on Int values. With RTTI, the
 *  argument and the value are of type \p T. deparse() is not implemented and
 *  throws, so Beagle::GP::Tree::deparse() fails on a tree that holds it.
 */
template <class T>
class AbsT : public GP::Primitive
{

public:

	//! GP::AbsT allocator type.
	typedef AllocatorT<AbsT<T>, GP::Primitive::Alloc>
		Alloc;
	//! GP::AbsT handle type.
	typedef PointerT<AbsT<T>, GP::Primitive::Handle>
		Handle;
	//! GP::AbsT bag type.
	typedef ContainerT<AbsT<T>, GP::Primitive::Bag>
		Bag;

	explicit AbsT(std::string inName = "ABS");
	//! Destructor.
	virtual ~AbsT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string deparse(std::vector<std::string>& lSubTrees) const;
	virtual void        execute(GP::Datum& outResult, GP::Context& ioContext);
};

} // end of namespace GP
} // end of namespace Beagle


/*!
 *  \brief Constructs an absolute value primitive of one argument.
 *  \param inName Name of the primitive.
 */
template <class T>
Beagle::GP::AbsT<T>::AbsT(std::string inName) :
	Beagle::GP::Primitive(1, inName)
{ }


/*!
 *  \brief Not implemented for this primitive.
 *  \param lSubTrees Unused.
 *  \return Never returns.
 *  \throw Beagle::InternalException Always.
 */
template <class T>
std::string Beagle::GP::AbsT<T>::deparse(std::vector<std::string>& /*lSubTrees*/) const
{
	throw Beagle_UndefinedMethodInternalExceptionM("deparse", "GP::AbsT<T>", getName());
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of the argument (strongly typed GP).
 *  \param inN Index of the argument, 0 (checked in Debug builds only).
 *  \param ioContext Unused.
 *  \return The type_info of \p T.
 */
template <class T>
const std::type_info* Beagle::GP::AbsT<T>::getArgType([[maybe_unused]] unsigned int inN,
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
template <class T>
const std::type_info* Beagle::GP::AbsT<T>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(T);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Computes the absolute value of the child.
 *  \param outResult Receives the absolute value; it must be a \p T.
 *  \param ioContext Context of the interpretation, set to this node.
 */
template <class T>
void Beagle::GP::AbsT<T>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	T& lResult = castObjectT<T&>(outResult);
	get1stArgument(lResult, ioContext);
	lResult = Beagle::absolute(lResult);
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_AbsT_hpp
