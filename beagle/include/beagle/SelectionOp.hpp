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
 *  \file    SelectionOp.hpp
 *  \brief   Definition of the class SelectionOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 15, 2002
 *
 *  $Id: SelectionOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_SelectionOp_hpp
#define Beagle_SelectionOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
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
  //! SelectionOp mixed bag type.
  typedef BagT<SelectionOp,Operator::MixedBag>
          MixedBag;
  //! SelectionOp uniform bag type.
  typedef AbstractUnifBagT<SelectionOp,Operator::UnifBag>
          UnifBag;

  explicit SelectionOp(std::string inName=std::string("SelectionOp"));
  virtual ~SelectionOp() { }  //!< \brief Destructor.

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
