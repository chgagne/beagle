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
 *  \file   Beagle/Core/IOException.hpp
 *  \brief  Definition of class IOException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IOException, the exception for invalid input, and the macros
 *  that throw it with the source location.
 */

#ifndef Beagle_Core_IOException_hpp
#define Beagle_Core_IOException_hpp

#include <string>

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/TargetedException.hpp"


/*!
 *  \def   Beagle_IOExceptionMessageM
 *  \brief Constructs a Beagle::IOException with a message and the current source location.
 *  \param MESS Exception message.
 *  \ingroup Except
 *
 *  Use it as `throw Beagle_IOExceptionMessageM("...");` when no XML node is at
 *  hand. The location (`__FILE__`, `__LINE__`) is that of the C++ code that
 *  throws.
 */
#define Beagle_IOExceptionMessageM(MESS) \
	Beagle::IOException((MESS), __FILE__, __LINE__)


/*!
 *  \def   Beagle_IOExceptionNodeM
 *  \brief Constructs a Beagle::IOException about an XML node, with the current source location.
 *  \param XMLNODE XML node being read (a Beagle::XML::Node, usually `*inIter`).
 *  \param MESS Exception message.
 *  \ingroup Except
 *
 *  The message becomes "Error with XML node '<tag>': " followed by \p MESS, where
 *  `<tag>` is the node's value (its tag name for an element).
 */
#define Beagle_IOExceptionNodeM(XMLNODE, MESS) \
	Beagle::IOException((XMLNODE), (MESS), __FILE__, __LINE__)


namespace Beagle
{

// Forward declarations
template <class T, class BaseType>
class AllocatorT;
template <class T, class BaseType>
class PointerT;
template <class T, class BaseType>
class ContainerT;


/*!
 *  \class IOException Beagle/Core/IOException.hpp "Beagle/Core/IOException.hpp"
 *  \brief Exception for input that cannot be read: a malformed or inconsistent
 *    XML element, configuration or milestone, or a value that does not parse.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  The readers of the library (`read()`, `readWithContext()`,
 *  `readWithSystem()`) throw it when an element has the wrong tag, lacks a
 *  required attribute, names a type the factory does not know, or holds a value
 *  that does not parse as its type, including a register value given in a file
 *  or with an `-OB` option. It is a Beagle::TargetedException: it records the C++
 *  source file and line that threw it, which explain() prints before the
 *  message. The location is that of the code, not a line of the XML file. Throw
 *  it with Beagle_IOExceptionMessageM or Beagle_IOExceptionNodeM, which fill in
 *  the location.
 *
 *  \sa Beagle::TargetedException, Beagle::ValidationException
 */
class IOException : public TargetedException
{

public:

	//! IOException allocator type.
	typedef AllocatorT<IOException, TargetedException::Alloc> Alloc;
	//! IOException handle type.
	typedef PointerT<IOException, TargetedException::Handle> Handle;
	//! IOException bag type.
	typedef ContainerT<IOException, TargetedException::Bag> Bag;

	explicit IOException(std::string  inMessage = "",
	                     std::string  inFileName = "",
	                     unsigned int inLineNumber = 0);
	explicit IOException(const Beagle::XML::Node& inIter,
	                     std::string              inMessage = "",
	                     std::string              inFileName = "",
	                     unsigned int             inLineNumber = 0);
	//! Destructor.
	virtual ~IOException() throw()
	{ }

	virtual const char* getExceptionName() const throw();
};

}

#endif // Beagle_Core_IOException_hpp
