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
 *  \file   Beagle/Core/Operator.cpp
 *  \brief  Source code of class Operator.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs an operator, not yet registered nor initialized.
 *  \param inName Name of the operator, the name the factory knows it by.
 */
Operator::Operator(std::string inName) :
	NamedObject(inName),
	mRegistered(false),
	mInitialized(false)
{ }


/*!
 *  \brief Initializes the operator; does nothing in the base class.
 *  \param ioSystem System of the evolution, with its components initialized.
 *
 *  Called once, after every operator has registered its parameters and after
 *  the configuration and the command line have been read, so that register
 *  values are final and the randomizer is seeded. Subclasses read and check
 *  their parameters here; see \ref Op.
 */
void Operator::init(System& /*ioSystem*/)
{ }


/*!
 *  \brief Not available for operators: use readWithSystem().
 *  \throw Beagle::InternalException Always.
 */
void Operator::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();

	throw Beagle_UndefinedMethodInternalExceptionM("read", "Operator", getName());

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator from its XML element; the base class only checks the element name.
 *  \param inIter XML element of the operator.
 *  \param ioSystem Evolutionary system (unused here; subclasses use its factory and register).
 *  \throw Beagle::IOException If \p inIter is not an element named getName().
 */
void Operator::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the operator's parameters; does nothing in the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Called once, before the configuration is read and before init(). Subclasses
 *  insert their keys with Beagle::Register::insertEntry() and keep the handles
 *  returned; they must not use the values or the randomizer yet. See \ref Op.
 */
void Operator::registerParams(System& /*ioSystem*/)
{ }


/*!
 *  \brief Writes the operator as an empty element named getName().
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented.
 */
void Operator::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}
