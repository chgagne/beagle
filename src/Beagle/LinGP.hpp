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
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/LinGP.hpp
 *  \brief  Umbrella header of the linear GP library.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Includes the Core and EC headers and every header of the LinGP library (link
 *  with `Beagle::LinGP`). It also defines the namespace Beagle::LinGP and the
 *  documentation groups of the library.
 */

/*!
 *  \namespace Beagle::LinGP
 *  \brief     Linear genetic programming: programs as sequences of instructions,
 *    their instruction sets, context and variation operators.
 *  \ingroup LinGPF
 */

/*!
 *  \defgroup LinGPF Linear GP Framework
 *  \brief Linear genetic programming, the `Beagle::LinGP` library.
 *
 *  In linear genetic programming an individual is a sequence of instructions
 *  executed one after the other, as in an imperative program, rather than a tree
 *  of nested function calls. The LinGP library represents each program as a
 *  vector of instruction handles (Beagle::LinGP::Program); an individual is a
 *  plain Beagle::Individual whose genotypes are programs. Program \e i of every
 *  individual draws its instructions from instruction set \e i
 *  (Beagle::LinGP::InstructionSet) of the system's
 *  Beagle::LinGP::InstructionSuperSet.
 *
 *  The library provides the mechanism only: there is no ready library of
 *  instructions and no shipped example. A program using it derives its
 *  instructions from Beagle::LinGP::Instruction (each instruction does its work
 *  in execute() and decides which instruction runs next), fills the instruction
 *  sets of the super set, adds a Beagle::LinGP::Package to the Beagle::System,
 *  and provides an evaluation operator derived from Beagle::LinGP::EvaluationOp
 *  that interprets the programs (Beagle::LinGP::Program::interpret()) with a
 *  Beagle::LinGP::Context. The package makes `LinGP-Context`, `LinGP-Program`,
 *  `LinGP-InitializationOp`, `LinGP-CrossoverOnePointOp` and `LinGP-MutationOp`
 *  the defaults of their concepts.
 *
 *  Programs keep the length they receive at initialization: the crossovers
 *  exchange instructions position by position (the one-point crossover also
 *  exchanges whole programs) and the mutation replaces instructions in place,
 *  so no operator of the library inserts or deletes instructions.
 */

/*!
 *  \defgroup LinGPPop LinGP Population
 *  \ingroup LinGPF
 *  \brief The linear GP genotype: a program, a vector of instructions.
 *
 *  A linear GP individual is a Beagle::Individual whose genotypes are
 *  Beagle::LinGP::Program objects, one per instruction set of the super set.
 *  See Beagle::LinGP::Program for the layout and for how a program is run.
 */

/*!
 *  \defgroup LinGPOp LinGP Operators
 *  \ingroup LinGPF
 *  \brief Evaluation, initialization, crossover and mutation operators for linear
 *    GP programs.
 *
 *  The crossovers are the generic EC one-point, two-point and uniform crossovers
 *  (Beagle::EC::CrossoverOnePointOpT and its siblings) applied to programs, with
 *  their own register keys; they keep program lengths. The initialization draws
 *  a length for each program and fills it with random instructions of its set;
 *  the mutation replaces each instruction, with a given probability, by a random
 *  instruction of the same set. The evaluation operator is abstract: the user
 *  writes the fitness computation.
 */

/*!
 *  \defgroup LinGPSys LinGP System
 *  \ingroup LinGPF
 *  \brief The linear GP evaluation context and the system components of linear GP.
 *
 *  Beagle::LinGP::Context extends the evolutionary context with what
 *  interpretation needs: the index of the instruction being executed, the count
 *  of instructions executed and its limit, and a bag of shared memories. The
 *  instruction sets are held by the system component
 *  Beagle::LinGP::InstructionSuperSet.
 */

/*!
 *  \defgroup Instructions LinGP Instructions
 *  \ingroup LinGPF
 *  \brief The linear GP instruction mechanism: instructions and instruction sets.
 *
 *  An instruction (Beagle::LinGP::Instruction) is an object with a name and an
 *  execute() method. Instructions are grouped by name in instruction sets
 *  (Beagle::LinGP::InstructionSet), one per program of an individual, and the
 *  sets in the instruction super set. Control flow is in the instructions: each
 *  one, after doing its work, calls the next instruction or jumps to another one
 *  (see Beagle::LinGP::Instruction).
 */

#ifndef Beagle_LinGP_hpp
#define Beagle_LinGP_hpp


// Beagle generic components

#include "Beagle/Core.hpp"

// GA framework

#include "Beagle/EC.hpp"

// Linear GP framework

#include "Beagle/LinGP/Instruction.hpp"
#include "Beagle/LinGP/Context.hpp"
#include "Beagle/LinGP/Memory.hpp"
#include "Beagle/LinGP/InstructionInline.hpp"
#include "Beagle/LinGP/InstructionSet.hpp"
#include "Beagle/LinGP/InstructionSuperSet.hpp"
#include "Beagle/LinGP/Program.hpp"
#include "Beagle/LinGP/EvaluationOp.hpp"
#include "Beagle/LinGP/CrossoverOnePointOp.hpp"
#include "Beagle/LinGP/CrossoverTwoPointsOp.hpp"
#include "Beagle/LinGP/CrossoverUniformOp.hpp"
#include "Beagle/LinGP/MutationOp.hpp"
#include "Beagle/LinGP/InitializationOp.hpp"
#include "Beagle/LinGP/Package.hpp"

#endif // Beagle_LinGP_hpp
