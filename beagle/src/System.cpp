/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/src/System.cpp
 *  \brief  Source code of class System.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2003/04/28 20:22:12 $
 */

#include "beagle/System.hpp"
#include "beagle/Context.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/RandomizerNR.hpp"
#include "beagle/Operator.hpp"
#include "beagle/LoggerXML.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new system with the default context allocator, randomizer, register,
 *    and logger.
 */
System::System() :
  mContextAllocator(new Context::Alloc),
  mRandomizer(new RandomizerNR),
  mRegister(new Register),
  mLogger(new LoggerXML)
{ }


/*!
 *  \brief Construct a new system with a given context allocator and default randomizer,
 *    register, and logger.
 *  \param inContextAllocator Handle to the context allocator used.
 */
System::System(Allocator::Handle inContextAllocator) :
  mContextAllocator(castHandleT<Context::Alloc>(inContextAllocator)),
  mRandomizer(new RandomizerNR),
  mRegister(new Register),
  mLogger(new LoggerXML)
{ }


/*!
 *  \brief Construct a new system with a given context allocator, randomizer and register.
 *  \param inContextAllocator Handle to the context allocator used.
 *  \param inRandomizer Handle to the randomizer used.
 *  \param inRegister Handle to the register used.
 *  \param inLogger Handle to the logger used.
 */
System::System(Allocator::Handle  inContextAllocator,
               Randomizer::Handle inRandomizer,
               Register::Handle   inRegister,
               Logger::Handle     inLogger) :
  mContextAllocator(castHandleT<Context::Alloc>(inContextAllocator)),
  mRandomizer(inRandomizer),
  mRegister(inRegister),
  mLogger(inLogger)
{ }


/*!
 *  \brief Initialize the system.
 */
void System::initialize()
{
  Beagle_LogDetailedM(
    getLogger(),
    "system", "Beagle::System",
    "Initializing the system"
  );
  mRegister->initialize(*this);
  mRandomizer->initialize(*this);
  mLogger->initialize(*this);
}



