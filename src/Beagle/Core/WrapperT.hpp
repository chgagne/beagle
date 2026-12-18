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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/WrapperT.hpp
 *  \brief  Definition and implementation of template WrapperT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::WrapperT, which adapts a value type to the Beagle::Object
 *  interface, its strict value parser, and the documentation group Adapt.
 */

/*!
 *  \defgroup Adapt Object Wrappers
 *  \ingroup Core
 *  \brief Object wrapper and predefined adapted types, part of the Core library.
 *
 *  Most of Open BEAGLE handles values through the Beagle::Object interface:
 *  the register stores Beagle::Object handles, milestones write and read
 *  objects, containers hold objects. A plain value such as an `unsigned int`
 *  or a `std::string` is not an Object, so it is wrapped. Beagle::WrapperT
 *  adapts any type with the usual comparison and stream operators to the Object
 *  interface (the Adapter design pattern): equality and order use the wrapped
 *  type's `==` and `<`, and XML reading and writing use its stream operators.
 *  Beagle::ArrayT does the same for a `std::vector` of values.
 *
 *  The wrappers of the fundamental types are predefined, with arithmetic and
 *  comparison operators so that they can be used like the values they hold:
 *  | Wrapper | Array | Wrapped type |
 *  |---|---|---|
 *  | Beagle::Bool | Beagle::BoolArray | `bool` |
 *  | Beagle::Char, Beagle::UChar | | `char`, `unsigned char` |
 *  | Beagle::Short, Beagle::UShort | Beagle::ShortArray, Beagle::UShortArray | `short`, `unsigned short` |
 *  | Beagle::Int, Beagle::UInt | Beagle::IntArray, Beagle::UIntArray | `int`, `unsigned int` |
 *  | Beagle::Long, Beagle::ULong | Beagle::LongArray, Beagle::ULongArray | `long`, `unsigned long` |
 *  | Beagle::Float, Beagle::Double | Beagle::FloatArray, Beagle::DoubleArray | `float`, `double` |
 *  | Beagle::String | | `std::string` |
 *  They are registered in the factory under their names, with an alias
 *  (`Beagle::UInt`, alias `UInt`). The alias is also the type name that the
 *  register descriptions give, as shown by `-OBhelp`.
 *
 *  \sa Beagle::WrapperT, Beagle::ArrayT, Beagle::Register
 */


#ifndef Beagle_Core_WrapperT_hpp
#define Beagle_Core_WrapperT_hpp

#include <cctype>
#include <functional>
#include <limits>
#include <sstream>
#include <string>
#include <type_traits>

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Exception.hpp"
#include "Beagle/Core/castObjectT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/IOException.hpp"

namespace Beagle
{


/*!
 *  \class WrapperT Beagle/Core/WrapperT.hpp "Beagle/Core/WrapperT.hpp"
 *  \brief Adapter of a value of type \p T to the Beagle::Object interface.
 *  \tparam T The type wrapped.
 *  \ingroup Core
 *  \ingroup Adapt
 *
 *  A WrapperT holds one value of type \p T and implements the Object methods
 *  with the type's own operators. The wrapped type must have:
 *  - `bool operator<(const T&, const T&)`, a strict weak ordering, for isLess();
 *  - `bool operator==(const T&, const T&)`, for isEqual();
 *  - `std::ostream& operator<<(std::ostream&, const T&)`, for write();
 *  - `std::istream& operator>>(std::istream&, T&)`, for read() of types that
 *    are not read strictly (see below), and a default constructor.
 *  The value is reached with getWrappedValue() and setWrappedValue(), and the
 *  wrapper converts implicitly to \p T.
 *
 *  Register entries are wrappers or arrays: an operator keeps the handle that
 *  Beagle::Register::insertEntry() returns and reads the current value through
 *  it, for example `mTournSize->getWrappedValue()`.
 *
 *  \par XML
 *  The value is written as the text of the element opened by the caller, for
 *  example the register entry
 *  \code{.xml}
 *  <Entry key="ec.pop.size">100</Entry>
 *  \endcode
 *  Floating-point values are written with
 *  `std::numeric_limits<T>::max_digits10` significant digits (17 for `double`,
 *  9 for `float`), so that a milestone restores them exactly, and the
 *  non-finite values as `nan`, `inf` and `-inf` on every platform; a `bool` is
 *  written `1` or `0`.
 *
 *  read() takes the text node. An empty element gives the default value `T()`.
 *  Since 4.0, `bool` and the integer and floating-point types are read strictly
 *  (`detail::parseWrappedValue()`): the text must be one value of the type, in
 *  its range, so that a malformed register value stops the run with a message
 *  instead of being read as 0 or as a wrapped-around number; a floating-point
 *  type also reads back `nan`, `inf` and `-inf`. A Beagle::String reads the
 *  whole text, without the blanks at both ends. A Beagle::UChar is written and
 *  read as a number from 0 to 255 since 4.0 (it was the character of the code,
 *  so that 0 and the blanks could not be read back); a single non-digit
 *  character, as written before, still reads as its code. Other types,
 *  `char` and `signed char` among them, are read with operator>> as before 4.0.
 *
 *  \sa Beagle::ArrayT, Beagle::Register
 */
template <class T>
class WrapperT : public Object
{

public:

	//! WrapperT allocator type.
	typedef AllocatorT<WrapperT<T>, Object::Alloc>
		Alloc;
	//! WrapperT handle type.
	typedef PointerT<WrapperT<T>, Object::Handle>
		Handle;
	//! WrapperT bag type.
	typedef ContainerT<WrapperT<T>, Object::Bag>
		Bag;

	/*!
	 *  \brief Constructs a wrapper whose value is default-initialized (left
	 *    indeterminate for the fundamental types).
	 */
	WrapperT()
	{ }
	WrapperT(const T& inWrappedValue);
	//! Destructor.
	virtual ~WrapperT()
	{ }

	virtual bool isEqual(const Object& inRightObj) const;
	virtual bool isLess(const Object& inRightObj) const;
	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const;

	/*!
	 *  \brief Converts the wrapper to the wrapped type.
	 *  \return A copy of the wrapped value.
	 */
	inline operator T() const
	{
		Beagle_StackTraceBeginM();
		return mWrappedValue;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the wrapped value, for reading or changing it.
	 *  \return A reference to the wrapped value.
	 */
	inline T& getWrappedValue()
	{
		Beagle_StackTraceBeginM();
		return mWrappedValue;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the wrapped value, read-only.
	 *  \return A constant reference to the wrapped value.
	 */
	inline const T& getWrappedValue() const
	{
		Beagle_StackTraceBeginM();
		return mWrappedValue;
		Beagle_StackTraceEndM();
	}


	/*!
	 *  \brief Replaces the wrapped value.
	 *  \param inNewValue New value.
	 */
	inline void setWrappedValue(const T& inNewValue)
	{
		Beagle_StackTraceBeginM();
		mWrappedValue = inNewValue;
		Beagle_StackTraceEndM();
	}

private:
	T mWrappedValue;   //!< Wrapped value.
};

}


/*!
 *  \brief Constructs a wrapper holding a copy of a value.
 *  \param inWrappedValue Value wrapped.
 *
 *  Not explicit: a value of type \p T converts implicitly to a wrapper, which
 *  lets the arithmetic operators of the predefined wrappers return a plain value.
 */
template <class T>
Beagle::WrapperT<T>::WrapperT(const T& inWrappedValue) :
	mWrappedValue(inWrappedValue)
{ }


/*!
 *  \brief Tests whether two wrappers hold equal values, with the wrapped type's `==`.
 *  \param inRightObj Wrapper compared; must be a WrapperT<T> (checked in Debug
 *    builds, see castObjectT()).
 *  \return True if the values are equal.
 */
template <class T>
bool Beagle::WrapperT<T>::isEqual(const Beagle::Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const WrapperT<T>& lRightWrapper = castObjectT<const WrapperT<T>&>(inRightObj);
	return mWrappedValue == lRightWrapper.mWrappedValue;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this wrapper's value is less than another's, with the wrapped type's `<`.
 *  \param inRightObj Wrapper compared; must be a WrapperT<T> (checked in Debug
 *    builds, see castObjectT()).
 *  \return True if this value is less than the value of \p inRightObj.
 */
template <class T>
bool Beagle::WrapperT<T>::isLess(const Beagle::Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const WrapperT<T>& lRightWrapper = castObjectT<const WrapperT<T>&>(inRightObj);
	return mWrappedValue < lRightWrapper.mWrappedValue;
	Beagle_StackTraceEndM();
}


namespace Beagle
{
namespace detail
{

/*!
 *  \brief Returns the name of a wrapped fundamental type, as in the register help.
 *  \tparam T Wrapped type.
 *  \return "Bool", "Int", "UInt", ..., or "value" for any other type.
 *
 *  Used in the message of the exception thrown by WrapperT::read() and
 *  ArrayT::read() on a malformed value.
 */
template <class T>
inline const char* wrappedTypeName()
{
	if(std::is_same<T, bool>::value) return "Bool";
	if(std::is_same<T, char>::value) return "Char";
	if(std::is_same<T, unsigned char>::value) return "UChar";
	if(std::is_same<T, short>::value) return "Short";
	if(std::is_same<T, unsigned short>::value) return "UShort";
	if(std::is_same<T, int>::value) return "Int";
	if(std::is_same<T, unsigned int>::value) return "UInt";
	if(std::is_same<T, long>::value) return "Long";
	if(std::is_same<T, unsigned long>::value) return "ULong";
	if(std::is_same<T, float>::value) return "Float";
	if(std::is_same<T, double>::value) return "Double";
	return "value";
}

/*!
 *  \brief Tells whether a type is read strictly by parseWrappedValue(): the integer
 *    and floating-point types, except the character types.
 *  \tparam T Wrapped type.
 *
 *  `bool` satisfies the test too, but parseWrappedValue() handles it first, in
 *  its own branch.
 */
template <class T>
struct IsStrictlyReadT
{
	//! True for the arithmetic types other than `char`, `signed char` and `unsigned char`.
	static const bool value = std::is_arithmetic<T>::value && !std::is_same<T, char>::value &&
		!std::is_same<T, signed char>::value && !std::is_same<T, unsigned char>::value;
};

/*!
 *  \brief Writes a floating-point value as text, the non-finite values as `nan`, `inf` and `-inf`.
 *  \tparam T Floating-point type.
 *  \param ioOS Stream written to; its precision is used for a finite value.
 *  \param inValue Value written.
 *
 *  A finite value is written with operator<<. The standard libraries differ on
 *  the non-finite values (glibc writes a negative NaN as `-nan`): they are
 *  written here as the three words that parseWrappedValue() reads back.
 */
template <class T>
void writeFloatingValue(std::ostream& ioOS, T inValue)
{
	if(inValue != inValue)
		ioOS << "nan";
	else if(inValue == std::numeric_limits<T>::infinity())
		ioOS << "inf";
	else if(inValue == -std::numeric_limits<T>::infinity())
		ioOS << "-inf";
	else
		ioOS << inValue;
}

/*!
 *  \brief Parses the text of a wrapper, or of one array element, into a value.
 *  \tparam T Type of the value.
 *  \param inText Text to parse, not empty.
 *  \param outValue Value parsed; left unchanged when the text is refused.
 *  \return False if the text is malformed or out of range for the type.
 *
 *  Three cases, chosen at compile time:
 *  - `bool` reads one word, `0`, `1`, `false` or `true`, with blanks around it.
 *  - An integer or floating-point type (IsStrictlyReadT) must be a single
 *    number of the type, in its range, with nothing around it but blanks:
 *    "abc", "1e3" or "3.5" for an integer, "-1" for an unsigned type (which
 *    operator>> would read as the maximum value) and "12x" are refused; for a
 *    floating-point type, "1e3" is accepted, and so are the words written by
 *    writeFloatingValue(), `nan`, `inf` and `-inf` (and `-nan`, written by glibc
 *    before 4.0).
 *  - A `std::string` takes the whole text, without the blanks at both ends, and
 *    is never refused.
 *  - An `unsigned char` (Beagle::UChar) reads a number from 0 to 255, strictly,
 *    as the integer types; for the files written before Open BEAGLE 4.0, which
 *    wrote the character of the code, a single non-blank character that is not
 *    a digit is also accepted and gives its code (`A` gives 65, but `7` gives 7).
 *  - Other types (`char`, `signed char`) are read with operator>>, as before Open
 *    BEAGLE 4.0, and are never refused: a character reads its first non-blank
 *    character.
 *
 *  Called by WrapperT::read() and ArrayT::read(), which handle the empty text
 *  and throw on a refused one.
 */
template <class T>
bool parseWrappedValue(const std::string& inText, T& outValue)
{
	std::istringstream lISS(inText);
	if constexpr(std::is_same<T, bool>::value) {
		std::string lWord;
		lISS >> lWord >> std::ws;
		if(!lISS.eof()) return false;
		if((lWord == "1") || (lWord == "true"))
			outValue = true;
		else if((lWord == "0") || (lWord == "false"))
			outValue = false;
		else
			return false;
		return true;
	} else if constexpr(IsStrictlyReadT<T>::value) {
		if constexpr(std::is_floating_point<T>::value) {
			std::string lWord;
			lISS >> lWord >> std::ws;
			if(lISS.eof()) {
				if((lWord == "nan") || (lWord == "-nan")) {
					outValue = std::numeric_limits<T>::quiet_NaN();
					return true;
				}
				if(lWord == "inf") {
					outValue = std::numeric_limits<T>::infinity();
					return true;
				}
				if(lWord == "-inf") {
					outValue = -std::numeric_limits<T>::infinity();
					return true;
				}
			}
			lISS.clear();
			lISS.str(inText);
		}
		lISS >> std::ws;
		// operator>> reads "-1" into an unsigned type as its maximum value.
		if(std::is_unsigned<T>::value && (lISS.peek() == '-')) return false;
		T lValue;
		lISS >> lValue;
		if(lISS.fail()) return false;
		lISS >> std::ws;
		if(!lISS.eof()) return false;
		outValue = lValue;
		return true;
	} else if constexpr(std::is_same<T, unsigned char>::value) {
		unsigned int lNumber = 0;
		if(parseWrappedValue(inText, lNumber)) {
			if(lNumber > 255) return false;
			outValue = static_cast<unsigned char>(lNumber);
			return true;
		}
		// A single non-digit character, as written before 4.0.
		std::string lWord;
		lISS >> lWord >> std::ws;
		if(!lISS.eof() || (lWord.size() != 1) || (std::isdigit(static_cast<unsigned char>(lWord[0])) != 0)) return false;
		outValue = static_cast<unsigned char>(lWord[0]);
		return true;
	} else if constexpr(std::is_same<T, std::string>::value) {
		const char*                  lBlanks = " \t\n\r\f\v";
		const std::string::size_type lBegin = inText.find_first_not_of(lBlanks);
		if(lBegin == std::string::npos)
			outValue.clear();
		else
			outValue = inText.substr(lBegin, inText.find_last_not_of(lBlanks) - lBegin + 1);
		return true;
	} else {
		lISS >> outValue;
		return true;
	}
}

}
}


/*!
 *  \brief Reads the value from the text node of its element.
 *  \param inIter Iterator on the text node; a null iterator (an empty element)
 *    sets the value to `T()`.
 *  \throw Beagle::IOException If the node is not a text node, or if the value is
 *    malformed or out of range for the type (see detail::parseWrappedValue()); the
 *    message names the value and the type, for example "invalid UInt value
 *    '-1'". The previous value is then kept.
 *
 *  An empty text also gives `T()`.
 */
template <class T>
void Beagle::WrapperT<T>::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if(!inIter)
		mWrappedValue = T();
	else {
		if(inIter->getType() != Beagle::XML::eString)
			throw Beagle_IOExceptionNodeM(*inIter, "value of wrapper not found");
		if(inIter->getValue().empty())
			mWrappedValue = T();
		else if(!detail::parseWrappedValue(inIter->getValue(), mWrappedValue)) {
			throw Beagle_IOExceptionNodeM(*inIter,
			                              std::string("invalid ") + detail::wrappedTypeName<T>() + " value '" +
			                                  inIter->getValue() + "'");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the value as the content of the element opened by the caller.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Not used.
 *
 *  The value is formatted with operator<< on a string stream with default
 *  flags, so a `bool` is written `1` or `0`, and an `unsigned char` as its number
 *  (`65`, not `A`). A floating-point value is written
 *  with std::numeric_limits<T>::max_digits10 significant digits (17 for double,
 *  9 for float), the fewest that read back to the same value, so that a
 *  milestone restores it exactly; a non-finite one as `nan`, `inf` or `-inf`
 *  (detail::writeFloatingValue()). The text is given to
 *  Beagle::XML::Streamer::insertStringContent() unconverted, as PACC did: a
 *  value that holds '<' or '&' and parses as XML, which only a Beagle::String
 *  can hold, is inserted as markup rather than as text.
 */
template <class T>
void Beagle::WrapperT<T>::write(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	std::ostringstream lOSS;
	if constexpr(std::is_floating_point<T>::value) {
		lOSS.precision(std::numeric_limits<T>::max_digits10);
		detail::writeFloatingValue(lOSS, mWrappedValue);
	} else if constexpr(std::is_same<T, unsigned char>::value)
		lOSS << static_cast<unsigned int>(mWrappedValue);
	else
		lOSS << mWrappedValue;
	lOSS << std::flush;
	ioStreamer.insertStringContent(lOSS.str(), false);
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_WrapperT_hpp
