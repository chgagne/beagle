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
 *  \file    Evolver.hpp
 *  \brief   Definition of the class Evolver.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 09, 2002
 *
 *  $Id: Evolver.hpp,v 1.3 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Evolver_hpp
#define Beagle_Evolver_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/UnifBagAllocT.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/System.hpp"
#include "beagle/Operator.hpp"
#include "beagle/Map.hpp"
#include "beagle/Vivarium.hpp"

namespace Beagle {

/*!
 *  \brief Beagle's basic evolver class.
 */
class Evolver : public Object {

public:

  // Nested standard Beagle Object types
  //! Evolver allocator type.
  typedef AllocatorT<Evolver,Object::Alloc>
          Alloc;
  //! Evolver handle type.
  typedef PointerT<Evolver,Object::Handle>
          Handle;
  //! Evolver mixed bag type.
  typedef BagT<Evolver,Object::MixedBag>
          MixedBag;
  //! Evolver uniform bag type.
  typedef UniformBagT<Evolver,Object::UnifBag>
          UnifBag;

           Evolver() { }  //!< \brief Default constructor.
  virtual ~Evolver() { }  //!< \brief Destructor.

  void                   addBootStrapOp(Operator::Handle inOperator);
  void                   addMainLoopOp(Operator::Handle inOperator);
  const Operator::Handle getOperator(const std::string& inName) const;
  Operator::Handle       getOperator(const std::string& inName);

  /*!
   *  \brief Return a constant reference to the bootstrap operator set.
   *  \return Bootstrap operator set constant reference.
   */
  inline const Operator::MixedBag& getBootStrapSet() const
  {
    return mBootStrapSet;
  }

  /*!
   *  \brief Return a reference to the bootstrap operator set.
   *  \return Bootstrap operator set reference.
   */
  inline Operator::MixedBag& getBootStrapSet()
  {
    return mBootStrapSet;
  }

  /*!
   *  \brief Return a constant reference to the main-loop operator set.
   *  \return Main-loop operator set constant reference.
   */
  inline const Operator::MixedBag& getMainLoopSet() const
  {
    return mMainLoopSet;
  }

  /*!
   *  \brief Return a reference to the main-loop operator set.
   *  \return Main-loop operator set reference.
   */
  inline Operator::MixedBag& getMainLoopSet()
  {
    return mMainLoopSet;
  }

  virtual void initialize(System::Handle ioSystem, int& ioArgc, char** ioArgv);
  virtual void evolve(Vivarium::Handle ioVivarium);
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

protected:
  System::Handle      mSystemHandle;  //!< Handle to the used system.
  Operator::MixedBag  mBootStrapSet;  //!< Bootstrap operator set.
  Operator::MixedBag  mMainLoopSet;   //!< Main-loop operator set.
  Map                 mOperatorMap;   //!< Operator map.

};

}

#endif // Beagle_Evolver_hpp
