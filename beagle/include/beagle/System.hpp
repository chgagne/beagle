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
 *  \file    System.hpp
 *  \brief   Definition of the class System.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 07, 2002
 *
 *  $Id: System.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_System_hpp
#define Beagle_System_hpp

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
#include "beagle/WrapperT.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Individual.hpp"
#include "beagle/Deme.hpp"
#include "beagle/Randomizer.hpp"
#include "beagle/Register.hpp"


namespace Beagle {

// Forward declaration.
class Context;

/*!
 *  \brief Evolutionary system.
 */
class System : public Object {

public:

  // Nested standard Beagle Object types
  //! System allocator type.
  typedef AllocatorT<System,Object::Alloc>
          Alloc;
  //! System handle type.
  typedef PointerT<System,Object::Handle>
          Handle;
  //! System mixed bag type.
  typedef BagT<System,Object::MixedBag>
          MixedBag;
  //! System uniform bag type.
  typedef UniformBagT<System,Object::UnifBag>
          UnifBag;

           System();
  explicit System(Allocator::Handle  inContextAllocator);
  explicit System(Allocator::Handle  inContextAllocator,
                  Randomizer::Handle inRandomizer,
                  Register::Handle   inRegister);
  virtual ~System() { }  //!< \brief Destructor.

  virtual void initialize();

  /*!
   *  \brief Get a constant reference to the context allocator of the system.
   *  \return Constant reference to the context allocator.
   */
  inline const Allocator& System::getContextAllocator() const
  {
    return *mContextAllocator;
  }

  /*!
   *  \brief Get reference to the context allocator of the system.
   *  \return Reference to the context allocator.
   */
  inline Allocator& System::getContextAllocator()
  {
    return *mContextAllocator;
  }

  /*!
   *  \brief Get a handle to the context allocator of the system.
   *  \return Handle to the context allocator.
   */
  inline Allocator::Handle System::getContextAllocatorHandle()
  {
    return mContextAllocator;
  }

  /*!
   *  \brief Return a constant reference to the randomizer.
   *  \return Evolution randomizer constant reference.
   */
  inline const Randomizer& getRandomizer() const
  {
    return *mRandomizer;
  }

  /*!
   *  \brief Return a reference to the randomizer.
   *  \return Evolution randomizer reference.
   */
  inline Randomizer& getRandomizer()
  {
    return *mRandomizer;
  }

  /*!
   *  \brief Return a handle to the randomizer.
   *  \return Evolution randomizer handle.
   */
  inline Randomizer::Handle getRandomizerHandle()
  {
    return mRandomizer;
  }

  /*!
   *  \brief Return a constant reference to the register.
   *  \return Evolution register constant reference.
   */
  inline const Register& getRegister() const
  {
    return *mRegister;
  }

  /*!
   *  \brief Return a reference to the register.
   *  \return Evolution register reference.
   */
  inline Register& getRegister()
  {
    return *mRegister;
  }

  /*!
   *  \brief Return a handle to the register.
   *  \return Evolution register handle.
   */
  inline Register::Handle getRegisterHandle()
  {
    return mRegister;
  }

protected:
  Allocator::Handle  mContextAllocator;  //!< Allocator of context.
  Randomizer::Handle mRandomizer;        //!< Randomizer of the system.
  Register::Handle   mRegister;          //!< Register of the system.

};

}

#endif // Beagle_System_hpp
