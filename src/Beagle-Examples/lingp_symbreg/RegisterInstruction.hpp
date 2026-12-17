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
 *  \file   lingp_symbreg/RegisterInstruction.hpp
 *  \brief  Definition of the class RegisterInstruction.
 *  \author Christian Gagne
 *
 *  Declares RegisterInstruction, the instruction of the lingp_symbreg register
 *  machine, and the number of registers of that machine.
 */

#ifndef RegisterInstruction_hpp
#define RegisterInstruction_hpp

#include "Beagle/LinGP.hpp"

#include <string>


//! Number of registers of the lingp_symbreg machine: r0 (input and output), r1 (input) and r2 (constant 1).
#define LINGP_SYMBREG_REGISTERS 3


/*!
 *  \class RegisterInstruction RegisterInstruction.hpp "RegisterInstruction.hpp"
 *  \brief Arithmetic instruction of a register machine: \f$r_d \leftarrow r_d \circ r_s\f$.
 *  \ingroup LinSymbReg
 *
 *  The instruction applies one of the operations +, -, * or the protected
 *  division / to a destination register \f$r_d\f$ and a source register
 *  \f$r_s\f$, and stores the result in \f$r_d\f$; \f$d\f$ and \f$s\f$ may be the
 *  same register (\f$r_0 \leftarrow r_0 \cdot r_0\f$ squares \f$r_0\f$). Its name, and
 *  so its XML tag, spells the operation and the registers, for example
 *  `Mul_R0_R1` for \f$r_0 \leftarrow r_0 \cdot r_1\f$.
 *
 *  \par Algorithm
 *  execute() reads the registers from the first shared memory of the context
 *  (Beagle::LinGP::Context::getSharedMemories(), filled by LinSymbRegEvalOp),
 *  updates the destination, then executes the next instruction of the program
 *  (Beagle::LinGP::Instruction::execNextInstruction()). The division returns 1
 *  when the absolute value of the divisor is below 0.001, as the protected
 *  division of tree-based GP (Beagle::GP::DivideT).
 *
 *  \par Threading and life cycle
 *  The instruction holds no state but its operation and register indices:
 *  every program shares the one instance of the instruction set
 *  (Beagle::LinGP::Instruction::giveReference() returns it), and the
 *  registers live in the context, so programs may run in several OpenMP
 *  threads at once.
 */
class RegisterInstruction : public Beagle::LinGP::Instruction
{

public:

	//! RegisterInstruction allocator type.
	typedef Beagle::AbstractAllocT<RegisterInstruction, Beagle::LinGP::Instruction::Alloc> Alloc;
	//! RegisterInstruction handle type.
	typedef Beagle::PointerT<RegisterInstruction, Beagle::LinGP::Instruction::Handle> Handle;
	//! RegisterInstruction bag type.
	typedef Beagle::ContainerT<RegisterInstruction, Beagle::LinGP::Instruction::Bag> Bag;

	RegisterInstruction(char inOperation, unsigned int inDestination, unsigned int inSource);
	//! Destructor.
	virtual ~RegisterInstruction()
	{ }

	virtual void execute(Beagle::LinGP::Context& ioContext);

protected:

	char         mOperation;    //!< Operation: '+', '-', '*' or '/'.
	unsigned int mDestination;  //!< Index of the destination register, also the first operand.
	unsigned int mSource;       //!< Index of the source register, the second operand.
};

#endif // RegisterInstruction_hpp
