/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/src/IntegerVector.cpp
 *  \brief  Source code of class IntegerVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.10 $
 *  $Date: 2002/11/01 05:54:15 $
 */

#include <string>
#include <sstream>

#include "beagle/IntegerVector.hpp"
#include "beagle/IOException.hpp"

using namespace Beagle;


/*!
 * \brief Construct the population size parameter.
 * \param inSize Number of demes of the population.
 * \param inValue Size of the demes.
 */
IntegerVector::IntegerVector(unsigned int inSize, unsigned int inValue) :
  std::vector<unsigned int>(inSize, inValue)
{ }


/*!
 *  \brief  Test if an vector of integer is equal to another.
 *  \param  inRightObj Vector of integer to be compare to.
 *  \return True if actual vector is equal to right vector, false if not.
 */
bool IntegerVector::isEqual(const Object& inRightObj) const
{
  const IntegerVector& lRightIntVect = castObjectT<const IntegerVector&>(inRightObj);
  if(size() != lRightIntVect.size()) return false;
  const std::vector<unsigned int>& lThisVector  = *this;
  const std::vector<unsigned int>& lRightVector = lRightIntVect;
  return (lThisVector == lRightVector);
}


/*!
 *  \brief  Test if an vector of integer is less than another.
 *  \param  inRightObj Vector of integer to be compare to.
 *  \return True if actual vector is less than the right vector, false if not.
 */
bool IntegerVector::isLess(const Object& inRightObj) const
{
  const IntegerVector& lRightIntVect = castObjectT<const IntegerVector&>(inRightObj);
  const std::vector<unsigned int>& lThisVector  = *this;
  const std::vector<unsigned int>& lRightVector = lRightIntVect;
  return (lThisVector < lRightVector);
}


/*!
 *  \brief Read the population size from an input stream.
 *  \param ioIS Input stream from which the population size is read.
 *  \throw IOException If a reading error occurs.
 */
void IntegerVector::read(InputStream& ioIS)
{
  resize(0);
  unsigned int lValue=0;
  std::string lStrIntegerVector;
  ioIS >> lStrIntegerVector;
  std::istringstream lISS(lStrIntegerVector);
  do {
    lISS >> lValue;
    push_back(lValue);
  } while(lISS.get() == int('/'));
}


/*!
 *  \brief Write the population size into an output stream.
 *  \param ioOS Output stream in which the population size is written.
 *  \throw IOException If a writing error occurs.
 */
void IntegerVector::write(OutputStream& ioOS) const
{
  for(unsigned int i=0; i<size(); i++) {
    ioOS << (*this)[i];
    if(i != (size()-1)) ioOS << '/';
  }
}

