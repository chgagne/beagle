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
 *  \file    System.cpp
 *  \brief   Source code of class System.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 07, 2002
 *
 *  $Id: System.cpp,v 1.3 2002/02/27 22:24:53 cgagne Exp cgagne $
 */

#include "beagle/System.hpp"
#include "beagle/Context.hpp"
#include "beagle/object_cast.hpp"
#include "beagle/RandomizerNR.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new system with the default context allocator, randomizer and register.
 */
System::System() :
  mContextAllocator(new Context::Alloc),
  mRandomizer(new RandomizerNR),
  mRegister(new Register)
{ }


/*!
 *  \brief Construct a new system with a given context allocator and default randomizer and register.
 *  \param inContextAllocator Handle to the context allocator used.
 */
System::System(Allocator::Handle inContextAllocator) :
  mContextAllocator(object_cast<Context::Alloc>(inContextAllocator)),
  mRandomizer(new RandomizerNR),
  mRegister(new Register)
{ }


/*!
 *  \brief Construct a new system with a given context allocator, randomizer and register.
 *  \param inContextAllocator Handle to the context allocator used.
 *  \param inRandomizer Handle to the randomizer used.
 *  \param inRegister Handle to the register used.
 */
System::System(Allocator::Handle  inContextAllocator,
               Randomizer::Handle inRandomizer,
               Register::Handle   inRegister) :
  mContextAllocator(object_cast<Context::Alloc>(inContextAllocator)),
  mRandomizer(inRandomizer),
  mRegister(inRegister)
{ }


/*!
 *  \brief Initialize the system.
 */
void System::initialize()
{
  mRegister->initialize(*this);
  mRandomizer->initialize(*this);
}


