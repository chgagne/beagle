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
 *  \file    GA/InitializationOp.hpp
 *  \brief   Definition of the class GA::InitializationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: InitializationOp.hpp,v 1.4 2002/03/18 19:55:00 cgagne Exp cgagne $
 */

#ifndef Beagle_GA_InitializationOp_hpp
#define Beagle_GA_InitializationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/InitializationOp.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \brief GA bit string initialization operator class.
 */
class InitializationOp : public Beagle::InitializationOp {

public:

  // Standard Beagle Object member types
  //! GA::InitializationOp allocator type.
  typedef AllocatorT<InitializationOp,Beagle::InitializationOp::Alloc>
          Alloc;
  //! GA::InitializationOp handle type.
  typedef PointerT<InitializationOp,Beagle::InitializationOp::Handle>
          Handle;
  //! GA::InitializationOp mixed bag type.
  typedef BagT<InitializationOp,Beagle::InitializationOp::MixedBag>
          MixedBag;
  //! GA::InitializationOp uniform bag type.
  typedef UniformBagT<InitializationOp,Beagle::InitializationOp::UnifBag>
          UnifBag;

  explicit InitializationOp(IntegerVector inBitStringSize=IntegerVector(),
                            std::string inName=std::string("GA::InitializationOp"));
  virtual ~InitializationOp() { } //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void initIndividual(Beagle::Individual& outIndividual, Context& ioContext);


protected:
  IntegerVector::Handle mBitStringSize;  //!< Individual bit string size.

};

}
}

#endif // Beagle_GA_InitializationOp_hpp
