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
 *  \file    Context.cpp
 *  \brief   Source code of class Context.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 07, 2002
 *
 *  $Id: Context.cpp,v 1.2 2002/02/12 06:48:42 cgagne Exp cgagne $
 */

#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a context.
 */
Context::Context() :
  mSystemHandle(NULL),
  mVivariumHandle(NULL),
  mDemeHandle(NULL),
  mDemeIndex(0),
  mIndividualHandle(NULL),
  mIndividualIndex(0),
  mGenotypeHandle(NULL),
  mGenotypeIndex(0),
  mGeneration(0),
  mContinueFlag(true)
{ }

