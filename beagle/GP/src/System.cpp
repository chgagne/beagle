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
 *  \file   beagle/GP/src/System.cpp
 *  \brief  Implementation of the type GP::System.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2003/03/31 20:09:06 $
 */

#include "beagle/GP/System.hpp"
#include "beagle/GP/PrimitiveSuperSet.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/System.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new GP system.
 */
GP::System::System() :
  Beagle::System(new GP::Context::Alloc),
  mPrimitiveSuperSet(new GP::PrimitiveSuperSet)
{ }


/*!
 *  \brief Construct a new GP system.
 *  \param inSuperSet Handle to the primitive super set to use.
 */
GP::System::System(GP::PrimitiveSuperSet::Handle inSuperSet) :
  Beagle::System(new GP::Context::Alloc),
  mPrimitiveSuperSet(inSuperSet)
{ }


/*!
 *  \brief Construct a new GP system.
 *  \param inSuperSet Handle to the primitive super set to use.
 *  \param inContextAllocator Context allocator to use.
 */
GP::System::System(GP::PrimitiveSuperSet::Handle inSuperSet,
                   Beagle::Context::Alloc::Handle inContextAllocator) :
  Beagle::System(inContextAllocator),
  mPrimitiveSuperSet(inSuperSet)
{ }


/*!
 *  \brief Construct a new GP system.
 *  \param inSuperSet Handle to the primitive super set to use.
 *  \param inContextAllocator Context allocator to use.
 *  \param inRandomizer Handle to the randomizer used.
 *  \param inRegister Handle to the register used.
 *  \param inLogger Handle to the logger used.
 */
GP::System::System(GP::PrimitiveSuperSet::Handle inSuperSet,
                   Beagle::Context::Alloc::Handle inContextAllocator,
                   Randomizer::Handle inRandomizer,
                   Register::Handle inRegister,
                   Logger::Handle     inLogger) :
  Beagle::System(inContextAllocator, inRandomizer, inRegister, inLogger),
  mPrimitiveSuperSet(inSuperSet)
{ }


/*!
 *  \brief Construct a new GP system.
 *  \param inSet Handle to the primitive set to use.
 */
GP::System::System(GP::PrimitiveSet::Handle inSet) :
  Beagle::System(new GP::Context::Alloc),
  mPrimitiveSuperSet(new PrimitiveSuperSet)
{
  mPrimitiveSuperSet->insert(inSet);
}


/*!
 *  \brief Construct a new GP system.
 *  \param inSet Handle to the primitive set to use.
 *  \param inContextAllocator Context allocator to use.
 */
GP::System::System(GP::PrimitiveSet::Handle inSet,
                   Beagle::Context::Alloc::Handle inContextAllocator) :
  Beagle::System(inContextAllocator),
  mPrimitiveSuperSet(new PrimitiveSuperSet)
{
  mPrimitiveSuperSet->insert(inSet);
}


/*!
 *  \brief Construct a new GP system.
 *  \param inSet Handle to the primitive set to use.
 *  \param inContextAllocator Context allocator to use.
 *  \param inRandomizer Handle to the randomizer used.
 *  \param inRegister Handle to the register used.
 *  \param inLogger Handle to the logger used.
 */
GP::System::System(GP::PrimitiveSet::Handle inSet,
                   Beagle::Context::Alloc::Handle inContextAllocator,
                   Randomizer::Handle inRandomizer,
                   Register::Handle inRegister,
                   Logger::Handle     inLogger) :
  Beagle::System(inContextAllocator, inRandomizer, inRegister, inLogger),
  mPrimitiveSuperSet(new PrimitiveSuperSet)
{
  mPrimitiveSuperSet->insert(inSet);
}


/*!
 *  \brief Initialize the GP system.
 */
void GP::System::initialize()
{
  Beagle::System::initialize();
  mPrimitiveSuperSet->initialize(*this);
}

