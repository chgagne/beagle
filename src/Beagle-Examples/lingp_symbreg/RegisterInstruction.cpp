/*
 *  Linear GP symbolic regression (lingp_symbreg):
 *  A linear GP example with Open BEAGLE
 *
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   lingp_symbreg/RegisterInstruction.cpp
 *  \brief  Implementation of the class RegisterInstruction.
 *  \author Christian Gagne
 */

#include "RegisterInstruction.hpp"

#include <cmath>

using namespace Beagle;


namespace
{

// The name of the instruction: Add, Sub, Mul or Div, then the registers, as in Mul_R0_R1.
std::string makeName(char inOperation, unsigned int inDestination, unsigned int inSource)
{
	std::string lName;
	switch(inOperation) {
		case '+': lName = "Add"; break;
		case '-': lName = "Sub"; break;
		case '*': lName = "Mul"; break;
		case '/': lName = "Div"; break;
		default: throw Beagle_RunTimeExceptionM(std::string("unknown operation '") + inOperation + "'");
	}
	return lName + "_R" + uint2str(inDestination) + "_R" + uint2str(inSource);
}

} // namespace


/*!
 *  \brief Constructs the instruction \f$r_d \leftarrow r_d \circ r_s\f$ and names it.
 *  \param inOperation Operation \f$\circ\f$: '+', '-', '*' or '/'.
 *  \param inDestination Index \f$d\f$ of the destination register.
 *  \param inSource Index \f$s\f$ of the source register.
 *  \throw Beagle::RunTimeException If the operation is not one of the four, or a
 *    register index is not below #LINGP_SYMBREG_REGISTERS.
 */
RegisterInstruction::RegisterInstruction(char inOperation, unsigned int inDestination, unsigned int inSource) :
	LinGP::Instruction(makeName(inOperation, inDestination, inSource)),
	mOperation(inOperation),
	mDestination(inDestination),
	mSource(inSource)
{
	if((inDestination >= LINGP_SYMBREG_REGISTERS) || (inSource >= LINGP_SYMBREG_REGISTERS))
		throw Beagle_RunTimeExceptionM("register index out of range in instruction " + getName());
}


/*!
 *  \brief Applies the operation to the registers, then executes the next instruction.
 *  \param ioContext Execution context; its first shared memory holds the
 *    #LINGP_SYMBREG_REGISTERS registers, as Beagle::Double objects.
 *
 *  See the class description.
 */
void RegisterInstruction::execute(LinGP::Context& ioContext)
{
	LinGP::Memory& lRegisters = *ioContext.getSharedMemories()[0];
	double&        lDestination = castObjectT<Double&>(*lRegisters[mDestination]).getWrappedValue();
	const double   lSource = castObjectT<const Double&>(*lRegisters[mSource]).getWrappedValue();
	switch(mOperation) {
		case '+': lDestination += lSource; break;
		case '-': lDestination -= lSource; break;
		case '*': lDestination *= lSource; break;
		default: lDestination = (std::fabs(lSource) < 0.001) ? 1.0 : (lDestination / lSource); break;
	}
	execNextInstruction(ioContext);
}
