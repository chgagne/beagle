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
 *  \file    Randomizer.hpp
 *  \brief   Definition of the class Randomizer.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 05, 2002
 *
 *  $Id: Randomizer.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Randomizer_hpp
#define Beagle_Randomizer_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/WrapperT.hpp"

namespace Beagle {

// Forward declaration
class System;


/*!
 *  The random number generator interface. The operator() allow compliance with
 *  the STL random number generator interface.
 *  \brief Abstract interface of the random number generator.
 */
class Randomizer : public Object {

public:

  // Nested standard Beagle Object types
  //! Randomizer allocator type.
  typedef AllocatorT<Randomizer,Object::Alloc>
          Alloc;
  //! Randomizer handle type.
  typedef PointerT<Randomizer,Object::Handle>
          Handle;
  //! Randomizer mixed bag type.
  typedef BagT<Randomizer,Object::MixedBag>
          MixedBag;
  //! Randomizer uniform bag type.
  typedef UniformBagT<Randomizer,Object::UnifBag>
          UnifBag;

           Randomizer();
  virtual ~Randomizer() { }  //!< \brief Destructor.

  /*!
   *  \brief Return an randomly generated integer in the range [0,inN).
   */
  inline long operator()(long inN)
  {
    return rollInteger(0, inN-1);
  }

  /*!
   *  \brief Initialize the randomizer state.
   *  \param inSeed Value of the seed. If equal to 0, set to timer value. Must be >= 0.
   */
  virtual void initRandomizer(long inSeed) = 0;

  /*!
   *  \brief Generate a number following a uniform distribution in the interval [inLower,inUpper].
   *  \param inLower Lower bound of the uniform distribution.
   *  \param inUpper Upper bound of the uniform distribution.
   *  \return Random number generated.
   */
  virtual double rollUniform(double inLower = 0.0, double inUpper = 1.0) = 0;

  virtual void   initialize(System& ioSystem);
          double rollGaussian(double inMu = 0.0, double inSigma = 1.0);
          long   rollInteger(long inLower, long inUpper);

protected:
  Long::Handle mSeed;         //!< Seed of the random number generator.
  bool         mInitialized;  //!< If the state of the randomizer is initialized.
  double       mGaussDual;    //!< Dual value of the gaussian number generation.
  bool         mGaussSet;     //!< Flag if the Gauss dual value is valid.

};

}

#endif // Beagle_Randomizer_hpp
