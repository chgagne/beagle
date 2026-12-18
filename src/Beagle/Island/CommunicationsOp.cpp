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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Island/CommunicationsOp.cpp
 *  \brief  Source code of class Island::CommunicationsOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the operator.
 *  \param inCommsName Name of the Communications component; can be set by the attribute `comms`.
 *  \param inName Name of the operator, used as its XML tag.
 */
Island::CommunicationsOp::CommunicationsOp(const std::string& inCommsName,
                                           const std::string& inName) :
	Operator(inName),
	mCommsName(inCommsName)
{ }


/*!
 *  \brief Fills the local queue of the Communications component (Communications::getMessages()).
 *  \param ioDeme Current deme (not used).
 *  \param ioContext Evolutionary context; its System holds the component.
 *  \throw Beagle::RunTimeException If the System has no such Communications component.
 */
void Island::CommunicationsOp::operate(Deme&, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Communications::find(ioContext.getSystem(), mCommsName, getName())->getMessages(ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator: the attribute `comms`, if present.
 *  \param inIter XML iterator from which the operator is read.
 *  \param ioSystem Evolutionary system.
 */
void Island::CommunicationsOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Operator::readWithSystem(inIter, ioSystem);
	if(inIter->isDefined("comms")) mCommsName = inIter->getAttribute("comms");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator, with its attribute `comms`, into an XML stream.
 *  \param ioStreamer XML stream in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 */
void Island::CommunicationsOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("comms", mCommsName);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
