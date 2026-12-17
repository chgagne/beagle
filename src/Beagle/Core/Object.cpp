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
 *  \file   Beagle/Core/Object.cpp
 *  \brief  Source code of class Object.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs an object with a reference count of 0.
 */
Object::Object() :
	mRefCounter(0)
{ }


/*!
 *  \brief Constructs a copy; the reference count of the copy starts at 0.
 *  \param inOriginal Object copied; Object itself has nothing to copy from it.
 */
Object::Object(const Object&) :
	mRefCounter(0)
{ }


/*!
 *  \brief Destroys the object; in Debug builds, checks that no pointer refers to it.
 *
 *  An object deleted while pointers still refer to it (deleted by hand, or
 *  living on the stack after being put into a handle) is a programming error.
 *  Debug builds detect it here and throw Beagle::InternalException; since a
 *  destructor is implicitly \c noexcept, the throw ends the program with
 *  std::terminate. Release builds do not check.
 */
// In Debug builds the destructor throws if the reference counter is not zero. It
// is implicitly noexcept, so this ends in std::terminate: kept as is, and the
// compiler's warning about it is silenced here only.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wexceptions"
#endif
Object::~Object()
{
	Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
	if(mRefCounter != 0) {
		std::string lMessage = "Reference counter of actual object is non-zero (value: ";
		lMessage += int2str(mRefCounter.load());
		lMessage += ")";
		throw Beagle_InternalExceptionM(lMessage);
	}
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}
#if defined(__clang__)
#pragma clang diagnostic pop
#endif


/*!
 *  \brief Assigns an object; the reference count of this object is kept.
 *  \param inOriginal Object assigned; Object itself has nothing to copy from it.
 *  \return This object.
 */
Object& Object::operator=(const Object&)
{
	Beagle_StackTraceBeginM();
	return *this;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the name of the object.
 *  \return "Non-named Object"; subclasses such as Beagle::NamedObject return
 *    their own name.
 */
const std::string& Object::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string mName("Non-named Object");
	return mName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this object is equal to another; subclasses that can be compared override it.
 *  \param inRightObj Object compared with this one.
 *  \return Never returns in this class.
 *  \throw Beagle::InternalException Always: Object has no notion of equality.
 */
bool Object::isEqual(const Object&) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("isEqual", "Object", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this object orders before another; subclasses that can be sorted override it.
 *  \param inRightObj Object compared with this one.
 *  \return Never returns in this class.
 *  \throw Beagle::InternalException Always: Object has no order.
 */
bool Object::isLess(const Object&) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("isLess", "Object", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the object from an XML element; subclasses that can be read override it.
 *  \param inIter XML element to read.
 *  \throw Beagle::InternalException Always: Object has no content to read.
 *
 *  Classes whose reading needs more than the element provide another method
 *  instead (\c readWithSystem() for components and operators,
 *  \c readWithContext() for individuals), and their read() throws too.
 */
void Object::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "Object", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the XML that write() produces, as a string.
 *  \param inIndent Indentation flag passed to write().
 *  \param inIndentWidth Indentation width of the Beagle::XML::Streamer used; 0 (the
 *    default) writes everything on one line.
 *  \return The XML text. It is used in log messages and exception messages
 *    (Beagle::ObjectException).
 */
std::string Object::serialize(bool inIndent, unsigned int inIndentWidth) const
{
	Beagle_StackTraceBeginM();
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS, inIndentWidth);
	write(lStreamer, inIndent);
	std::string lStr = lOSS.str();
	return lStr;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the object into an XML streamer; subclasses that can be written override it.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented.
 *  \throw Beagle::InternalException Always: Object has no content to write.
 */
void Object::write(Beagle::XML::Streamer&, bool) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("write", "Object", getName());
	Beagle_StackTraceEndM();
}
