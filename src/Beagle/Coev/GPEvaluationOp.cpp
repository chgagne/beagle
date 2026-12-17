/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Coev/GPEvaluationOp.cpp
 *  \brief  Source code of class Coev::GPEvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Coev.hpp"

#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a co-evolutionary GP evaluation operator.
 *  \param inName Name of the operator.
 */
Coev::GPEvaluationOp::GPEvaluationOp(std::string inName) :
	Beagle::Coev::EvaluationOp(inName)
{ }


/*!
 *  \brief Sets the value of the primitives with a given name, in every primitive set.
 *  \param inName Name of the primitives to set, such as a variable "X".
 *  \param inValue Value given to each of them with Beagle::GP::Primitive::setValue.
 *  \param ioContext GP context whose System holds the primitive super set
 *    (component "GP-PrimitiveSuperSet").
 *  \throw Beagle::RunTimeException If the System has no component
 *    "GP-PrimitiveSuperSet" (thrown by Beagle::System::getComponent), or if no
 *    primitive set holds a primitive named \p inName.
 *
 *  Looks the name up in each primitive set of the super set and sets every
 *  primitive found. A primitive that does not override
 *  Beagle::GP::Primitive::setValue throws Beagle::InternalException. For a
 *  Beagle::GP::TokenT, a call outside an OpenMP parallel region sets the value
 *  of every thread.
 */
void Coev::GPEvaluationOp::setValue(std::string   inName,
                                    const Object& inValue,
                                    GP::Context&  ioContext) const
{
	Beagle_StackTraceBeginM();
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) {
		throw Beagle_RunTimeExceptionM("There should be a GP::PrimitiveSuperSet component in the system");
	}
	bool lValueFound = false;
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Setting the primitives named '") + inName +
			std::string("' to the value: ") + inValue.serialize());
	for(unsigned int i = 0; i < lSuperSet->size(); i++) {
		GP::Primitive::Handle lPrimitive = (*lSuperSet)[i]->getPrimitiveByName(inName);
		if(!lPrimitive) continue;
		lValueFound = true;
		lPrimitive->setValue(inValue);
	}
	if(lValueFound == false) {
		std::string lMessage = "The primitive named '";
		lMessage += inName;
		lMessage += "' was not found in any ";
		lMessage += "of the primitive sets. Maybe the primitive was not properly inserted ";
		lMessage += "or the name is mispelled.";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	Beagle_StackTraceEndM();
}
