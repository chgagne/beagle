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

	void setValue(std::string inName, const Object& inValue, GP::Context& ioContext) const;
};

}
}


#endif // Beagle_Coev_GPEvaluation_hpp
