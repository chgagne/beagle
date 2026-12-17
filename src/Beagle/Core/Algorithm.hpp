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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/Algorithm.hpp
 *  \brief  Definition of the class Algorithm.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Algorithm, the interface of the objects that fill an evolver
 *  with a default set of operators.
 */

#ifndef Beagle_Core_Algorithm_hpp
#define Beagle_Core_Algorithm_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"


namespace Beagle
{


/*!
 *  \class Algorithm Beagle/Core/Algorithm.hpp "Beagle/Core/Algorithm.hpp"
 *  \brief Fills an evolver with the operators of an evolutionary algorithm, the
 *    default when the configuration names none.
 *  \ingroup Core
 *
 *  An algorithm is a recipe: its configure() method builds the bootstrap and
 *  main-loop operator sets of a Beagle::Evolver for one kind of evolution, using
 *  the operators that the packages of the system registered in the
 *  Beagle::Factory. For example Beagle::EC::AlgoSequential takes its operators
 *  from factory concepts such as `InitializationOp`, `EvaluationOp`,
 *  `SelectionOp`, `CrossoverOp` and `MutationOp`, so the same algorithm serves
 *  every representation.
 *
 *  \par How it is used
 *  Each package sets the factory concept `Algorithm` to its default algorithm
 *  (Beagle::EC::Package sets `AlgoSequential`; the ES, SAES, CMA and EMO packages
 *  set their own; a package's dependencies are configured before it, so the
 *  package added last wins). When the evolver is initialized
 *  (Evolver::initialize()), it allocates the algorithm of that concept and calls
 *  configure(), after the system components have registered their parameters and
 *  before any configuration file is read. If the concept has no allocator, the
 *  evolver stays empty. A configuration file that has an `<Evolver>` element with
 *  `<BootStrapSet>` or `<MainLoopSet>` then replaces the sets the algorithm built,
 *  so the algorithm only matters when the configuration does not give the
 *  operators.
 *
 *  An algorithm object is used once and discarded; it has no parameters of its
 *  own. The operators it adds register their parameters later, with the evolver's.
 */
class Algorithm : public NamedObject
{

public:

	//! Algorithm allocator type.
	typedef AbstractAllocT<Algorithm, Object::Alloc> Alloc;
	//! Algorithm handle type.
	typedef PointerT<Algorithm, Object::Handle> Handle;
	//! Algorithm bag type.
	typedef ContainerT<Algorithm, Object::Bag> Bag;

	explicit Algorithm(std::string inName = "UnnamedAlgorithm");
	//! Destroys the algorithm.
	virtual ~Algorithm()
	{ }

	/*!
	 *  \brief Sets the operator sets of an evolver for this algorithm.
	 *  \param ioEvolver Evolver whose bootstrap and main-loop sets are filled.
	 *  \param ioSystem System whose factory provides the operators.
	 */
	virtual void configure(Evolver& ioEvolver, System& ioSystem) = 0;
};

}

#endif // Beagle_Core_Algorithm_hpp
