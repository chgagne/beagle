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
 *  \file    RepriseCheckOp.hpp
 *  \brief   Definition of the class RepriseCheckOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: RepriseCheckOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_RepriseCheckOp_hpp
#define Beagle_RepriseCheckOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Check for a reprise operator class.
 */
class RepriseCheckOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! RepriseCheckOp allocator type
  typedef AllocatorT<RepriseCheckOp,Operator::Alloc>
          Alloc;
  //! RepriseCheckOp handle type.
  typedef PointerT<RepriseCheckOp,Operator::Handle>
          Handle;
  //! RepriseCheckOp mixed bag type.
  typedef BagT<RepriseCheckOp,Operator::MixedBag>
          MixedBag;
  //! RepriseCheckOp uniform bag type.
  typedef UniformBagT<RepriseCheckOp,Operator::UnifBag>
          UnifBag;

  explicit RepriseCheckOp(std::string inName=std::string("RepriseCheckOp"));
  virtual ~RepriseCheckOp() { }   //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

private:
  String::Handle mMilestoneName;  //!< Name of the milestone used for the reprise.

};

}

#endif // Beagle_RepriseCheckOp_hpp
