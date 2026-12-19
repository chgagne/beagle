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
 *  \file   Beagle/GP/EvaluationOp.hpp
 *  \brief  Definition of the class GP::EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::EvaluationOp, the base class of the evaluation operators
 *  of GP programs.
 */

#ifndef Beagle_GP_EvaluationOp_hpp
#define Beagle_GP_EvaluationOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/EvaluationOp.hpp"
#include "Beagle/GP/Individual.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class EvaluationOp Beagle/GP/EvaluationOp.hpp "Beagle/GP/EvaluationOp.hpp"
 *  \brief Base class of the GP evaluation operators: computes the fitness of a
 *    program, usually by running it on a set of fitness cases.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  A GP application derives its evaluation operator from this class and defines
 *  evaluate(GP::Individual&, GP::Context&). The class adapts the generic
 *  Beagle::EvaluationOp to GP: it casts the individual and the context to their
 *  GP types, gives the primitives one slot of per-thread state for each thread
 *  before a deme is evaluated, and offers setValue() to set the input variables
 *  of the programs.
 *
 *  \par Writing an evaluation
 *  The usual evaluate() loops over the fitness cases. For each case it sets the
 *  terminals that stand for the inputs with setValue(), runs the individual
 *  (Beagle::GP::Individual::run(), which interprets tree 0), and compares the
 *  result with the expected output. The symbreg example does, for each sample
 *  \f$(x_i, y_i)\f$ (simplified):
 *  \code
 *  const Double lX(xi);
 *  setValue("X", lX, ioContext);
 *  Double lResult;
 *  inIndividual.run(lResult, ioContext);
 *  \endcode
 *  then accumulates \f$(y_i - \mathrm{lResult})^2\f$ and returns
 *  `new EC::FitnessSimple(1 / (1 + RMSE))`. The input terminals are
 *  usually Beagle::GP::TokenT primitives (the `X` of symbreg, the `IN0`, ... of
 *  parity), whose value is held per thread.
 *
 *  \par Threading and life cycle
 *  operate() is the generational entry point: it evaluates the individuals of
 *  the deme whose fitness is missing or invalid, in parallel under OpenMP
 *  (Beagle::EvaluationOp::operate()), each thread with its own context. Before
 *  that, it calls setNumberOfThreads() on the primitive super set (which forwards
 *  it to every primitive) and on itself, outside any parallel region; this is
 *  what lets Beagle::GP::TokenT, Beagle::GP::Argument and user primitives keep
 *  one value per thread. An evaluation operator whose own state is written
 *  during evaluation (a simulator, a buffer) keeps it in a Beagle::PerThreadT
 *  and overrides setNumberOfThreads() to resize it, as the ant example does.
 *  When the operator is used as a breeder, Beagle::EvaluationOp::breed() runs,
 *  one individual at a time per thread; a replacement strategy that breeds in
 *  parallel first calls prepareParallelBreeding(), which calls
 *  setNumberOfThreads() the same way, outside the parallel region. A serial
 *  breeding (steady-state evolution, OpenMP NONE) does not call it.
 *
 *  \sa Beagle::EvaluationOp, Beagle::GP::Individual, Beagle::GP::TokenT,
 *      Beagle::PerThreadT
 */
class EvaluationOp : public Beagle::EvaluationOp
{

public:

	//! GP::EvaluationOp allocator type.
	typedef AbstractAllocT<EvaluationOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! GP::EvaluationOp handle type.
	typedef PointerT<EvaluationOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! GP::EvaluationOp bag type.
	typedef ContainerT<EvaluationOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit EvaluationOp(std::string inName = "GP-EvaluationOp");
	//! Destructor.
	virtual ~EvaluationOp()
	{ }

	virtual Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context& ioContext);
	virtual void            operate(Deme& ioDeme, Beagle::Context& ioContext);
	virtual void            setNumberOfThreads(unsigned int inCount);
	virtual void            prepareParallelBreeding(unsigned int inNumThreads, Beagle::Context& ioContext);
	void                    setValue(std::string inName, const Object& inValue, GP::Context& ioContext) const;

	/*!
	 *  \brief Computes the fitness of a GP individual; defined by the application.
	 *  \param inIndividual Individual to evaluate.
	 *  \param ioContext GP context, already set to the individual and its deme;
	 *    under OpenMP, the calling thread's context.
	 *  \return Handle to a new fitness object, valid, of the type the application
	 *    uses (for example Beagle::EC::FitnessSimple or Beagle::GP::FitnessKoza).
	 *
	 *  See the class description for the usual structure.
	 */
	virtual Fitness::Handle evaluate(GP::Individual& inIndividual, GP::Context& ioContext) = 0;
};

}
}

#endif // Beagle_GP_EvaluationOp_hpp
