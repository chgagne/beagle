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
 *  \file   beagle/Fitness.hpp
 *  \brief  Definition of the class Fitness.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.10 $
 *  $Date: 2002/07/03 20:50:50 $
 */

#ifndef Beagle_Fitness_hpp
#define Beagle_Fitness_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/GenerationStats.hpp"


namespace Beagle {

// Forward declaration.
class Deme;
class Context;

/*!
 *  \brief Abstract individual's fitness class.
 */
class Fitness : public Object {

public:

  //! Fitness allocator type.
  typedef AbstractAllocT<Fitness,Object::Alloc>
          Alloc;
  //! Fitness handle type.
  typedef PointerT<Fitness,Object::Handle>
          Handle;
  //! Fitness bag type.
  typedef ContainerT<Fitness,Object::Bag>
          Bag;

  explicit Fitness(bool inValid=false);
  virtual ~Fitness() { }

  /*!
   *  \brief  Calculate statistics of a given deme.
   *  \param  inDeme Deme to evaluate the statistics.
   *  \param  inContext Context of the evolution.
   *  \return Handle to the generational statistics of the given deme.
   */
  virtual GenerationStats::Handle calculateStats(const Deme& inDeme,
                                                 const Context& inContext) const =0;
  /*!
   *  \brief Return validity of the fitness.
   *  \return True if fitness is valid, false if not.
   */
  inline bool isValid() const
  {
    return mValid;
  }

  /*!
   *  \brief Invalidate the fitness.
   */
  inline void setInvalid()
  {
    mValid = false;
  }

  /*!
   *  \brief Validate the fitness.
   */
  inline void setValid()
  {
    mValid = true;
  }

private:
  bool mValid;  //!< Flag set if the fitness is valid (unset if not).

};

}

#endif // Beagle_Fitness_hpp
