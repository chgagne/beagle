/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2004 by Christian Gagne and Marc Parizeau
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
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/src/FitnessSimpleMin.cpp
 *  \brief  Source code of class FitnessSimpleMin.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2004/01/15 21:08:57 $
 */

#include <cmath>
#include <cfloat>
#include <float.h>    // To get FLT_MAX on Borland C++ Builder
#include <algorithm>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Fitness.hpp"
#include "beagle/FitnessSimple.hpp"
#include "beagle/FitnessSimpleMin.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a valid simple fitness (minimization) object.
 *  \param inFitness Value of the fitness.
 */
FitnessSimpleMin::FitnessSimpleMin(float inFitness)
{
  setValue(inFitness);
}


/*!
 *  \brief Test order of two simple fitness (minimization) measure.
 *  \param inRightObj Right measure to compare.
 *  \return True if the actual fitness is of higher magnitude than the right one, false if not.
 *  \warning In a minimization problem, smallest values are better. So the actual isLess
 *    method returns true when the left FitnessSimpleMin value is higher than
 *    the right one, and false otherwize. This is the opposite of the isLess method of class
 *    FitnessSimple.
 */
bool FitnessSimpleMin::isLess(const Object& inRightObj) const
{
  const FitnessSimpleMin& lRightFitness = castObjectT<const FitnessSimpleMin&>(inRightObj);
  if(isValid() != lRightFitness.isValid()) return false;
  if((isValid()==false) && (lRightFitness.isValid()==false)) return false;
  return mFitness > lRightFitness.mFitness;
}


/*!
 *  \brief Set the fitness value and validity.
 *  \param inFitness New fitness value.
 */
void FitnessSimpleMin::setValue(float inFitness)
{
  if(isFinite(inFitness)) mFitness = inFitness;
  else mFitness = FLT_MAX;
  setValid();
}
