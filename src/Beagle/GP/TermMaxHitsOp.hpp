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
 *  \file   Beagle/GP/TermMaxHitsOp.hpp
 *  \brief  Definition of the type TermMaxHitsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::TermMaxHitsOp, the termination operator on the number of hits
 *  of a Koza fitness.
 */

#ifndef Beagle_GP_TermMaxHitsOp_hpp
#define Beagle_GP_TermMaxHitsOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/EC/TerminationOp.hpp"
#include "Beagle/Core/UInt.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class TermMaxHitsOp Beagle/GP/TermMaxHitsOp.hpp "Beagle/GP/TermMaxHitsOp.hpp"
 *  \brief Stops the run when an individual's Koza fitness has at least a given number
 *    of hits.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup GPFit
 *
 *  A hit, in Koza's terms, is a fitness case that the program solves (within a
 *  tolerance chosen by the evaluation operator); Beagle::GP::FitnessKoza stores their
 *  number. With a target equal to the number of fitness cases, this operator stops
 *  the run once a program solves them all. Like the other termination operators, it
 *  is placed in the main-loop set after the evaluation and statistics operators;
 *  Beagle::EC::TerminationOp::operate() calls terminate() and stops the evolution
 *  when it returns true.
 *
 *  \par Algorithm
 *  If `gp.term.maxhits` is 0, terminate() returns false without looking at the
 *  deme. Otherwise it goes through the deme being processed and stops at the first
 *  individual whose number of hits is at least `gp.term.maxhits`
 *  (\f$h \geq h^*\f$), logs it, marks the run successful
 *  (Beagle::Context::setTerminationSuccessful()) and returns true. Only the current
 *  deme is tested. Each individual tested must have a Beagle::GP::FitnessKoza
 *  (checked, Beagle::RunTimeException otherwise);
 *  the validity of the fitness is not tested, so the operator runs after an
 *  evaluation operator.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.term.maxhits` | UInt | 0 | Number of hits that stops the run; 0 disables the criterion. |
 *  The default is the value given to the constructor (0), or the XML attribute
 *  `hits`.
 *
 *  \par XML
 *  The element has an optional attribute `hits`, a default target; write() always
 *  writes it, with the current value of `gp.term.maxhits`:
 *  \code{.xml}
 *  <GP-TermMaxHitsOp hits="64"/>
 *  \endcode
 *  The attribute is read before the parameters are registered, so it becomes the
 *  default value of `gp.term.maxhits`; an entry of the key in the register of a
 *  configuration file or on the command line, read afterwards, overrides it. If the
 *  key is already registered when the attribute is read, the attribute sets its
 *  value.
 *
 *  \sa Beagle::EC::TerminationOp, Beagle::GP::FitnessKoza,
 *      Beagle::GP::StatsCalcFitnessKozaOp
 */
class TermMaxHitsOp : public EC::TerminationOp
{

public:

	//! TermMaxHitsOp allocator type.
	typedef AllocatorT<TermMaxHitsOp, EC::TerminationOp::Alloc>
		Alloc;
	//! TermMaxHitsOp handle type.
	typedef PointerT<TermMaxHitsOp, EC::TerminationOp::Handle>
		Handle;
	//! TermMaxHitsOp bag type.
	typedef ContainerT<TermMaxHitsOp, EC::TerminationOp::Bag>
		Bag;

	explicit TermMaxHitsOp(unsigned int inMaxHits = 0, std::string inName = "GP-TermMaxHitsOp");
	//! Destructor.
	virtual ~TermMaxHitsOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual bool terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	UInt::Handle mMaxHits;          //!< Value of `gp.term.maxhits`; NULL until registerParams().
	unsigned int mMaxHitsDefault;   //!< Default of `gp.term.maxhits`: the constructor's value or the XML attribute `hits`.
};

}
}


#endif // Beagle_GP_TermMaxHitsOp_hpp
