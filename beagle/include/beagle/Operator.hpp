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
 *  \file    Operator.hpp
 *  \brief   Definition of the class Operator.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 07, 2002
 *
 *  $Id: Operator.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Operator_hpp
#define Beagle_Operator_hpp

#include <string>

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
#include "beagle/Deme.hpp"
#include "beagle/Context.hpp"


namespace Beagle {

/*!
 *  \brief Evolutionary operator abstract class.
 */
class Operator : public Object {

public:

  // Nested standard Beagle Object types
  //! Operator allocator type.
  typedef AbstractAllocT<Operator,Object::Alloc>
          Alloc;
  //! Operator handle type.
  typedef PointerT<Operator,Object::Handle>
          Handle;
  //! Operator mixed bag type.
  typedef BagT<Operator,Object::MixedBag>
          MixedBag;
  //! Operator uniform bag type.
  typedef AbstractUnifBagT<Operator,Object::UnifBag>
          UnifBag;

  explicit Operator(std::string inName=std::string("Unamed"));
  virtual ~Operator() { }   //!< \brief Destructor (do nothing).

  /*!
   *  \brief Apply the operation on a deme in the given context.
   *  \param ioDeme Reference to the deme on which the operation takes place.
   *  \param ioContext Evolutionary context of the operation.
   */
  virtual void operate(Deme& ioDeme, Context& ioContext) = 0;

  /*!
   *  \brief Getting the name of the operator.
   *  \return Name of the operator.
   */
  inline std::string getName() const
  {
    return mName;
  }

  /*!
   *  \brief Set the name of the operator.
   *  \param inName Name of the operator.
   */
  inline void setName(std::string inName)
  {
    mName = inName;
  }

  /*!
   *  \brief Initialize the operator.
   *  \param ioSystem Reference to the evolutionary system.
   */
  virtual void initialize(System& ioSystem) { }

  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

private:
  std::string mName;  //!< Name of the operator.

};

}

#endif // Beagle_Operator_hpp
