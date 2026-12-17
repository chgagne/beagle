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
 *  \file   Beagle/EC/MilestoneWriteOp.hpp
 *  \brief  Definition of the class MilestoneWriteOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::MilestoneWriteOp, the operator that writes milestone
 *  files.
 */

#ifndef Beagle_EC_MilestoneWriteOp_hpp
#define Beagle_EC_MilestoneWriteOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MilestoneWriteOp Beagle/EC/MilestoneWriteOp.hpp "Beagle/EC/MilestoneWriteOp.hpp"
 *  \brief Writes milestones: XML snapshots of the run, from which it can restart.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A milestone is an XML file holding everything needed to continue a run: the
 *  System (register, randomizer states, other components), the Evolver (its
 *  operator sets) and the Vivarium (its demes with their individuals and
 *  members, such as statistics, halls of fame and migration buffers). A run
 *  restarts from one with the option `-OBrestart=<file>`: Beagle::Evolver
 *  reads the attributes `generation` and `deme` of the root element and the
 *  three parts, and continues with the deme after the one that wrote the file
 *  (deme 0 of the next generation after the last deme). MilestoneWriteOp
 *  is placed in the bootstrap and main-loop sets, usually last, after the
 *  termination operators.
 *
 *  \par When a milestone is written
 *  operate() writes nothing if `ms.write.prefix` is empty. Otherwise:
 *  - while the evolution continues, it writes when `ms.write.interval` is not
 *    0 and divides the generation number (generation 0, the bootstrap,
 *    included), and, if `ms.write.perdeme` is false, only for the last deme,
 *    once the whole vivarium has been processed;
 *  - once a termination operator has cleared the continue flag, it always
 *    writes, whatever the interval. The final milestone is therefore written
 *    only if MilestoneWriteOp comes after the termination operators in the
 *    set, since the evolution stops at the end of the deme that terminated.
 *
 *  With `ms.write.perdeme` true, a milestone is written after each deme (each
 *  one still holds the whole vivarium, in its state at that point).
 *
 *  \par File name
 *  The name is built from the prefix and suffixes:
 *  | Part | Present when | Example |
 *  |---|---|---|
 *  | `ms.write.prefix` | always | `beagle` |
 *  | `_d` and the deme number, counted from 1 | `ms.write.perdeme` is true | `_d2` |
 *  | `_g` and the generation | `ms.write.over` is false | `_g10` |
 *  | `.obm` | always | `.obm` |
 *  | `.gz` | built with zlib and `ms.write.compress` is true | `.gz` |
 *  For example `beagle.obm.gz` (the defaults, with zlib) or `beagle_d2_g10.obm`.
 *  Before writing, an existing file of the same name is renamed with a `~`
 *  appended, replacing any older backup, so the previous milestone survives a
 *  write that fails.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ms.write.prefix` | String | `beagle` | File name prefix; empty disables milestones. |
 *  | `ms.write.interval` | UInt | 0 | Generations between milestones; 0 means only the final one. |
 *  | `ms.write.perdeme` | Bool | 0 | Whether a milestone is written after each deme. |
 *  | `ms.write.over` | Bool | 1 | Whether each milestone overwrites the previous one; if false, the generation is in the name. |
 *  | `ec.pop.size` | UIntArray | 100 | Deme sizes; only the number of entries, the number of demes, is used. |
 *  | `ms.write.compress` | Bool | 1 | Whether the file is gzip-compressed; registered only when Beagle is built with zlib. |
 *  Beagle::EC::HistoryFlushOp registers the same first four keys with the same
 *  defaults.
 *
 *  \par XML
 *  The operator's element has no attribute: <tt>\<MilestoneWriteOp/\></tt>.
 *  The milestone file has this structure:
 *  \code{.xml}
 *  <?xml version="1.0" encoding="ISO-8859-1"?>
 *  <Beagle version="4.0.0" generation="10" deme="0">
 *    <System>...</System>
 *    <Evolver>...</Evolver>
 *    <Vivarium>...</Vivarium>
 *  </Beagle>
 *  \endcode
 *  `version` is `BEAGLE_VERSION`, `generation` the generation number and `deme`
 *  the index, counted from 0, of the deme being processed when the file was
 *  written (the last deme for a milestone written once per generation).
 *
 *  \sa Beagle::Evolver, Beagle::EC::HistoryFlushOp
 */
class MilestoneWriteOp : public Beagle::Operator
{

public:

	//! MilestoneWriteOp allocator type.
	typedef Beagle::AllocatorT<MilestoneWriteOp, Beagle::Operator::Alloc>
		Alloc;
	//! MilestoneWriteOp handle type.
	typedef Beagle::PointerT<MilestoneWriteOp, Beagle::Operator::Handle>
		Handle;
	//! MilestoneWriteOp bag type.
	typedef Beagle::ContainerT<MilestoneWriteOp, Beagle::Operator::Bag>
		Bag;

	explicit MilestoneWriteOp(std::string inName = "MilestoneWriteOp");
	//! Destructor.
	virtual ~MilestoneWriteOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void writeMilestone(std::string inFilename, Beagle::Context& ioContext);

private:
	Beagle::String::Handle    mMilestonePrefix;     //!< Prefix of the milestone file names (`ms.write.prefix`).
	Beagle::UInt::Handle      mWritingInterval;     //!< Milestone writing interval, in generations (`ms.write.interval`).
	Beagle::Bool::Handle      mPerDemeMilestone;    //!< Whether a milestone is written after each deme (`ms.write.perdeme`).
	Beagle::Bool::Handle      mOverwriteMilestone;  //!< Whether milestones overwrite each other (`ms.write.over`); if false, the generation is in the name.
	Beagle::UIntArray::Handle mPopSize;             //!< Deme sizes (`ec.pop.size`); its size is the number of demes.

#ifdef BEAGLE_HAVE_LIBZ
	Beagle::Bool::Handle mCompressMilestone;   //!< Whether milestones are gzip-compressed (`ms.write.compress`).
#endif // BEAGLE_HAVE_LIBZ
};

}

}

#endif // Beagle_EC_MilestoneWriteOp_hpp
