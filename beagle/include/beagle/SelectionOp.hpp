/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/SelectionOp.hpp
 *  \brief   Definition of the class SelectionOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 16:48:02 $
 */

#ifndef Beagle_SelectionOp_hpp
#define Beagle_SelectionOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Abstract selection operator class.
 */
class SelectionOp : public Operator {

public:

  // Standard Beagle Object member types
  //! SelectionOp allocator type.
  typedef AbstractAllocT<SelectionOp,Operator::Alloc>
          Alloc;
  //! SelectionOp handle type.
  typedef PointerT<SelectionOp,Operator::Handle>
          Handle;
  //! SelectionOp bag type.
  typedef ContainerT<SelectionOp,Operator::Bag>
          Bag;

  explicit SelectionOp(std::string inName=std::string("SelectionOp"));
  virtual ~SelectionOp() { }

  /*!
   *  \brief Select an individual in the deme.
   *  \param ioDeme Deme in which the individual is choosen.
   *  \param ioContext Evolutionary context.
   *  \return Index of the choosen individual in the deme.
   */
  virtual unsigned int selectIndividual(Deme& ioDeme, Context& ioContext) = 0;

  virtual void operate(Deme& ioDeme, Context& ioContext);

};

}

#endif // Beagle_SelectionOp_hpp
