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
 *  \file   Beagle/EC/TermMaxGenOp.hpp
 *  \brief  Definition of the class TermMaxGenOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::TermMaxGenOp, the termination criterion on the number of
 *  generations.
 */

#ifndef Beagle_EC_TermMaxGenOp_hpp
#define Beagle_EC_TermMaxGenOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class TermMaxGenOp Beagle/EC/TermMaxGenOp.hpp "Beagle/EC/TermMaxGenOp.hpp"
 *  \brief Stops the run after a given number of generations.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  The default termination criterion (concept `TerminationOp` of the EC package),
 *  present in almost every shipped configuration.
 *
 *  \par Algorithm
 *  Generation 0 is the bootstrap set (initialization and first evaluation);
 *  generations 1, 2, ... are the iterations of the main-loop set. With
 *  `ec.term.maxgen` = \e G > 0, terminate() returns true:
 *  - at generation \e G, on the last deme of the vivarium only, so that every deme
 *    has gone through generation \e G; a run with the default \e G = 50 therefore
 *    processes generations 0 to 50;
 *  - at any generation greater than \e G, on any deme (a run restarted from a
 *    milestone beyond the limit stops at once).
 *
 *  With \e G = 0 the criterion is disabled and never stops the run; another
 *  termination operator must then do it, and the first call to terminate()
 *  logs a warning when the evolver's operator sets hold none. The run is not
 *  marked successful.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.term.maxgen` | UInt | 50 | Last generation of the run; 0 disables the criterion. |
 *
 *  \par XML
 *  \code{.xml}
 *  <TermMaxGenOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The limit is read from the register at each test, so a value changed during
 *  the run (by Beagle::EC::RegisterReadOp, for example) applies at once.
 *
 *  \sa Beagle::EC::TerminationOp, Beagle::EC::TermMaxEvalsOp
 */
class TermMaxGenOp : public Beagle::EC::TerminationOp
{

public:

	//! TermMaxGenOp allocator type
	typedef Beagle::AllocatorT<TermMaxGenOp, Beagle::EC::TerminationOp::Alloc> Alloc;
	//! TermMaxGenOp handle type.
	typedef Beagle::PointerT<TermMaxGenOp, Beagle::EC::TerminationOp::Handle> Handle;
	//! TermMaxGenOp bag type.
	typedef Beagle::ContainerT<TermMaxGenOp, Beagle::EC::TerminationOp::Bag> Bag;

	explicit TermMaxGenOp(std::string inName = "TermMaxGenOp");
	//! Destructor.
	virtual ~TermMaxGenOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mMaxGeneration;     //!< Maximum number of generation of the evolution.
	bool                 mZeroChecked;       //!< True once terminate() has looked for another termination operator with `ec.term.maxgen` 0.
};

}

}

#endif // Beagle_EC_TerminationCheckOp_hpp
