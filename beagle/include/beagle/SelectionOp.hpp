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
 *  \file   beagle/SelectionOp.hpp
 *  \brief  Definition of the class SelectionOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2003/04/16 20:17:58 $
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
 *  \class SelectionOp beagle/SelectionOp.hpp "beagle/SelectionOp.hpp"
 *  \brief Abstract selection operator class.
 *  \ingroup ECF
 *  \ingroup Op
 */
class SelectionOp : public Operator {

public:

  //! SelectionOp allocator type.
  typedef AbstractAllocT<SelectionOp,Operator::Alloc>
          Alloc;
  //! SelectionOp handle type.
  typedef PointerT<SelectionOp,Operator::Handle>
          Handle;
  //! SelectionOp bag type.
  typedef ContainerT<SelectionOp,Operator::Bag>
          Bag;

  explicit SelectionOp(std::string inName="SelectionOp");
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
