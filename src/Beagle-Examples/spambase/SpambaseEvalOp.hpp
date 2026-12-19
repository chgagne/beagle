/*
 *  SPAM e-mail database (spambase):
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
 *  \file   Beagle-Examples/spambase/SpambaseEvalOp.hpp
 *  \brief  Definition of the class SpambaseEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares SpambaseEvalOp, the fitness function of the spambase example, the
 *  size of its evaluation sample, and the description of the example (group
 *  Spambase).
 */

/*!
 *  \defgroup Spambase Spam classification with strongly-typed GP (spambase)
 *  \brief Strongly-typed GP on a classification data set: programs that mix
 *    real-valued features and Boolean tests to recognize spam.
 *
 *  The example shows strongly-typed GP (STGP) in Open BEAGLE. The programs
 *  handle two data types, Beagle::Double (the e-mail features and arithmetic) and
 *  Beagle::Bool (comparisons and logic), and must return a Bool. Each primitive
 *  declares the types of its arguments and of its result (getArgType() and
 *  getReturnType()), the primitive set declares the type of the tree root, and
 *  the constrained operators of the STGP library only build and modify trees
 *  whose types match. The example also shows how to load a data set into a
 *  system component (Beagle::DataSetClassification) and read it from the
 *  evaluation operator.
 *
 *  It is a demonstration of the framework, not a sound machine learning setup:
 *  there is no separate test set, and the fitness of each individual is measured
 *  once, on a random sample.
 *
 *  \par Objective
 *  Find a program that predicts whether an e-mail is spam from 57 features
 *  extracted from it (word and character frequencies, lengths of runs of
 *  capital letters). The program returns true for spam.
 *
 *  \par Terminal set
 *  - IN0, IN1, ..., IN56: the e-mail features (Double tokens).
 *  - FALSE and TRUE: two Boolean constants (named 0 and 1 before 4.0; those names
 *    are still accepted when reading).
 *  - EPR: ephemeral constants drawn uniformly in \f$[0,100)\f$ (Double,
 *    EphemeralPercent).
 *
 *  \par Function set
 *  | Name | Arguments | Result | Class |
 *  |---|---|---|---|
 *  | AND, OR | Bool, Bool | Bool | Beagle::GP::And, Beagle::GP::Or |
 *  | NOT | Bool | Bool | Beagle::GP::Not |
 *  | ADD, SUB, MUL, DIV | Double, Double | Double | Beagle::GP::Add, Beagle::GP::Subtract, Beagle::GP::Multiply, Beagle::GP::Divide (protected) |
 *  | LT | Double, Double | Bool | LessThan (\f$a < b\f$) |
 *  | EQ | Double, Double | Bool | EqualTo (\f$a = b\f$) |
 *  | IF | Bool, Double, Double | Double | IfThenElse |
 *
 *  \par Fitness cases
 *  A random sample of 400 e-mails (Spambase_TestSize) from the data set, drawn
 *  again for each evaluation; all the data set when it has fewer rows.
 *
 *  \par Fitness
 *  The fraction of the sampled e-mails classified right, in a
 *  Beagle::EC::FitnessSimple (maximized).
 *
 *  \par Stopping criteria
 *  When an individual classifies its whole sample right (fitness 1) or when the
 *  evolution reaches the maximum number of generations; the hill-climbing
 *  configuration stops after 25000 evaluations instead
 *  (`TermMaxEvalsOp`, `ec.term.maxevals`).
 *
 *  \par How the program is built
 *  SpambaseMain.cpp builds a Beagle::GP::PrimitiveSet whose root type is Bool
 *  (the constructor's argument), with the primitives above, and gives it to
 *  Beagle::STGP::PackageConstrained, which brings the GP package and makes the
 *  constrained operators the default initialization, crossover and mutation. It
 *  reads `spambase.data` from the current directory into a
 *  Beagle::DataSetClassification named `DataSet` and adds it to the system
 *  (Beagle::DataSetClassification::readCSV(): one e-mail per line, 57 features
 *  then the class, 1 for spam), then registers SpambaseEvalOp under the name
 *  `SpambaseEvalOp`. The program must therefore run from the example
 *  directory.
 *
 *  \par Configuration files
 *  | File | Algorithm |
 *  |---|---|
 *  | `beagle.conf` | Read automatically: constrained initialization, then each generation tournament selection, constrained crossover and four constrained mutations applied in turn to the whole deme. |
 *  | `spambase-generational.conf` | Generational GP (`GenerationalOp`): constrained crossover, standard, shrink or swap mutation, or reproduction. |
 *  | `spambase-steadystate.conf` | The same breeder tree under `SteadyStateOp`. |
 *  | `spambase-hillclimbing.conf` | Hill climbing: one individual, the best of a random population enlarged by `OversizeOp` (`ec.oversize.ratio` 100) and cut back by `DecimateOp`; each generation, 10 mutants of it (insert, swap or shrink mutation), the best of which replaces it (`MuCommaLambdaOp`); 25000 evaluations. |
 *
 *  \par Reference
 *  The Spambase data set of the UCI Machine Learning Repository,
 *  http://www.ics.uci.edu/~mlearn/MLRepository.html (see `spambase.names` and
 *  `spambase.info` in the example directory).
 */

#ifndef SpambaseEvalOp_hpp
#define SpambaseEvalOp_hpp

#include "Beagle/GP.hpp"
#include <string>
#include <vector>

#define Spambase_TestSize 400  //!< Number of e-mails sampled for each evaluation.
#define Spambase_Inputs 57     //!< Number of input tokens, IN0 to IN56, that the main routine inserts.


/*!
 *  \class SpambaseEvalOp SpambaseEvalOp.hpp "SpambaseEvalOp.hpp"
 *  \brief Evaluation operator of the spambase example: classification rate of the
 *    program on a random sample of the e-mails.
 *  \ingroup Spambase
 *
 *  The operator finds the data set as the system component named `DataSet`, a
 *  Beagle::DataSetClassification that the main routine filled. It keeps no
 *  reference to it between evaluations.
 *
 *  \par Algorithm
 *  For each evaluation:
 *  1. shuffle the indices of all the samples with the system's randomizer
 *     (Beagle::randomShuffle()) and keep the first Spambase_TestSize, or all of
 *     them when the data set is smaller;
 *  2. for each sample kept, set the token IN\e j to feature \e j, run the
 *     program (Beagle::GP::Individual::run()) and compare its Bool result with
 *     the class (true for class 1);
 *  3. return the number of right answers divided by the sample size.
 *
 *  The sample differs from one evaluation to the next, so two individuals are
 *  not measured on the same e-mails, and an individual keeps the fitness of its
 *  one sample until a variation invalidates it. Each evaluation draws from the
 *  randomizer: the order of the evaluations is part of a run's random sequence.
 *
 *  Blank lines of the data file are skipped by
 *  Beagle::DataSetClassification::readCSV(). A sample with no feature (a line
 *  that holds the class alone) sets no token: the program then runs on the
 *  token values of the previous sample. An empty data set throws a Beagle::RunTimeException
 *  (since 4.0; it gave an empty sample and a fitness of 0/0, a NaN).
 *
 *  \par Threading and life cycle
 *  The data set is only read, the token values are kept per thread
 *  (Beagle::GP::TokenT), and Beagle::System::getRandomizer() returns the
 *  calling thread's randomizer, so evaluate() may run in several OpenMP threads
 *  at once.
 */
class SpambaseEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! SpambaseEvalOp allocator type.
	typedef Beagle::AllocatorT<SpambaseEvalOp, Beagle::GP::EvaluationOp::Alloc> Alloc;
	//! SpambaseEvalOp handle type.
	typedef Beagle::PointerT<SpambaseEvalOp, Beagle::GP::EvaluationOp::Handle> Handle;
	//! SpambaseEvalOp bag type.
	typedef Beagle::ContainerT<SpambaseEvalOp, Beagle::GP::EvaluationOp::Bag> Bag;

	SpambaseEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);

protected:
	std::vector<std::string> mInputNames; //!< Names of the input tokens, IN0 to IN56 (Spambase_Inputs), built once.
};

#endif // SpambaseEvalOp_hpp
