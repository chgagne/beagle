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
 *  \file   Beagle/Core/ArrayT.hpp
 *  \brief  Definition and implementation of class template ArrayT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::ArrayT, a std::vector of values that is a Beagle::Object, used
 *  for array-valued register entries such as Beagle::UIntArray and
 *  Beagle::DoubleArray.
 */


#ifndef Beagle_Core_ArrayT_hpp
#define Beagle_Core_ArrayT_hpp

#include <limits>
#include <type_traits>
#include <vector>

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
#include "Beagle/Core/WrapperT.hpp"

namespace Beagle
{


/*!
 *  \class ArrayT Beagle/Core/ArrayT.hpp "Beagle/Core/ArrayT.hpp"
 *  \brief A std::vector of values of type \p T that is also a Beagle::Object, with a
 *    comparison and an XML text form.
 *  \tparam T Element type.
 *  \ingroup Core
 *  \ingroup Adapt
 *
 *  ArrayT is to a std::vector what Beagle::WrapperT is to a single value: it
 *  makes an array usable where Open BEAGLE expects an object, mainly as a register
 *  value (`ec.pop.size` is a Beagle::UIntArray, one size per deme) and in
 *  milestones. It derives from both Beagle::Object and std::vector<T>, so the
 *  vector interface is used directly. The Core library declares the arrays of
 *  bool, short, int, long, their unsigned counterparts (but not unsigned char),
 *  float and double (Beagle::BoolArray ... Beagle::DoubleArray).
 *
 *  \p T must provide `operator==` and `operator<` (for isEqual() and isLess()),
 *  `operator<<` (for write()) and, unless it is a number or bool, `operator>>` (for
 *  read()).
 *
 *  \par XML
 *  An array is written as text, its elements separated by commas, with no blank:
 *  \code{.xml}
 *  <Entry key="ec.pop.size">100,100,50</Entry>
 *  \endcode
 *  Floating-point elements are written with enough digits to read back exactly.
 *  On reading, see read(): bool and numeric elements are checked strictly, and the
 *  separator may be any character that cannot be part of a number. On the
 *  command line `/` is used, since commas separate options
 *  (`-OBec.pop.size=20/20/20`).
 */
template <class T>
class ArrayT : public Object,
               public std::vector<T>
{

public:

	//! ArrayT allocator type.
	typedef AllocatorT<ArrayT<T>, Object::Alloc>
		Alloc;
	//! ArrayT handle type.
	typedef PointerT<ArrayT<T>, Object::Handle>
		Handle;
	//! ArrayT bag type.
	typedef ContainerT<ArrayT<T>, Object::Bag>
		Bag;

	explicit ArrayT(unsigned int inSize = 0);
	explicit ArrayT(unsigned int inSize, const T& inModel);
	//! Destroys the array.
	virtual ~ArrayT()
	{ }

	virtual bool isEqual(const Object& inRightObj) const;
	virtual bool isLess(const Object& inRightObj) const;
	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}


/*!
 *  \brief Constructs an array of \p inSize value-initialized elements (0 for numbers).
 *  \param inSize Number of elements.
 */
template <class T>
Beagle::ArrayT<T>::ArrayT(unsigned int inSize) :
	std::vector<T>(inSize)
{ }


/*!
 *  \brief Constructs an array of \p inSize copies of a value.
 *  \param inSize Number of elements.
 *  \param inModel Value of every element.
 */
template <class T>
Beagle::ArrayT<T>::ArrayT(unsigned int inSize, const T& inModel) :
	std::vector<T>(inSize, inModel)
{ }


/*!
 *  \brief Tests whether two arrays have the same size and equal elements.
 *  \param inRightObj Array compared with this one; must be an ArrayT<T>.
 *  \return True if the two std::vector<T> compare equal.
 *  \throw Beagle::BadCastException In a Debug build, if \p inRightObj is not an
 *    ArrayT<T>.
 */
template <class T>
bool Beagle::ArrayT<T>::isEqual(const Beagle::Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Beagle::ArrayT<T>& lLeftArray = castObjectT<const Beagle::ArrayT<T>&>(*this);
	const std::vector<T>&    lLeftVector = lLeftArray;
	const Beagle::ArrayT<T>& lRightArray = castObjectT<const Beagle::ArrayT<T>&>(inRightObj);
	const std::vector<T>&    lRightVector = lRightArray;
	return (lLeftVector == lRightVector);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this array comes before another in lexicographic order.
 *  \param inRightObj Array compared with this one; must be an ArrayT<T>.
 *  \return True if this array is lexicographically less than \p inRightObj
 *    (std::vector comparison: a proper prefix is less than the longer array).
 *  \throw Beagle::BadCastException In a Debug build, if \p inRightObj is not an
 *    ArrayT<T>.
 */
template <class T>
bool Beagle::ArrayT<T>::isLess(const Beagle::Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Beagle::ArrayT<T>& lLeftArray = castObjectT<const Beagle::ArrayT<T>&>(*this);
	const std::vector<T>&    lLeftVector = lLeftArray;
	const Beagle::ArrayT<T>& lRightArray = castObjectT<const Beagle::ArrayT<T>&>(inRightObj);
	const std::vector<T>&    lRightVector = lRightArray;
	return (lLeftVector < lRightVector);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the array from the text of an XML node, replacing its content.
 *  \param inIter Text node holding the array; a null iterator (an element with no
 *    content) reads as an empty array.
 *  \throw Beagle::IOException If \p inIter is not a text node, or if an element of a
 *    bool or numeric array is malformed, out of range or missing (the message names
 *    the element and the array).
 *
 *  For bool and numeric element types (all arithmetic types but char, signed char
 *  and unsigned char), the text is split strictly:
 *  - an element is a run of letters, digits, '.', '+' and '-' (so `1e-5`, `-3`
 *    and `true` are single elements) and is read as by
 *    Beagle::WrapperT::read: a bool reads 0, 1, false or true, a number must be
 *    entirely valid and in range (`nan`, `inf` and `-inf` are accepted for a
 *    floating-point type), and a '-' is refused for an unsigned type;
 *  - between two elements, blanks alone or one other character (with blanks around
 *    it) separate them: `1,2`, `1/2`, `1 2` and `1 , 2` all give two elements;
 *  - blanks at both ends and one trailing separator are ignored; two separators in
 *    a row (`1,,2`) or a leading one (`,1`) leave an empty element, which throws.
 *
 *  For other element types (char, signed char, unsigned char and non-numeric types), elements
 *  are read with `operator>>`, each followed by any one character taken as the
 *  separator; leading blanks are skipped and an empty or blank text gives an empty
 *  array. A malformed element is not reported; reading stops at it.
 */
template <class T>
void Beagle::ArrayT<T>::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	std::vector<T>::clear();
	// An empty array is written as an empty string, which reads back as no content.
	if(!inIter) return;
	if(inIter->getType() != Beagle::XML::eString)
		throw Beagle_IOExceptionNodeM(*inIter, "expected string to read array!");
	if constexpr(detail::IsStrictlyReadT<T>::value) {
		const std::string& lText = inIter->getValue();
		const auto         isElementChar = [](char inChar) {
			return (std::isalnum(static_cast<unsigned char>(inChar)) != 0) || (inChar == '.') ||
				(inChar == '+') || (inChar == '-');
		};
		const auto isBlank = [](char inChar) {
			return std::isspace(static_cast<unsigned char>(inChar)) != 0;
		};
		std::string::size_type i = 0;
		while((i < lText.size()) && isBlank(lText[i])) ++i;
		while(i < lText.size()) {
			std::string::size_type lEnd = i;
			while((lEnd < lText.size()) && isElementChar(lText[lEnd])) ++lEnd;
			const std::string lElement = lText.substr(i, lEnd - i);
			T                 lValue;
			if(lElement.empty() || !detail::parseWrappedValue(lElement, lValue)) {
				throw Beagle_IOExceptionNodeM(*inIter,
				                              std::string("invalid ") + detail::wrappedTypeName<T>() +
				                                  " element '" + (lElement.empty() ? lText.substr(i, 1) : lElement) +
				                                  "' in array '" + lText + "'");
			}
			std::vector<T>::push_back(lValue);
			i = lEnd;
			while((i < lText.size()) && isBlank(lText[i])) ++i;
			// One delimiter, or blanks alone, separate two elements.
			if((i < lText.size()) && !isElementChar(lText[i])) {
				++i;
				while((i < lText.size()) && isBlank(lText[i])) ++i;
			}
		}
	} else {
		std::istringstream lISS(inIter->getValue());
		while(lISS.good()) {
			// Nothing left but blanks (empty string, trailing comma): no element.
			lISS >> std::ws;
			if(lISS.eof()) break;
			T lValue;
			lISS >> lValue;
			std::vector<T>::push_back(lValue);
			if(lISS.good() == false) break;
			int lDelim = lISS.get();
			if((lISS.good() == false) || (lDelim == -1)) break;
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the array as the text content of the current XML element.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Unused: the array is a single text node.
 *
 *  The elements are written with `operator<<`, separated by commas, with no
 *  blanks; an empty array writes an empty text. Floating-point elements are written
 *  with std::numeric_limits<T>::max_digits10 significant digits (17 for double, 9
 *  for float), so that they read back exactly, and the non-finite ones as `nan`,
 *  `inf` and `-inf` (detail::writeFloatingValue()). bool elements are written 0 and 1.
 */
template <class T>
void Beagle::ArrayT<T>::write(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	std::ostringstream lOSS;
	if constexpr(std::is_floating_point<T>::value) lOSS.precision(std::numeric_limits<T>::max_digits10);
	for(unsigned int i = 0; i < std::vector<T>::size(); ++i) {
		if constexpr(std::is_floating_point<T>::value)
			detail::writeFloatingValue(lOSS, (*this)[i]);
		else
			lOSS << (*this)[i];
		if(i != (std::vector<T>::size() - 1)) lOSS << ',';
	}
	ioStreamer.insertStringContent(lOSS.str());
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_ArrayT_hpp
