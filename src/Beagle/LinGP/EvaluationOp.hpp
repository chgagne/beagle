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
 *  \file   Beagle/LinGP/EvaluationOp.hpp
 *  \brief  Definition of the class LinGP::EvaluationOp.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::EvaluationOp, the abstract base class of linear GP
 *  evaluation operators.
 */

#ifndef Beagle_LinGP_EvaluationOp_hpp
#define Beagle_LinGP_EvaluationOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/EvaluationOp.hpp"
#include "Beagle/LinGP/Context.hpp"


namespace Beagle
{
namespace LinGP
{

/*!
 *  \class EvaluationOp Beagle/LinGP/EvaluationOp.hpp "Beagle/LinGP/EvaluationOp.hpp"
 *  \brief Abstract linear GP evaluation operator: evaluate() receives a
 *    Beagle::LinGP::Context.
 *  \ingroup LinGPF
 *  \ingroup LinGPOp
 *
 *  The only addition to Beagle::EvaluationOp is a typed entry point: the
 *  general evaluate() casts the context to Beagle::LinGP::Context and calls the
 *  pure virtual evaluate(Beagle::Individual&, LinGP::Context&), which the user
 *  implements. Beagle::EvaluationOp::operate() sets the context's individual
 *  to the evaluated one before each call (in a breeder tree, the selection
 *  breeder sets it to the individual it returns), so the implementation can
 *  interpret the individual's programs directly, as
 *  Beagle::LinGP::Program::interpret() requires; for example:
 *  \code
 *  Fitness::Handle MyEvalOp::evaluate(Beagle::Individual& inIndividual, LinGP::Context& ioContext)
 *  {
 *      LinGP::Program& lProgram = castObjectT<LinGP::Program&>(*inIndividual[0]);
 *      ioContext.setExecLimit(100);  // bound each interpretation
 *      // ... set the inputs, for example in the context's shared memories
 *      lProgram.interpret(ioContext);
 *      // ... read the outputs and compute the fitness
 *      return new EC::FitnessSimple(lValue);
 *  }
 *  \endcode
 *  The constructor's name argument is the operator's name in the configuration
 *  file; a subclass passes its own.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EvaluationOp: under OpenMP, the individuals of a deme are
 *  evaluated in parallel, each thread with its own clone of the context (see
 *  Beagle::LinGP::Context for what the clone shares), so evaluate() must not
 *  change shared state without synchronization.
 *
 *  \sa Beagle::EvaluationOp, Beagle::LinGP::Program::interpret()
 */
class EvaluationOp : public Beagle::EvaluationOp
{

public:

	//! LinGP::EvaluationOp allocator type.
	typedef AbstractAllocT<EvaluationOp, Beagle::EvaluationOp::Alloc> Alloc;
	//! LinGP::EvaluationOp handle type.
	typedef PointerT<EvaluationOp, Beagle::EvaluationOp::Handle> Handle;
	//! LinGP::EvaluationOp bag type.
	typedef ContainerT<EvaluationOp, Beagle::EvaluationOp::Bag> Bag;

	/*!
	 *  \brief Constructs a linear GP evaluation operator.
	 *  \param inName Name of the operator, its XML tag in the configuration file.
	 */
	explicit EvaluationOp(std::string inName = "LinGP-EvaluationOp") :
		Beagle::EvaluationOp(inName)
	{ }
	//! Destructor.
	virtual ~EvaluationOp()
	{ }

	/*!
	 *  \brief Casts the context to a linear GP context and calls the typed evaluate().
	 *  \param inIndividual Individual evaluated.
	 *  \param ioContext Evolutionary context; it must be a Beagle::LinGP::Context.
	 *  \return The fitness returned by the typed evaluate().
	 *  \throw Beagle::BadCastException In a Debug build, if \p ioContext is not a
	 *    Beagle::LinGP::Context.
	 */
	virtual Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context& ioContext)
	{
		return evaluate(inIndividual, castObjectT<LinGP::Context&>(ioContext));
	}

	/*!
	 *  \brief Computes the fitness of a linear GP individual; implemented by the user.
	 *  \param inIndividual Individual evaluated; its genotypes are
	 *    Beagle::LinGP::Program objects.
	 *  \param ioContext Linear GP context, with \p inIndividual as its individual.
	 *  \return Handle to a new fitness object for the individual.
	 */
	virtual Fitness::Handle evaluate(Beagle::Individual& inIndividual, LinGP::Context& ioContext) = 0;
};

}
}

#endif // Beagle_LinGP_EvaluationOp_hpp
