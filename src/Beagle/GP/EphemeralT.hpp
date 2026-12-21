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
 *  \file   Beagle/GP/EphemeralT.hpp
 *  \brief  Definition and implementation of the class template GP::EphemeralT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares and implements Beagle::GP::EphemeralT, the base of the ephemeral
 *  random constant primitives.
 */

#ifndef Beagle_GP_EphemeralT_hpp
#define Beagle_GP_EphemeralT_hpp

#include <string>
#include <vector>

#include "Beagle/Core/XML.hpp"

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
 *  \class EphemeralT Beagle/GP/EphemeralT.hpp "Beagle/GP/EphemeralT.hpp"
 *  \brief Base of the ephemeral random constants: a terminal whose value is drawn
 *    when the node is created.
 *  \tparam T Type of the value, a Beagle::Object with a `Handle` typedef,
 *    assignable, and readable and writable in XML (for example Beagle::Double).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *
 *  An ephemeral random constant (Koza, 1992) is a terminal (no argument) whose
 *  value is drawn once, when an operator puts the node in a tree, and then stays
 *  with the node. EphemeralT implements everything but the draw: a subclass
 *  defines generate(), which draws a value and returns a new instance holding
 *  it. Beagle::GP::EphemeralDouble is the one subclass in the library.
 *
 *  \par Generator and constants
 *  An instance is in one of two states, set by the constructor:
 *  - a **generator** has no value (`mValue` is NULL). This is the instance put
 *    in a primitive set. It is never executed: when an initialization or
 *    mutation operator selects it, giveReference() calls generate() and the new
 *    node holds the instance that generate() returns;
 *  - a **constant** holds a value. giveReference() returns the instance itself,
 *    and execute() copies the value into the result.
 *
 *  \par
 *  Copying a tree copies the node handles, so the copies share the constant
 *  instances. Nothing in the library changes the value of a constant in a tree:
 *  Beagle::GP::MutationEphemeralOpT replaces the node by a newly generated
 *  instance instead. setValue() does change the instance it is called on, for
 *  every tree that holds it.
 *
 *  \par XML
 *  A constant is written as an element named after the primitive, with its value
 *  in the attribute `value` (the text that T::write() produces); a generator
 *  writes no attribute:
 *  \code{.xml}
 *  <E value="0.57033052993938327"/>
 *  \endcode
 *  When a tree is read (Beagle::GP::Tree), the generator of the primitive set
 *  gives a new instance, whose value readWithContext() then replaces by the one
 *  read; the randomizer is restored around that draw, so reading does not move
 *  the random stream. An element without `value` makes the node a generator
 *  again, which cannot be executed. deparse() writes the same value text
 *  (Beagle::GP::Tree::deparse()), or the name for a generator.
 *
 *  \par Threading
 *  A constant is only read during execution, so several threads can execute
 *  trees that share it. generate() draws from the system's randomizer, which is
 *  the calling thread's under OpenMP.
 *
 *  \sa Beagle::GP::EphemeralDouble, Beagle::GP::MutationEphemeralOpT,
 *      Beagle::GP::TokenT
 */
template <class T>
class EphemeralT : public Primitive
{

public:

	//! GP::EphemeralT allocator type.
	typedef AbstractAllocT<EphemeralT<T>, Primitive::Alloc>
		Alloc;
	//! GP::EphemeralT handle type.
	typedef PointerT<EphemeralT<T>, Primitive::Handle>
		Handle;
	//! GP::EphemeralT bag type.
	typedef ContainerT<EphemeralT<T>, Primitive::Bag>
		Bag;

	//! Type of the value of a constant (since 4.1.0).
	typedef T Value;

	explicit EphemeralT(typename T::Handle inValue = NULL, std::string inName = "E");
	//! Destructor.
	virtual ~EphemeralT()
	{ }

	/*!
	 *  \brief Draws a value and returns a new constant holding it.
	 *  \param inName Name to give the new instance (giveReference() passes the
	 *    generator's own name).
	 *  \param ioContext Evolutionary context; its randomizer is used for the draw.
	 *  \return Handle to a new instance of the subclass, in the constant state.
	 *
	 *  Implemented by each subclass, which chooses the distribution of the
	 *  values.
	 */
	virtual GP::Primitive::Handle generate(std::string inName, GP::Context& ioContext) = 0;

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string           deparse(std::vector<std::string>& lSubTrees) const;
	virtual void                  getValue(Object& outValue);
	virtual bool                  haveValue() const;
	virtual GP::Primitive::Handle giveReference(unsigned int inNumberArguments, GP::Context& ioContext);
	virtual void                  execute(GP::Datum& outDatum, GP::Context& ioContext);
	virtual void                  readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext);
	virtual void                  setValue(const Object& inValue);
	virtual void                  writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the handle of the value of the constant.
	 *  \return The handle held by the instance (not a copy); NULL for a generator.
	 *
	 *  Since 4.1.0. Beagle::GP::EphemeralBatchT uses it to share the value drawn by
	 *  its scalar base class.
	 */
	inline const typename T::Handle& getValueHandle() const
	{
		return mValue;
	}

protected:
	typename T::Handle mValue;     //!< Value of the constant; NULL for a generator.
};

}
}


/*!
 *  \brief Constructs an ephemeral primitive of no argument.
 *  \param inValue Value of the constant; NULL (the default) makes a generator
 *    (see the class description). The handle is kept, not copied.
 *  \param inName Name of the primitive, used in primitive sets and as XML tag.
 */
template <class T>
Beagle::GP::EphemeralT<T>::EphemeralT(typename T::Handle inValue, std::string inName) :
	Beagle::GP::Primitive(0, inName),
	mValue(inValue)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Evolutionary context; not used.
 *  \return The type_info of \p T.
 */
template <class T>
const std::type_info* Beagle::GP::EphemeralT<T>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(T);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Copies the value of the constant into an object.
 *  \param outValue Receives the value; it must be a \p T.
 *  \throw Beagle::InternalException If the instance is a generator (no value).
 */
template <class T>
void Beagle::GP::EphemeralT<T>::getValue(Beagle::Object& outValue)
{
	Beagle_StackTraceBeginM();
	if(!mValue) throw Beagle_InternalExceptionM("Could not execute as the constant value is missing!");
	T& lValueT = castObjectT<T&>(outValue);
	lValueT = *mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the instance to put in a tree node.
 *  \param inNumberArguments Number of arguments asked by the caller; not used.
 *  \param ioContext Evolutionary context, passed to generate().
 *  \return For a generator, the new constant returned by generate(), under the
 *    generator's name; for a constant, the instance itself.
 *
 *  Operators call it on the primitive drawn from the primitive set, which is
 *  normally a generator; see the class description.
 */
template <class T>
Beagle::GP::Primitive::Handle
Beagle::GP::EphemeralT<T>::giveReference(unsigned int /*inNumberArguments*/, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(!mValue) return generate(getName(), ioContext);
	return this;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Copies the value of the constant into the result.
 *  \param outDatum Receives the value; it must be a \p T.
 *  \param ioContext Context of the interpretation; not used.
 *  \throw Beagle::InternalException If the instance is a generator (no value).
 */
template <class T>
void Beagle::GP::EphemeralT<T>::execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if(!mValue) throw Beagle_InternalExceptionM("Could not execute as the constant value is missing!");
	T& lResult = castObjectT<T&>(outDatum);
	lResult = *mValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells that getValue() and setValue() are implemented.
 *  \return Always true, also for a generator, on which both throw.
 */
template <class T>
bool Beagle::GP::EphemeralT<T>::haveValue() const
{
	Beagle_StackTraceBeginM();
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the value of the node from its XML element.
 *  \param inIter Element of the node, named after the primitive.
 *  \param ioContext Evolutionary context; not used.
 *  \throw Beagle::IOException If \p inIter is not an element, its name differs
 *    from the primitive's, or it has a `value` attribute while the instance is a
 *    generator.
 *
 *  The `value` attribute is parsed as an XML fragment and read with T::read()
 *  into the existing value object. Without `value` (or with an empty one), the
 *  value handle is set to NULL and the instance becomes a generator. Called by
 *  Beagle::GP::Tree on the instance returned by giveReference(); see the class
 *  description.
 */
template <class T>
void Beagle::GP::EphemeralT<T>::readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if(inIter->getType() != Beagle::XML::eData)
		throw Beagle_IOExceptionNodeM(*inIter, "tag expected!");

	if(inIter->getValue() != getName()) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected, but ";
		lOSS << "got tag <" << inIter->getValue() << "> instead!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	std::string lValue = inIter->getAttribute("value");
	if(lValue.empty())
		mValue = NULL;
	else {
		if(mValue == NULL) {
			std::ostringstream lOSS;
			lOSS << "Could not read ephemeral value when the value member is NULL.";
			throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
		}
		std::istringstream    lISS(lValue);
		Beagle::XML::Document lParser;
		lParser.parse(lISS);
		mValue->read(lParser.getFirstRoot());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Assigns a new value to the constant.
 *  \param inValue New value; it must be a \p T.
 *  \throw Beagle::InternalException If the instance is a generator (no value).
 *
 *  The value object is assigned in place, so every tree node sharing this
 *  instance sees the new value. Beagle::GP::EvaluationOp::setValue() calls it on
 *  the instance of the primitive set, which is normally a generator, and so
 *  throws for ephemeral primitives.
 */
template <class T>
void Beagle::GP::EphemeralT<T>::setValue(const Beagle::Object& inValue)
{
	Beagle_StackTraceBeginM();
	if(!mValue) {
		std::ostringstream lOSS;
		lOSS << "Could not execute EphemeralT::setValue() as this instance's mValue is NULL.";
		lOSS << "Such a value indicates that this instance was intended to be used as a generator ";
		lOSS << "of emphemeral values rather than have a single set value.  Consider using this ";
		lOSS << "instance's giveReference() method.  giveReference() generates handles to new ";
		lOSS << "instances of the same type; the difference is that the new instance ";
		lOSS << "has a specific value (i.e. its mValue is set).";
		throw Beagle_InternalExceptionM(lOSS.str());
	}
	const T& lValueT = castObjectT<const T&>(inValue);
	*mValue = lValueT;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the value of the constant as the attribute `value`.
 *  \param ioStreamer Streamer whose open element (the node) receives the attribute.
 *  \param inIndent Whether the output is indented; not used (the value is
 *    written unindented).
 *
 *  Writes nothing for a generator.
 */
template <class T>
void Beagle::GP::EphemeralT<T>::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	if(mValue != NULL) {
		std::ostringstream    lOSS;
		Beagle::XML::Streamer lStreamer2(lOSS);
		mValue->write(lStreamer2, false);
		ioStreamer.insertAttribute("value", lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the node as the constant's value, or the name for a generator.
 *  \param lSubTrees Expressions of the children; empty, unused (a constant has
 *    no argument).
 *  \return The text that T::write() produces (`0.25` for a Beagle::Double),
 *    as in the attribute `value` of the XML; the primitive's name for a
 *    generator, which has no value.
 *
 *  Used by Beagle::GP::Tree::deparse(). Until 4.0 the default
 *  Beagle::GP::Primitive::deparse() wrote `E()` for every constant.
 */
template <class T>
std::string Beagle::GP::EphemeralT<T>::deparse(std::vector<std::string>& /*lSubTrees*/) const
{
	Beagle_StackTraceBeginM();
	if(mValue == NULL) return getName();
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	mValue->write(lStreamer, false);
	return lOSS.str();
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_EphemeralT_hpp
