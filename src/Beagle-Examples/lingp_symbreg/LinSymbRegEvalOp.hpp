/*
 *  Linear GP symbolic regression (lingp_symbreg):
 *  Copyright (C) 2026 by Christian Gagne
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
 *  \file   lingp_symbreg/LinSymbRegEvalOp.hpp
 *  \brief  Definition of the class LinSymbRegEvalOp.
 *  \author Christian Gagne
 *
 *  Declares LinSymbRegEvalOp, the fitness function of the lingp_symbreg example,
 *  and holds the description of the example (group LinSymbReg).
 */

/*!
 *  \defgroup LinSymbReg Linear GP symbolic regression (lingp_symbreg)
 *  \brief Linear GP on a register machine: find a program that fits 20 samples
 *    of a quartic polynomial.
 *
 *  The problem of the symbreg example, solved with the LinGP module instead of
 *  tree-based GP. An individual is one Beagle::LinGP::Program, a sequence of
 *  register instructions; the example shows how to define instructions, fill
 *  the instruction super set, keep working memory in the LinGP context, and
 *  run a program from an evaluation operator.
 *
 *  \par Objective
 *  Find a program that computes \f$y = x^4 + x^3 + x^2 + x\f$ on 20 samples
 *  \f$(x_i, y_i)\f$, with the \f$x_i\f$ drawn uniformly in \f$[-1,1)\f$.
 *
 *  \par Machine
 *  Three registers of doubles. Before each run, \f$r_0 = x\f$, \f$r_1 = x\f$ and
 *  \f$r_2 = 1\f$; the program's result is \f$r_0\f$ after its last instruction.
 *  The instruction set holds the 36 instructions
 *  \f$r_d \leftarrow r_d \circ r_s\f$ for \f$\circ \in \{+, -, \times, /\}\f$
 *  (protected division) and \f$d, s \in \{0, 1, 2\}\f$ (RegisterInstruction).
 *  The six instructions `Add_R0_R2`, `Mul_R0_R1`, `Add_R0_R2`, `Mul_R0_R1`,
 *  `Add_R0_R2`, `Mul_R0_R1` compute the target in Horner form,
 *  \f$x(1 + x(1 + x(1 + x)))\f$, exactly as the samples are computed.
 *
 *  \par Fitness cases
 *  The 20 samples, drawn once per run and kept in a Beagle::DataSetRegression
 *  component (see LinSymbRegEvalOp::init()).
 *
 *  \par Fitness
 *  \f$1 / (1 + \mathrm{RMSE})\f$, where RMSE is the root mean square error on the
 *  samples, in a Beagle::EC::FitnessSimple (maximized; 1 only for an exact fit).
 *
 *  \par Stopping criteria
 *  When the evolution reaches the maximum number of generations, or when a
 *  program fits the samples exactly (`TermMaxFitnessOp` with a fitness of 1).
 *
 *  \par How the program is built
 *  LinSymbRegMain.cpp adds Beagle::LinGP::Package to a new Beagle::System, inserts
 *  an instruction set of the 36 instructions into the system's
 *  Beagle::LinGP::InstructionSuperSet (one set: one program per individual), adds
 *  an empty Beagle::DataSetRegression component and registers
 *  LinSymbRegEvalOp under the name `LinSymbRegEvalOp`. Without `-OBconf`, the run
 *  uses the default algorithm, Beagle::EC::AlgoSequential, with the LinGP
 *  operators set as concepts by the package.
 *
 *  \par Configuration files
 *  | File | Algorithm |
 *  |---|---|
 *  | `lingp_symbreg-generational.conf` | Generational linear GP (`GenerationalOp`): one-point crossover, instruction mutation, or reproduction; programs of 5 to 20 instructions, 500 individuals. |
 *
 *  \par Restart
 *  Each milestone holds the system, with the data set and the instruction super
 *  set (`LinGP-InstructionSuperSet`), and the programs, written as the names of
 *  their instructions; a run restarted from it (`-OBms.restart.file`) reads them
 *  back and goes on as the uninterrupted run.
 */

#ifndef LinSymbRegEvalOp_hpp
#define LinSymbRegEvalOp_hpp

#include "Beagle/LinGP.hpp"


/*!
 *  \class LinSymbRegEvalOp LinSymbRegEvalOp.hpp "LinSymbRegEvalOp.hpp"
 *  \brief Evaluation operator of the linear GP symbolic regression: root mean
 *    square error of the program on the samples, as \f$1/(1+\mathrm{RMSE})\f$.
 *  \ingroup LinSymbReg
 *
 *  The samples live in the system's Beagle::DataSetRegression component, as in
 *  the symbreg example: init() finds the component and fills it only if it is
 *  empty, so that a run restarted from a milestone keeps its samples.
 *
 *  \par Algorithm
 *  For each sample \f$(x_i, y_i)\f$, \f$i = 1, \ldots, n\f$: set the registers to
 *  \f$r_0 = r_1 = x_i\f$ and \f$r_2 = 1\f$, interpret the program
 *  (Beagle::LinGP::Program::interpret()), read \f$\hat y_i = r_0\f$ and accumulate
 *  the squared error \f$(y_i - \hat y_i)^2\f$. The fitness is
 *  \f[ \frac{1}{1 + \sqrt{\frac{1}{n}\sum_{i=1}^{n} (y_i - \hat y_i)^2}}, \f]
 *  between 0 and 1; an RMSE that is not finite (an overflow) gives the fitness 0.
 *
 *  \par Threading and life cycle
 *  init() runs once, when the evolver initializes its operators, after the
 *  randomizer is seeded, so the samples depend on `ec.rand.seed`. The registers
 *  are a Beagle::LinGP::Memory in the shared memories of the context, created by
 *  the first evaluation that finds them missing, with a Beagle::Double::Alloc
 *  as cell allocator; each OpenMP thread has its own copy of the context, whose
 *  memory clones the registers, so evaluate() may run in several threads at
 *  once.
 */
class LinSymbRegEvalOp : public Beagle::LinGP::EvaluationOp
{

public:

	//! LinSymbRegEvalOp allocator type.
	typedef Beagle::AllocatorT<LinSymbRegEvalOp, Beagle::LinGP::EvaluationOp::Alloc> Alloc;
	//! LinSymbRegEvalOp handle type.
	typedef Beagle::PointerT<LinSymbRegEvalOp, Beagle::LinGP::EvaluationOp::Handle> Handle;
	//! LinSymbRegEvalOp bag type.
	typedef Beagle::ContainerT<LinSymbRegEvalOp, Beagle::LinGP::EvaluationOp::Bag> Bag;

	LinSymbRegEvalOp();

	using Beagle::LinGP::EvaluationOp::evaluate;
	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual&     inIndividual,
	                                         Beagle::LinGP::Context& ioContext);
	virtual void                    init(Beagle::System& ioSystem);

protected:

	Beagle::DataSetRegression::Handle mDataSet;  //!< The system's data set component, found by init().
};

#endif // LinSymbRegEvalOp_hpp
