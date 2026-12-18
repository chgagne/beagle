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
 *  \file   Beagle/GP/TokenT.hpp
 *  \brief  Definition and implementation of the class template GP::TokenT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::TokenT, the terminal that returns a value set by the program.
 *  Also defines the documentation group FunctPrimit.
 */

/*!
 *  \defgroup FunctPrimit Functional GP Primitives
 *  \ingroup Primit
 *  \brief Terminals that hold values, random constants, and the primitives that make
 *    a tree call another one.
 *
 *  These primitives compute nothing themselves; they give trees access to data and
 *  to the other trees of the individual.
 *
 *  Beagle::GP::TokenT is a terminal whose value is set by the program: the problem
 *  variables (`X` in symbreg, the inputs of parity and multiplexer), which the
 *  evaluation operator sets before interpreting the tree for each fitness case,
 *  and named constants. Beagle::GP::EphemeralT and Beagle::GP::EphemeralDouble are
 *  ephemeral random constants (Koza, 1992): the primitive in the set is a
 *  generator, and each node created from it receives its own instance with a value
 *  drawn at creation, written in the node's XML.
 *
 *  Automatically defined functions (ADFs) let the main tree call the other trees
 *  of the individual as functions. Beagle::GP::Invoker is the base of the calling
 *  primitives, and Beagle::GP::ADF calls a tree of the same individual; inside the
 *  called tree, the generic arguments Beagle::GP::Argument and Beagle::GP::ArgumentT
 *  return the values of the caller's children. Each of these is a generator: the
 *  instance in a node knows which tree it calls or which argument it reads.
 */

#ifndef Beagle_GP_TokenT_hpp
#define Beagle_GP_TokenT_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/PerThreadT.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif // BEAGLE_HAVE_OPENMP


namespace Beagle
{
namespace GP
{

/*!
 *  \class TokenT Beagle/GP/TokenT.hpp "Beagle/GP/TokenT.hpp"
 *  \brief Terminal that returns a value held by the primitive: a problem variable or a
 *    named constant.
 *  \tparam T Type of the value, a copyable Beagle::Object (Beagle::Double,
 *    Beagle::Bool, Beagle::Int...).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *
 *  A primitive of no argument. Executing it copies its value into the result. The
 *  value is shared by all the nodes holding the token, since giveReference()
 *  returns the primitive itself. A program uses it in two ways:
 *  - **Variables.** The program inserts one token per input, for example
 *    `new GP::TokenT<Double>("X")`. For each fitness case, the evaluation operator
 *    sets the value by name with Beagle::GP::EvaluationOp::setValue(), which calls
 *    setValue() on the primitive of that name in every primitive set, and then
 *    interprets the tree.
 *  - **Constants.** A token built with a value, such as
 *    `GP::TokenT<Double>("Pi", Double(M_PI))`, keeps it.
 *
 *  \par Threading
 *  Under OpenMP, the individuals of a deme are evaluated in parallel, each thread
 *  setting the variables for its own fitness cases. The value is therefore held
 *  per thread in a Beagle::PerThreadT: execute(), getValue() and getToken()
 *  use the calling thread's value. setToken() and setValue() write only the calling
 *  thread's value inside a parallel region, and every thread's value outside one,
 *  so that a value set before the evaluation (a constant) is seen by all threads.
 *  setNumberOfThreads(), called by Beagle::GP::EvaluationOp through the super set
 *  before each evaluation, resizes the per-thread storage; new slots copy the
 *  value of slot 0.
 *
 *  \par XML
 *  A node is written as an empty element named after the token, `<X/>`; the value
 *  is not written.
 *
 *  \sa Beagle::GP::EphemeralT, Beagle::GP::EvaluationOp, Beagle::PerThreadT
 */
template <class T>
class TokenT : public Primitive
{

public:

	//! GP::TokenT allocator type.
	typedef AllocatorT<TokenT<T>, Primitive::Alloc>
		Alloc;
	//! GP::TokenT handle type.
	typedef PointerT<TokenT<T>, Primitive::Handle>
		Handle;
	//! GP::TokenT bag type.
	typedef ContainerT<TokenT<T>, Primitive::Bag>
		Bag;

	explicit TokenT(std::string inName = "TOKEN");
	explicit TokenT(std::string inName, const T& inToken);
	//! Destructor.
	virtual ~TokenT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string deparse(std::vector<std::string>& lSubTrees) const;
	virtual void        getValue(Object& outValue);
	virtual void        execute(GP::Datum& outResult, GP::Context& ioContext);
	virtual bool        haveValue() const;
	virtual void        setNumberOfThreads(unsigned int inCount);
	virtual void        setValue(const Object& inValue);

	/*!
	 *  \brief Returns the calling thread's value (const version).
	 *  \return The value.
	 */
	inline const T& getToken() const
	{
		Beagle_StackTraceBeginM();
		return mToken.local();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the calling thread's value.
	 *  \return The value, which may be changed in place (for this thread only).
	 */
	inline T& getToken()
	{
		Beagle_StackTraceBeginM();
		return mToken.local();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the value of the token.
	 *  \param inToken New value.
	 *
	 *  Inside a parallel region only the calling thread's value is written. Outside, every
	 *  thread's value is written, so a serial update is seen by all threads afterwards.
	 */
	inline void setToken(const T& inToken)
	{
		Beagle_StackTraceBeginM();
#ifdef BEAGLE_HAVE_OPENMP
		if(omp_in_parallel())
			mToken.local() = inToken;
		else
			mToken.setAll(inToken);
#else // BEAGLE_HAVE_OPENMP
		mToken.local() = inToken;
#endif // BEAGLE_HAVE_OPENMP
		Beagle_StackTraceEndM();
	}

protected:

	PerThreadT<T> mToken;  //!< Value of the token, one slot per thread (see the class description).
};

}
}


/*!
 *  \brief Constructs a token whose value is a default-constructed \p T.
 *  \param inName Name of the token, as in the primitive sets and the XML of trees.
 */
template <class T>
Beagle::GP::TokenT<T>::TokenT(std::string inName) :
	Beagle::GP::Primitive(0, inName)
{ }


/*!
 *  \brief Constructs a token with an initial value.
 *  \param inName Name of the token, as in the primitive sets and the XML of trees.
 *  \param inToken Initial value, copied to every thread's slot when
 *    setNumberOfThreads() adds slots.
 */
template <class T>
Beagle::GP::TokenT<T>::TokenT(std::string inName, const T& inToken) :
	Beagle::GP::Primitive(0, inName),
	mToken(inToken)
{ }


/*!
 *  \brief Writes the token in an expression as its name.
 *  \param lSubTrees Unused (a token has no child).
 *  \return The token's name, for example `X`: the expression shows the variable,
 *    not the value it held last.
 */
template <class T>
std::string Beagle::GP::TokenT<T>::deparse(std::vector<std::string>& /*lSubTrees*/) const
{
	return getName();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Unused.
 *  \return The type_info of \p T.
 */
template <class T>
const std::type_info* Beagle::GP::TokenT<T>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(T);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Copies the calling thread's value.
 *  \param outValue Receives the value; it must be a \p T.
 */
template <class T>
void Beagle::GP::TokenT<T>::getValue(Beagle::Object& outValue)
{
	Beagle_StackTraceBeginM();
	T& lValueT = castObjectT<T&>(outValue);
	lValueT = mToken.local();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Copies the calling thread's value into the result.
 *  \param outResult Receives the value; it must be a \p T.
 *  \param ioContext Unused.
 */
template <class T>
void Beagle::GP::TokenT<T>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	T& lResult = castObjectT<T&>(outResult);
	lResult = mToken.local();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells that the token holds a value (getValue() and setValue() work).
 *  \return True.
 */
template <class T>
bool Beagle::GP::TokenT<T>::haveValue() const
{
	Beagle_StackTraceBeginM();
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the number of threads that will execute this token.
 *  \param inCount Number of threads of the coming parallel evaluations.
 *
 *  New slots copy the value of slot 0. Call only outside parallel regions.
 */
template <class T>
void Beagle::GP::TokenT<T>::setNumberOfThreads(unsigned int inCount)
{
	Beagle_StackTraceBeginM();
	mToken.resize(inCount);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the value of the token.
 *  \param inValue New value; it must be a \p T.
 *
 *  Same rule as setToken(): all threads' values outside a parallel region, the calling
 *  thread's value inside one.
 */
template <class T>
void Beagle::GP::TokenT<T>::setValue(const Beagle::Object& inValue)
{
	Beagle_StackTraceBeginM();
	const T& lValueT = castObjectT<const T&>(inValue);
	setToken(lValueT);
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_TokenT_hpp
