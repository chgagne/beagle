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
 *  \file   Beagle/GP/IfThenElseT.hpp
 *  \brief  Definition and implementation of the class template GP::IfThenElseT.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares and implements Beagle::GP::IfThenElseT, the comparing if-then-else
 *  primitive of four arguments.
 */


#ifndef Beagle_GP_IfThenElseT_hpp
#define Beagle_GP_IfThenElseT_hpp

#include "Beagle/GP/Primitive.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \class IfThenElseT Beagle/GP/IfThenElseT.hpp "Beagle/GP/IfThenElseT.hpp"
 *  \brief Comparing conditional of four arguments: `IFTE(a, b, c, d)` is \e c if
 *    `cond(a, b)` holds, \e d otherwise.
 *  \tparam ProcessedType Type of the four arguments and of the value, a
 *    default-constructible, assignable Beagle::Object (for example
 *    Beagle::Double).
 *  \tparam ConditionType Binary predicate on two \p ProcessedType values, a
 *    default-constructible type with `bool operator()(const ProcessedType&,
 *    const ProcessedType&)`; `std::less<ProcessedType>` by default, so that the
 *    condition is \f$a < b\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *
 *  A primitive of four arguments, named `IFTE` by default. Execution evaluates
 *  the first two children \e a and \e b, then evaluates **only one** of the last
 *  two: the third child if the condition on (\e a, \e b) holds, the fourth
 *  otherwise. The branch not taken is not executed: its side effects, if its
 *  primitives have any, do not happen, and its nodes are not counted in the
 *  executed nodes (Beagle::GP::MaxNodesExecutionException). With the default
 *  predicate:
 *  \f[
 *    \mathrm{IFTE}(a, b, c, d) = \left\{ \begin{array}{ll}
 *      c & \mbox{if } a < b, \\
 *      d & \mbox{otherwise.}
 *    \end{array} \right.
 *  \f]
 *  With RTTI, the four arguments and the value are of type \p ProcessedType. The
 *  primitive super set predefines `IFTE` (Beagle::Double), `IFTEI`
 *  (Beagle::Int) and `IFTEB` (Beagle::Bool, compared with `operator<` of the
 *  wrapper). The default deparse() of Beagle::GP::Primitive writes it as
 *  `IFTE(a,b,c,d)`.
 *
 *  \sa Beagle::GP::Primitive
 */
template <class ProcessedType, class ConditionType = std::less<ProcessedType>>
class IfThenElseT : public GP::Primitive
{

public:

	//! GP::IfThenElseT allocator type.
	typedef AllocatorT<IfThenElseT<ProcessedType, ConditionType>, GP::Primitive::Alloc>
		Alloc;
	//! GP::IfThenElseT handle type.
	typedef PointerT<IfThenElseT<ProcessedType, ConditionType>, GP::Primitive::Handle>
		Handle;
	//! GP::IfThenElseT bag type.
	typedef ContainerT<IfThenElseT<ProcessedType, ConditionType>, GP::Primitive::Bag>
		Bag;

	explicit IfThenElseT(std::string inName = "IFTE");
	//! Destructor.
	virtual ~IfThenElseT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

} // namespace GP
} // namespace Beagle


/*!
 *  \brief Constructs an if-then-else primitive of four arguments.
 *  \param inName Name of the primitive.
 */
template <class ProcessedType, class ConditionType>
Beagle::GP::IfThenElseT<ProcessedType, ConditionType>::IfThenElseT(std::string inName) :
	Beagle::GP::Primitive(4, inName)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument (strongly typed GP).
 *  \param inN Index of the argument, 0 to 3 (checked in Debug builds only).
 *  \param ioContext Evolutionary context; not used.
 *  \return The type_info of \p ProcessedType, for every argument.
 */
template <class ProcessedType, class ConditionType>
const std::type_info*
Beagle::GP::IfThenElseT<ProcessedType, ConditionType>::getArgType([[maybe_unused]] unsigned int inN,
                                                                  Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < 4);
	return &typeid(ProcessedType);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Evolutionary context; not used.
 *  \return The type_info of \p ProcessedType.
 */
template <class ProcessedType, class ConditionType>
const std::type_info*
Beagle::GP::IfThenElseT<ProcessedType, ConditionType>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(ProcessedType);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Evaluates the condition on the first two children, then only the chosen branch.
 *  \param outResult Receives the value of the third or fourth child; it must be a
 *    \p ProcessedType. It also holds the first child's value while the
 *    condition is tested.
 *  \param ioContext Context of the interpretation, set to this node.
 *
 *  See the class description.
 */
template <class ProcessedType, class ConditionType>
void Beagle::GP::IfThenElseT<ProcessedType, ConditionType>::execute(Beagle::GP::Datum&   outResult,
                                                                    Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	ProcessedType& lResult = castObjectT<ProcessedType&>(outResult);
	ProcessedType  lArg2;
	ConditionType  lCondition;
	get1stArgument(lResult, ioContext);
	get2ndArgument(lArg2, ioContext);
	if(lCondition(lResult, lArg2))
		getArgument(2, lResult, ioContext);
	else
		getArgument(3, lResult, ioContext);
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_IfThenElseT_hpp
