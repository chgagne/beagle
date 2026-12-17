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
 *  \file   Beagle/Island/TermReceiveOp.hpp
 *  \brief  Definition of the class Island::TermReceiveOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#ifndef Beagle_Island_TermReceiveOp_hpp
#define Beagle_Island_TermReceiveOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class TermReceiveOp Beagle/Island/TermReceiveOp.hpp "Beagle/Island/TermReceiveOp.hpp"
 *  \brief Termination operator: stop when another island has stopped.
 *  \ingroup Island
 *
 *  Returns true when the Communications component knows of a stopped island
 *  (Communications::setStopped(), called by TransportReceiveOp when it gets
 *  "Terminate"). In asynchronous mode it also takes its own queued messages
 *  (recipient: its name) and returns true on "Terminate". In synchronous
 *  mode (\c ec.transport.sync) it decides only from the stopped islands
 *  recorded by TransportReceiveOp, so that the stopping generation does not
 *  depend on message timing; its own queued messages are then dropped (with
 *  a warning for a "Terminate": in synchronous mode TermSendOp must send to
 *  the TransportReceiveOp, its default there).
 *  Its name is put on the do-not-purge list of the Communications component.
 *  Attribute \c comms names the Communications component (default
 *  "Island-Communications").
 */
class TermReceiveOp : public EC::TerminationOp
{

public:

	//! TermReceiveOp allocator type
	typedef AllocatorT<TermReceiveOp, EC::TerminationOp::Alloc>
		Alloc;
	//! TermReceiveOp handle type.
	typedef PointerT<TermReceiveOp, EC::TerminationOp::Handle>
		Handle;
	//! TermReceiveOp bag type.
	typedef ContainerT<TermReceiveOp, EC::TerminationOp::Bag>
		Bag;

	explicit TermReceiveOp(const std::string& inCommsName = "Island-Communications",
	                       const std::string& inName = "Island-TermReceiveOp");
	virtual ~TermReceiveOp()
	{ }

	virtual void init(System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual bool terminate(const Deme& inDeme, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	//! Return the name of the Communications component.
	inline const std::string& getCommsName() const
	{
		return mCommsName;
	}

protected:

	std::string  mCommsName; //!< Name of Communications component
	Bool::Handle mSync;      //!< Synchronous migration flag (ec.transport.sync)
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TermReceiveOp_hpp
