/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 */

/*!
 *  \file    TerminationCheckOp.cpp
 *  \brief   Source code of class TerminationCheckOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: TerminationCheckOp.cpp,v 1.5 2002/03/18 19:54:53 cgagne Exp cgagne $
 */

#include "beagle/ValidationException.hpp"
#include "beagle/TerminationCheckOp.hpp"
#include "beagle/WriteMilestoneOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a termination check operator.
 *  \param inName Name of the termination operator.
 */
TerminationCheckOp::TerminationCheckOp(std::string inName) :
  Operator(inName)
{ }


/*!
 *  \brief Apply the characteristic parameters reading operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void TerminationCheckOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(terminate(ioDeme, ioContext)) {
    String::Handle lMSPrefix =
      object_cast<String>(ioContext.getSystem().getRegister()["milestone.prefix"]);
    if(lMSPrefix != NULL) {
      WriteMilestoneOp::writeMilestone(ioContext.getVivarium(), ioContext,
                                       lMSPrefix->getWrappedValue() + std::string(".evol"));
    }
    ioContext.setContinueFlag(false);
  }
}

