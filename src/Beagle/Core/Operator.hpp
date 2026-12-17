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
 *  \file   Beagle/Core/Operator.hpp
 *  \brief  Definition of the class Operator.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Operator, the base class of the evolutionary operators, and
 *  defines the \ref Op group.
 */

/*!
 *  \defgroup Op Operators and Evolvers
 *  \ingroup Core
 *  \brief The operators that make up an evolutionary algorithm, and the evolver that applies them.
 *
 *  An evolutionary algorithm in Open BEAGLE is not a fixed loop in the code: it is
 *  a list of operators, chosen at run time, that the evolver applies in turn to
 *  each deme of the population. Every step of a generation (initialization,
 *  evaluation, selection, variation, replacement, statistics, termination tests,
 *  milestones, migration) is an operator, a subclass of Beagle::Operator that
 *  implements Operator::operate(Deme&, Context&). Changing the algorithm means
 *  changing the list, in the C++ program or in a configuration file.
 *
 *  \par Evolver and operator sets
 *  Beagle::Evolver holds two ordered operator sets. The bootstrap set is applied
 *  at generation 0, to each deme in turn; the main-loop set is applied at each
 *  later generation, to each deme in turn, until an operator clears the
 *  context's continue flag (a termination operator, typically). Each set is
 *  written in the `<Evolver>` element of a configuration file, one element
 *  per operator, named as the operator is known to the factory:
 *  \code{.xml}
 *  <Evolver>
 *    <BootStrapSet>
 *      <BitStr-InitUniformOp/>
 *      <OneMaxEvalOp/>
 *      <StatsCalcFitnessSimpleOp/>
 *      <TermMaxGenOp/>
 *    </BootStrapSet>
 *    <MainLoopSet>
 *      <GenerationalOp> ... </GenerationalOp>
 *      <StatsCalcFitnessSimpleOp/>
 *      <TermMaxGenOp/>
 *    </MainLoopSet>
 *  </Evolver>
 *  \endcode
 *  Each element creates its own operator object, so an operator named twice
 *  is two objects; the parameters they register in the system's register are
 *  shared, as explained in Beagle::Register. One object is applied to every
 *  deme. Operators that hold other operators, such as the replacement
 *  strategies with their breeder trees (Beagle::ReplacementStrategyOp,
 *  Beagle::BreederOp), read their children from the nested elements. When no
 *  configuration file sets the operators, the evolver uses the default
 *  algorithm of the packages loaded (Beagle::Algorithm).
 *
 *  \par Life cycle of an operator
 *  A program builds a Beagle::System, adds packages to it, then calls
 *  Beagle::Evolver::initialize() and Beagle::Evolver::evolve():
 *  1. The operator is created, by the program or by the factory when the
 *     `<Evolver>` element is read (Operator::readWithSystem() then reads its
 *     attributes and children).
 *  2. Operator::registerParams() is called once: the operator registers the
 *     parameters it uses and keeps the handles returned. The system is not
 *     ready yet: the configuration files and the command line have not been
 *     read, so values must not be used, and the randomizer must not be drawn
 *     from (its seed may still change). Only add things to the system here.
 *  3. The configuration and the command line are read; they change the
 *     register values in place.
 *  4. The system components are initialized (the randomizer is seeded), then
 *     Operator::init() is called once on each operator: values can now be
 *     read and checked, and derived state built.
 *  5. Operator::operate() is called on each deme, at each generation.
 *  The evolver records steps 2 and 4 with the flags of setRegisteredFlag() and
 *  setInitializedFlag(), so that an operator present in both sets, or
 *  initialized by another one, is not registered or initialized twice.
 *
 *  \par Threading
 *  The evolver calls operate() from the main thread. With OpenMP
 *  (BEAGLE_OMP_MODE STATIC or DYNAMIC), the operators that process individuals
 *  (evaluation, selection, crossover, mutation) run their own parallel loops,
 *  with one cloned context per thread; see Beagle::OpenMP.
 */


#ifndef Beagle_Core_Operator_hpp
#define Beagle_Core_Operator_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/NamedObject.hpp"

namespace Beagle
{

// Forward declaration.
class Deme;
class Context;
class System;
class OperatorMap;


/*!
 *  \class Operator Beagle/Core/Operator.hpp "Beagle/Core/Operator.hpp"
 *  \brief Abstract base class of the evolutionary operators: one step applied to a deme.
 *  \ingroup Core
 *  \ingroup Op
 *
 *  A subclass implements operate(), and overrides registerParams() and init()
 *  when it has parameters, and readWithSystem() and write() when its XML
 *  element has attributes or children. The life cycle (registerParams(), then
 *  init(), then operate() at each generation) is described in \ref Op.
 *
 *  The operator's name, from Beagle::NamedObject, is the name under which the
 *  factory knows it, such as "SelectTournamentOp" or "BitStr-InitUniformOp", and
 *  the name of its XML element. When the evolver reads an operator, it sets the
 *  name to the current name of the class, so that an operator read under a
 *  legacy name is written back under the current one.
 *
 *  \par XML
 *  The base class reads and writes an empty element named after the operator:
 *  \code{.xml}
 *  <TermMaxGenOp/>
 *  \endcode
 *
 *  \sa Beagle::Evolver, Beagle::BreederOp, Beagle::Register
 */
class Operator : public NamedObject
{

public:

	//! Operator allocator type.
	typedef AbstractAllocT<Operator, NamedObject::Alloc> Alloc;
	//! Operator handle type.
	typedef PointerT<Operator, NamedObject::Handle> Handle;
	//! Operator bag type.
	typedef ContainerT<Operator, NamedObject::Bag> Bag;

	explicit Operator(std::string inName);
	//! Destructor.
	virtual ~Operator()
	{ }

	/*!
	 *  \brief Applies the operator to a deme.
	 *  \param ioDeme Deme the operator works on.
	 *  \param ioContext Evolutionary context: system, generation, deme index,
	 *    continue flag; the evolver has set its deme to \p ioDeme.
	 *
	 *  Called by Beagle::Evolver::evolve() for each deme at each generation, after
	 *  registerParams() and init().
	 */
	virtual void operate(Deme& ioDeme, Context& ioContext) = 0;

	virtual void init(System& ioSystem);
	virtual void read(Beagle::XML::ConstIterator);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Tests whether registerParams() has been called on this operator.
	 *  \return The flag set by setRegisteredFlag().
	 */
	bool hasRegisteredParams(void)
	{
		return mRegistered;
	}

	/*!
	 *  \brief Tests whether init() has been called on this operator.
	 *  \return The flag set by setInitializedFlag().
	 */
	bool isInitialized(void)
	{
		return mInitialized;
	}

	/*!
	 *  \brief Records whether registerParams() has been called.
	 *  \param inValue New value of the flag.
	 *
	 *  Set by the caller of registerParams() (the evolver, or an operator that
	 *  registers the parameters of its children), not by registerParams() itself.
	 */
	void setRegisteredFlag(bool inValue = true)
	{
		mRegistered = inValue;
	}

	/*!
	 *  \brief Records whether init() has been called.
	 *  \param inValue New value of the flag.
	 *
	 *  Set by the caller of init(), not by init() itself.
	 */
	void setInitializedFlag(bool inValue = true)
	{
		mInitialized = inValue;
	}

protected:

	bool mRegistered; //!< True once registerParams() has been called (set by the caller).
	bool mInitialized; //!< True once init() has been called (set by the caller).
};

}

#endif // Beagle_Core_Operator_hpp
