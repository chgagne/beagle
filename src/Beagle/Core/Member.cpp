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
 *  \file   Beagle/Core/Member.cpp
 *  \brief  Source code of the class Member.
 *  \author Christian Gagne
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Throws: a member is read with readWithContext(), unless a subclass overrides this method.
 *  \param inIter XML iterator; not used.
 *  \throw Beagle::InternalException Always, naming the member's getType().
 */
void Member::read(Beagle::XML::ConstIterator /*inIter*/)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "Member", getType());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that an XML element is the one of this member.
 *  \param inIter XML iterator on the member's element.
 *  \param ioContext Evolutionary context; not used here, available to subclasses.
 *  \throw Beagle::IOException If the element's tag is not getName(), or if it has
 *    a `type` attribute different from getType().
 *
 *  Reads no content: subclasses that hold data override this method, call it (or
 *  make the same checks) and then read their content. A missing `type` attribute
 *  is accepted.
 */
void Member::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "expected to get tag '" << getName() << "' instead of tag '";
		lOSS << inIter->getValue() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lType = inIter->getAttribute("type");
	if((lType.empty() == false) && (lType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lType << "' mismatch type of the member '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the member as an element named getName() with a `type` attribute.
 *  \param ioStreamer XML streamer to write the member into.
 *  \param inIndent Whether the output is indented.
 *
 *  The content of the element is written by writeContent().
 */
void Member::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("type", getType());
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the content of the member's element; writes nothing here.
 *  \param ioStreamer XML streamer to write the content into.
 *  \param inIndent Whether the output is indented.
 *
 *  Subclasses override it to write their attributes and children; write() calls it
 *  after opening the element and writing the `type` attribute.
 */
void Member::writeContent(Beagle::XML::Streamer& /*ioStreamer*/, bool /*inIndent*/) const
{ }
