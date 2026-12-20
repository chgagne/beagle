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
 *  \file   Beagle/Coev/GPEvaluationOp.hpp
 *  \brief  Definition of the class Coev::GPEvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Coev::GPEvaluationOp, the abstract co-evolutionary
 *  evaluation operator for GP populations.
 */

#ifndef Beagle_Coev_GPEvaluation_hpp
#define Beagle_Coev_GPEvaluation_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/EvaluationOp.hpp"
#include "Beagle/Coev/EvaluationOp.hpp"
#include "Beagle/GP.hpp"


namespace Beagle
{
namespace Coev
{

/*!
 *  \class GPEvaluationOp Beagle/Coev/GPEvaluationOp.hpp "Beagle/Coev/GPEvaluationOp.hpp"
 *  \brief Abstract co-evolutionary evaluation operator for GP populations.
 *  \ingroup COEVF
 *  \ingroup Op
 *
 *  A Beagle::Coev::EvaluationOp with setValue(), which sets the value of the
 *  named primitives (usually the variables of the trees, such as a
 *  Beagle::GP::TokenT named "X") before a tree is run in evaluateSets(), as
 *  Beagle::GP::EvaluationOp::setValue does in a plain GP evaluation. The
 *  protocol (makeSets(), evaluateSets(), sets, exchange) is that of
 *  Coev::EvaluationOp, described there. The operators of the non-GP
 *  populations of a co-evolution can derive from this class too, so that
 *  every population's evaluateSets() can run the trees (the example
 *  coev_symbreg does so for its population of training sets).
 *
 *  \par
 *  setValue() writes the primitives of the System of the context it is given:
 *  pass the context of the GP set (EvalSet::mContext), which is a
 *  Beagle::GP::Context, also when evaluateSets() runs in another population's
 *  thread. That thread then writes primitives of the GP population while the
 *  GP population waits in its blocking addSet().
 *
 *  \par
 *  While the exchange evaluates a round of sets (evaluatePendingSets()), the
 *  GP context of each set holds the primitive table that speeds up setValue()
 *  (see Beagle::GP::Context, Primitive table of an evaluation); the tables are
 *  emptied when evaluateSets() returns or throws.
 *
 *  \par
 *  evaluateSets() can evaluate the trees of a set in parallel with
 *  Coev::EvaluationOp::evaluateSetParallel, giving the GP context as the work
 *  context: each thread then gets a copy of it with its own primitive table,
 *  and the Beagle::GP::TokenT variables of its System get one value per
 *  thread, so that setValue() called with the thread's context sets the
 *  variables of that thread only. The example coev_symbreg does so.
 *
 *  \sa Beagle::Coev::EvaluationOp, Beagle::GP::EvaluationOp
 */
class GPEvaluationOp : public Beagle::Coev::EvaluationOp
{

public:

	//! Coev::GPEvaluationOp allocator type.
	typedef AbstractAllocT<GPEvaluationOp, Beagle::Coev::EvaluationOp::Alloc>
		Alloc;
	//! Coev::GPEvaluationOp handle type.
	typedef PointerT<GPEvaluationOp, Beagle::Coev::EvaluationOp::Handle>
		Handle;
	//! Coev::GPEvaluationOp bag type.
	typedef ContainerT<GPEvaluationOp, Beagle::Coev::EvaluationOp::Bag>
		Bag;

	explicit GPEvaluationOp(std::string inName = "Coev-GPEvaluationOp");
	//! Destructor.
	virtual ~GPEvaluationOp()
	{ }

	/*!
	 *  \brief Evaluates the individuals of the evaluation sets of all the populations.
	 *  \param ioSets Pending sets of the exchange, sorted by EvalSet::mID.
	 *
	 *  Problem-specific; same contract as Coev::EvaluationOp::evaluateSets. Use
	 *  setValue() to set the variables of the trees before running them.
	 */
	virtual void evaluateSets(EvalSetVector& ioSets) = 0;

	/*!
	 *  \brief Makes evaluation sets from individuals of the population and adds them to the exchange.
	 *  \param ioIndivBag Individuals to evaluate (the deme, or one bred individual).
	 *  \param ioContext Evolutionary context of the population.
	 *
	 *  Problem-specific; same contract as Coev::EvaluationOp::makeSets.
	 */
	virtual void makeSets(Beagle::Individual::Bag& ioIndivBag,
	                      Beagle::Context::Handle  ioContext) = 0;

	void setValue(const std::string& inName, const Object& inValue, GP::Context& ioContext) const;

	/*!
	 *  \brief Resolves an input variable once, for the evaluation in progress.
	 *  \param inName Name of the primitives (for example `X`).
	 *  \param ioContext Context of the evaluation.
	 *  \return The slot to give to setValue(const GP::InputSlot&, const Object&, GP::Context&),
	 *    valid in this evaluation only: bind again at each evaluation (see
	 *    Beagle::GP::InputSlot).
	 *  \throw Beagle::RunTimeException If no primitive set holds \p inName.
	 *
	 *  Since 4.1.0. Calls Beagle::GP::Context::bindInput().
	 */
	inline GP::InputSlot bindInput(const std::string& inName, GP::Context& ioContext) const
	{
		return ioContext.bindInput(inName);
	}

	/*!
	 *  \brief Sets the value of the primitives of a bound input.
	 *  \param inSlot Slot returned by bindInput() with the same context, in the same
	 *    evaluation.
	 *  \param inValue New value, passed to Beagle::GP::Primitive::setInputValue(); its
	 *    type must be the one the primitives hold.
	 *  \param ioContext Context of the evaluation; its thread index selects the
	 *    thread's value of a Beagle::GP::TokenT, as for setValue() by name.
	 *  \throw Beagle::RunTimeException In a Debug build, if \p inSlot was not bound
	 *    by \p ioContext in its current evaluation (Beagle::GP::Context::checkInputSlot()).
	 *
	 *  Since 4.1.0. Same effect as setValue() by name, without the lookup of the
	 *  name; no log message is written.
	 */
	inline void setValue(const GP::InputSlot& inSlot, const Object& inValue, GP::Context& ioContext) const
	{
#ifndef BEAGLE_NDEBUG
		ioContext.checkInputSlot(inSlot);
#endif // BEAGLE_NDEBUG
		const std::vector<GP::Primitive*>& lPrimitives = inSlot.getPrimitives();
		for(std::size_t i = 0; i < lPrimitives.size(); ++i) lPrimitives[i]->setInputValue(inValue, ioContext);
	}

protected:

	virtual void evaluatePendingSets(EvalSetVector& ioSets);
};

}
}


#endif // Beagle_Coev_GPEvaluation_hpp
