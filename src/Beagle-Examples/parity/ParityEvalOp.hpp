/*
 *  Even-4 parity (parity):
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
 *  \file   Beagle-Examples/parity/ParityEvalOp.hpp
 *  \brief  Definition of the class ParityEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares ParityEvalOp, the fitness function of the parity example, the
 *  macros that fix the problem size, and the description of the example (group
 *  Parity).
 */

/*!
 *  \defgroup Parity Even-4 parity (parity)
 *  \brief Tree-based GP on a Boolean problem, with automatically defined
 *    functions and modules available through the configuration files.
 *
 *  The example evolves a Boolean program, like the multiplexer example (group
 *  Multiplexer), and shows in addition how a program prepares its primitive
 *  super set (Beagle::GP::PrimitiveSuperSet) so that configuration files can
 *  redefine the primitive sets: with several trees per individual and ADFs
 *  (`parity-adfs.conf`) or with the modules of the evolutionary module
 *  acquisition, EMA (`parity-ema.conf`). The parity-fast program (group
 *  ParityFast) solves the same problem with bitwise primitives and reads the
 *  same configuration files.
 *
 *  \par Objective
 *  Find a program that computes the even-4 parity of four Boolean inputs: true
 *  when an even number of the inputs (0, 2 or 4) are true, false otherwise.
 *
 *  \par Terminal set
 *  - IN0, IN1, IN2 and IN3, the inputs (Bool tokens).
 *
 *  \par Function set
 *  - AND, OR, NAND, NOR (Beagle::GP::And, Beagle::GP::Or, Beagle::GP::Nand,
 *    Beagle::GP::Nor), two Bool arguments each.
 *
 *  \par Automatically defined functions
 *  None with the default configuration (`beagle.conf`: one tree per
 *  individual). With `parity-adfs.conf`, an individual has 1 to 4 trees: the
 *  main tree and up to three ADFs of 2 to 4 arguments, called through the
 *  library's `ADFB` primitive and reading their arguments with `ARGB` (the Bool
 *  pair of the primitive super set; see Beagle::GP::ADF).
 *
 *  \par Fitness cases
 *  All the \f$2^4 = 16\f$ combinations of the four inputs.
 *
 *  \par Fitness
 *  The fraction of the 16 cases for which the output is right, in a
 *  Beagle::EC::FitnessSimple (maximized, 1 for a correct program).
 *
 *  \par Stopping criteria
 *  When the evolution reaches the maximum number of generations
 *  (`ec.term.maxgen`), or when an individual gets all the fitness cases right
 *  (`TermMaxFitnessOp` with a fitness of 1, in every configuration file).
 *
 *  \par How the program is built
 *  ParityMain.cpp builds a Beagle::GP::PrimitiveSet of the four functions and the
 *  four input tokens and inserts it into a new Beagle::GP::PrimitiveSuperSet. It
 *  also adds to the super set an ADF generator `ADFP` with its Bool argument
 *  `ARGP`; they are not in the primitive set, so they are only available to a
 *  configuration file that lists them in its own `<GP-PrimitiveSet>` (the
 *  shipped files use `ADFB` and `ARGB` instead). Then it adds
 *  Beagle::GP::PackageBase with the super set, and Beagle::STGP::PackageConstrained
 *  for the constrained operators that ADFs and modules require
 *  (`GP-CrossoverConstrainedOp`, `GP-MutationStandardConstrainedOp`, ...); as
 *  the last package added, it also makes them the default crossover,
 *  initialization and mutation concepts. ParityEvalOp is registered under the
 *  name `ParityEvalOp`.
 *
 *  \par Configuration files
 *  `beagle.conf` is read first, automatically, when the program starts from the
 *  example directory; a file given with `-OBconf` is read after it and replaces
 *  what it redefines (the operator sets, the primitive sets, the register entries
 *  it lists).
 *  | File | Algorithm |
 *  |---|---|
 *  | `beagle.conf` | Koza's settings: 4000 individuals, tournaments of 7, crossover (`gp.cx.indpb` 0.9); the standard, shrink, swap and swap-subtree mutations are in the main loop with a probability of 0. Each operator is applied in turn to the whole deme. |
 *  | `parity-generational.conf` | Generational GP (`GenerationalOp`): crossover, standard, shrink and swap mutations, or reproduction. |
 *  | `parity-steadystate.conf` | The same breeder tree under `SteadyStateOp`. |
 *  | `parity-elitism.conf` | Generational GP with crossover and standard mutation, keeping the 5 best (`ec.elite.keepsize`), 1000 individuals, tournaments of 6; a tournament selection of the whole deme follows each generation. |
 *  | `parity-adfs.conf` | 1 to 4 trees per individual with ADFs, constrained operators. |
 *  | `parity-ema.conf` | One tree, with module acquisition (`GP-ModuleExpandOp`, `GP-ModuleCompressOp`) and the `MODULEB` module primitive, constrained operators. |
 *
 *  \par Reference
 *  John R. Koza, "Genetic Programming II: Automatic Discovery of Reusable
 *  Programs", MIT Press, 1994, pages 157-199.
 */


#ifndef ParityEvalOp_hpp
#define ParityEvalOp_hpp

#include "Beagle/GP.hpp"
#include <string>
#include <vector>

#define ParitySizeM 16  //!< Number of rows of the truth table: 2 to the power ParityFanInM.
#define ParityFanInM 4   //!< Number of inputs of the parity problem.


/*!
 *  \class ParityEvalOp ParityEvalOp.hpp "ParityEvalOp.hpp"
 *  \brief Evaluation operator of the even-4 parity: runs the program on the 16
 *    fitness cases and counts the right outputs.
 *  \ingroup Parity
 *
 *  For each fitness case, the operator sets the input tokens IN0 to IN3 with
 *  Beagle::GP::EvaluationOp::setValue(), runs the individual
 *  (Beagle::GP::Individual::run(), which executes tree 0; ADFs and modules are
 *  called from it) and compares the Bool result with the expected output.
 *
 *  \par Data layout
 *  init() builds the truth table and the input names (`mInputNames`) once. Case \e i (0 to ParitySizeM - 1) is the
 *  binary representation of \e i on ParityFanInM bits, most significant first:
 *  `mInputs[i][j]` is input IN\e j of case \e i, so IN0 is the most significant
 *  bit. `mOutputs[i]` is true when the number of true inputs is even. For example:
 *  \verbatim
      i   IN0 IN1 IN2 IN3   output
      0    0   0   0   0    1   (no true input)
      1    0   0   0   1    0
      3    0   0   1   1    1
     15    1   1   1   1    1
    \endverbatim
 *  The two macros must agree (\f$\mathrm{ParitySizeM} = 2^{\mathrm{ParityFanInM}}\f$);
 *  the main routine creates one input token per input from ParityFanInM.
 *
 *  \par Threading and life cycle
 *  init() runs once, when the evolver initializes its operators. The tables are
 *  only read afterwards, and the token values are kept per thread
 *  (Beagle::GP::TokenT), so evaluate() may run in several OpenMP threads at once.
 */
class ParityEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! ParityEvalOp allocator type.
	typedef Beagle::AllocatorT<ParityEvalOp, Beagle::GP::EvaluationOp::Alloc>
		Alloc;
	//! ParityEvalOp handle type.
	typedef Beagle::PointerT<ParityEvalOp, Beagle::GP::EvaluationOp::Handle>
		Handle;
	//! ParityEvalOp bag type.
	typedef Beagle::ContainerT<ParityEvalOp, Beagle::GP::EvaluationOp::Bag>
		Bag;

	explicit ParityEvalOp();

	virtual void                    init(Beagle::System& ioSystem);
	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);

protected:
	std::vector<std::vector<Beagle::Bool>> mInputs;   //!< Inputs of each fitness case, ParityFanInM per case (see the class description).
	std::vector<Beagle::Bool>              mOutputs;  //!< Expected output of each fitness case.
	std::vector<std::string>               mInputNames; //!< Names of the input tokens, IN0 to IN(ParityFanInM - 1), built by init().
};

#endif // ParityEvalOp_hpp
