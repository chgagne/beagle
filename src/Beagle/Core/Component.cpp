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
 *  \file   Beagle/Core/Component.cpp
 *  \brief  Source code of class Component.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a component, neither registered nor initialized.
 *  \param inName Name of the component: its key in the system and its XML tag.
 */
Component::Component(std::string inName) :
	NamedObject(inName),
	mRegistered(false),
	mInitialized(false)
{ }


/*!
 *  \brief Initializes the component once the configuration is read; does nothing here.
 *  \param ioSystem System that holds the component.
 */
void Component::init(System&)
{ }


/*!
 *  \brief Checks that an XML element is this component's element; reads no content.
 *  \param inIter Element read.
 *  \param ioSystem System that holds the component (unused here).
 *  \throw Beagle::IOException If \p inIter is not an element named after the component.
 *
 *  Subclasses that read content usually make the same check first.
 */
void Component::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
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

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the component; does nothing here.
 *  \param ioSystem System whose register receives the parameters.
 */
void Component::registerParams(System&)
{ }


/*!
 *  \brief Writes the component as an element named after it.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Opens the element, calls writeContent() and closes the element.
 */
void Component::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag(getName(), inIndent);
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes and content of the component's element; writes nothing here.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 */
void Component::writeContent(Beagle::XML::Streamer&, bool) const
{ }
