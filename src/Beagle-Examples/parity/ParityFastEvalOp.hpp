/*
 *  Even-4 parity (parity):
 *  A GP example using ADFs with Open BEAGLE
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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle-Examples/parity/ParityFastEvalOp.hpp
 *  \brief  Definition of the class ParityFastEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 *
 *  Declares ParityFastEvalOp, the bit-parallel fitness function of the
 *  parity-fast example, the macro that fixes the number of inputs, and the
 *  description of the example (group ParityFast).
 */

/*!
 *  \defgroup ParityFast Even-4 parity with bit-parallel evaluation (parity-fast)
 *  \brief The parity problem of the parity example, evaluated 32 fitness cases
 *    per program execution with bitwise primitives.
 *
 *  A Boolean program run on one fitness case computes one bit. If the inputs are
 *  32-bit integers whose bit \e k holds the input of fitness case \e k, and the
 *  functions are bitwise (AND, OR, NAND and NOR applied to every bit at once),
 *  one execution of the program computes the output of 32 cases: bit \e k of
 *  the result is the program's output on case \e k. parity-fast applies this
 *  technique to the even parity problem of the parity example (group Parity):
 *  the 16 cases of even-4 parity take one execution instead of 16, and a
 *  problem with \f$2^n\f$ cases takes \f$\lceil 2^n / 32 \rceil\f$ executions.
 *
 *  \par Objective, terminals, functions, fitness
 *  As in the parity example, with the data type Beagle::Int in place of
 *  Beagle::Bool: IN0 to IN3 are Int tokens holding 32 cases each, and AND, OR,
 *  NAND and NOR are Beagle::GP::BitwiseAnd, Beagle::GP::BitwiseOr,
 *  Beagle::GP::BitwiseNand and Beagle::GP::BitwiseNor. The fitness is the
 *  fraction of the 16 cases right, in a Beagle::EC::FitnessSimple, and the
 *  stopping criteria are those of the configuration files.
 *
 *  \par How the program is built
 *  The program reads the configuration files of the parity example (it is built
 *  from the same directory and gets the same data files), so it keeps the names
 *  those files use:
 *  - the bitwise primitives are added to the primitive super set under the names
 *    AND, OR, NAND, NOR, NOT and XOR, replacing the Boolean primitives of the
 *    same names that the super set predefines; NOT and XOR are not in the
 *    default primitive set but a configuration file can list them;
 *  - the argument primitive `ARGB`, which the shipped files' `ADFB` and
 *    `MODULEB` read their arguments with, is replaced by an Int argument;
 *  - ParityFastEvalOp is registered under the name `ParityEvalOp`.
 *
 *  As in ParityMain.cpp, an ADF pair `ADFP`/`ARGP` (here with Int arguments) is
 *  added to the super set for configuration files that list it, and the
 *  packages are Beagle::GP::PackageBase and Beagle::STGP::PackageConstrained.
 *
 *  \par Reference
 *  John R. Koza, "Genetic Programming II: Automatic Discovery of Reusable
 *  Programs", MIT Press, 1994, pages 157-199.
 */


#ifndef ParityFastEvalOp_hpp
#define ParityFastEvalOp_hpp

#include "Beagle/GP.hpp"
#include <string>
#include <vector>

#define ParitySizeM 4   //!< Number of inputs of the parity problem (ParityFanInM in ParityEvalOp.hpp).


/*!
 *  \class ParityFastEvalOp ParityFastEvalOp.hpp "ParityFastEvalOp.hpp"
 *  \brief Evaluation operator of the even-4 parity that evaluates 32 fitness cases
 *    per execution of the program.
 *  \ingroup ParityFast
 *
 *  The technique is described in the group description (ParityFast). The
 *  operator's name is `ParityEvalOp`, the name the parity configuration files
 *  use.
 *
 *  \par Data layout
 *  The \f$R = 2^{\mathrm{ParitySizeM}}\f$ fitness cases (`mParityRows`) are
 *  packed in `mNumInts` \f$= \lceil R / 32 \rceil\f$ words of 32 bits: case
 *  \f$r = 32j + k\f$ is bit \e k of word \e j. `mInputs[i][j]` is word \e j of
 *  input IN\e i, and `mOutputs[j]` holds the expected outputs of word \e j.
 *  init() fills the inputs with fixed bit patterns:
 *  | Input | Word value | Bit \e k of word \e j |
 *  |---|---|---|
 *  | IN0 | `0x55555555` | 1 when bit 0 of \e k is 0 |
 *  | IN1 | `0x33333333` | 1 when bit 1 of \e k is 0 |
 *  | IN2 | `0x0F0F0F0F` | 1 when bit 2 of \e k is 0 |
 *  | IN3 | `0x00FF00FF` | 1 when bit 3 of \e k is 0 |
 *  | IN4 | `0x0000FFFF` | 1 when bit 4 of \e k is 0 |
 *  | IN\e i, \e i >= 5 | 0 or `0xFFFFFFFF` | 1 when bit \e i - 5 of \e j is 1 |
 *  so every combination of the inputs appears in exactly one case. The expected
 *  output word is the complement of the exclusive or of the input words: bit
 *  \e k is 1 when case \e k has an even number of true inputs. For even-4 parity,
 *  \f$R = 16\f$ and one word holds all the cases in its bits 0 to 15:
 *  \verbatim
    bit k            15 ...  3  2  1  0
    IN0 (0x5555)      0 ...  0  1  0  1
    IN1 (0x3333)      0 ...  0  0  1  1
    IN2 (0x0F0F)      0 ...  1  1  1  1
    IN3 (0x00FF)      0 ...  1  1  1  1
    expected output   1 ...  1  0  0  1
    \endverbatim
 *  Bits 16 to 31 repeat the same cases and are not counted.
 *
 *  \par Algorithm
 *  evaluate() runs the program once per word: it sets the tokens IN0 to IN3 to
 *  the word's input values, runs the individual, and counts the bits \e k, among
 *  the word's valid bits (32, or \f$R \bmod 32\f$ in a last partial word), where
 *  the result and the expected output agree. The fitness is that count divided
 *  by \f$R\f$, the same value as ParityEvalOp gives for the same program.
 *
 *  \par Threading and life cycle
 *  init() runs once, when the evolver initializes its operators. The tables are
 *  only read afterwards, and the token values are kept per thread
 *  (Beagle::GP::TokenT), so evaluate() may run in several OpenMP threads at once.
 */
class ParityFastEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! ParityFastEvalOp allocator type.
	typedef Beagle::AllocatorT<ParityFastEvalOp, Beagle::GP::EvaluationOp::Alloc>
		Alloc;
	//! ParityFastEvalOp handle type.
	typedef Beagle::PointerT<ParityFastEvalOp, Beagle::GP::EvaluationOp::Handle>
		Handle;
	//! ParityFastEvalOp bag type.
	typedef Beagle::ContainerT<ParityFastEvalOp, Beagle::GP::EvaluationOp::Bag>
		Bag;

	explicit ParityFastEvalOp();

	virtual void                    init(Beagle::System& ioSystem);
	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);

protected:
	std::vector<std::vector<Beagle::Int>> mInputs;      //!< Input words: mInputs[i][j] is word j of input INi.
	std::vector<Beagle::Int>              mOutputs;     //!< Expected output words, one bit per fitness case.
	unsigned int                          mNumInts;     //!< Number of 32-bit words per input.
	unsigned int                          mParityRows;  //!< Number of fitness cases, 2 to the power ParitySizeM.
};

#endif // ParityFastEvalOp_hpp
