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
 *  \file   Beagle/EC/TermMinFitnessOp.hpp
 *  \brief  Definition of the class TermMinFitnessOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::TermMinFitnessOp, the termination criterion on a minimum fitness
 *  value.
 */

#ifndef Beagle_EC_TermMinFitnessOp_hpp
#define Beagle_EC_TermMinFitnessOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class TermMinFitnessOp Beagle/EC/TermMinFitnessOp.hpp "Beagle/EC/TermMinFitnessOp.hpp"
 *  \brief Stops the run when an individual's fitness value is at most a target.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  \par Algorithm
 *  terminate() goes through the deme being processed and stops at the first
 *  individual whose fitness is valid and whose value
 *  (Beagle::EC::FitnessSimple::getValue()) is at most `ec.term.minfitness`
 *  (\f$f \leq f^*\f$). It then marks the run successful
 *  (Beagle::Context::setTerminationSuccessful()) and returns true. Only the current
 *  deme is tested, so in a multi-deme run each deme is tested when it is
 *  processed.
 *
 *  The comparison is on the raw value, whatever the fitness class: the operator is
 *  meant for a fitness whose value is minimized (Beagle::EC::FitnessSimpleMin);
 *  use Beagle::EC::TermMaxFitnessOp for the other direction. The fitness of each
 *  individual must be a Beagle::EC::FitnessSimple or a subclass (checked: a
 *  Beagle::RunTimeException is thrown otherwise); an individual with no fitness
 *  is skipped. The operator is placed after an evaluation operator.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.term.minfitness` | Float | 0.0 | Target fitness value. |
 *  The default is the value given to the constructor (0.0), or the XML
 *  attribute `fitness`.
 *
 *  \par XML
 *  The element has an optional attribute `fitness`, a default target; write()
 *  always writes it, with the current value of `ec.term.minfitness`:
 *  \code{.xml}
 *  <TermMinFitnessOp fitness="0.001"/>
 *  \endcode
 *  The attribute is read before the parameters are registered, so it becomes the
 *  default value of `ec.term.minfitness`; an entry of the key in the register of
 *  a configuration file or on the command line, read afterwards, overrides it. If
 *  this operator has already registered the key when the attribute is read, the
 *  attribute also sets the register value. When several TermMinFitnessOp share
 *  the key, the first one to register it gives its default.
 *
 *  \sa Beagle::EC::TerminationOp, Beagle::EC::TermMaxFitnessOp
 */
class TermMinFitnessOp : public Beagle::EC::TerminationOp
{

public:

	//! TermMinFitnessOp allocator type
	typedef Beagle::AllocatorT<TermMinFitnessOp, Beagle::EC::TerminationOp::Alloc> Alloc;
	//! TermMinFitnessOp handle type.
	typedef Beagle::PointerT<TermMinFitnessOp, Beagle::EC::TerminationOp::Handle> Handle;
	//! TermMinFitnessOp bag type.
	typedef Beagle::ContainerT<TermMinFitnessOp, Beagle::EC::TerminationOp::Bag> Bag;

	explicit TermMinFitnessOp(float inMinFitness = 0.0, std::string inName = "TermMinFitnessOp");
	//! Destructor.
	virtual ~TermMinFitnessOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual bool terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Beagle::Float::Handle mMinFitness;        //!< Target fitness value (`ec.term.minfitness`).
	float                 mMinFitnessDefault; //!< Default target, from the constructor or the attribute `fitness`.
};

}

}

#endif // Beagle_EC_TerminationCheckOp_hpp
