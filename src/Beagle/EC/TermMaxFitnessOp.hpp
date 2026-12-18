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
 *  \file   Beagle/EC/TermMaxFitnessOp.hpp
 *  \brief  Definition of the class TermMaxFitnessOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::TermMaxFitnessOp, the termination criterion on a maximum fitness
 *  value.
 */

#ifndef Beagle_EC_TermMaxFitnessOp_hpp
#define Beagle_EC_TermMaxFitnessOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class TermMaxFitnessOp Beagle/EC/TermMaxFitnessOp.hpp "Beagle/EC/TermMaxFitnessOp.hpp"
 *  \brief Stops the run when an individual's fitness value is at least a target.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  \par Algorithm
 *  terminate() goes through the deme being processed and stops at the first
 *  individual whose fitness is valid and whose value
 *  (Beagle::EC::FitnessSimple::getValue()) is at least `ec.term.maxfitness`
 *  (\f$f \geq f^*\f$). It then marks the run successful
 *  (Beagle::Context::setTerminationSuccessful()) and returns true. Only the current
 *  deme is tested, so in a multi-deme run each deme is tested when it is
 *  processed.
 *
 *  The comparison is on the raw value, whatever the fitness class: the operator is
 *  meant for a fitness whose value is maximized (Beagle::EC::FitnessSimple and
 *  its subclasses other than Beagle::EC::FitnessSimpleMin); use
 *  Beagle::EC::TermMinFitnessOp for the other direction. The fitness of each
 *  individual must be a Beagle::EC::FitnessSimple or a subclass (checked: a
 *  Beagle::RunTimeException is thrown otherwise); an individual with no fitness
 *  is skipped. The operator is placed after an evaluation operator.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.term.maxfitness` | Float | 1.0 | Target fitness value. |
 *  The default is the value given to the constructor (1.0), or the XML
 *  attribute `fitness`.
 *
 *  \par XML
 *  The element has an optional attribute `fitness`, a default target; write()
 *  always writes it, with the current value of `ec.term.maxfitness`:
 *  \code{.xml}
 *  <TermMaxFitnessOp fitness="50"/>
 *  \endcode
 *  The attribute is read before the parameters are registered, so it becomes the
 *  default value of `ec.term.maxfitness`; an entry of the key in the register of
 *  a configuration file or on the command line, read afterwards, overrides it. If
 *  this operator has already registered the key when the attribute is read, the
 *  attribute also sets the register value. When several TermMaxFitnessOp share
 *  the key, the first one to register it gives its default.
 *
 *  \sa Beagle::EC::TerminationOp, Beagle::EC::TermMinFitnessOp
 */
class TermMaxFitnessOp : public Beagle::EC::TerminationOp
{

public:

	//! TermMaxFitnessOp allocator type
	typedef Beagle::AllocatorT<TermMaxFitnessOp, Beagle::EC::TerminationOp::Alloc> Alloc;
	//! TermMaxFitnessOp handle type.
	typedef Beagle::PointerT<TermMaxFitnessOp, Beagle::EC::TerminationOp::Handle> Handle;
	//! TermMaxFitnessOp bag type.
	typedef Beagle::ContainerT<TermMaxFitnessOp, Beagle::EC::TerminationOp::Bag> Bag;

	explicit TermMaxFitnessOp(float inMaxFitness = 1.0, std::string inName = "TermMaxFitnessOp");
	//! Destructor.
	virtual ~TermMaxFitnessOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual bool terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Beagle::Float::Handle mMaxFitness;        //!< Target fitness value (`ec.term.maxfitness`).
	float                 mMaxFitnessDefault; //!< Default target, from the constructor or the attribute `fitness`.
};

}

}

#endif // Beagle_EC_TerminationCheckOp_hpp
