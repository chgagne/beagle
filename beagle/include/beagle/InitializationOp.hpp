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
 *  \file    InitializationOp.hpp
 *  \brief   Definition of the class InitializationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 15, 2002
 *
 *  $Id: InitializationOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_InitializationOp_hpp
#define Beagle_InitializationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/IntegerVector.hpp"


namespace Beagle {

/*!
 *  \brief Abstract initialization operator class.
 */
class InitializationOp : public Operator {

public:

  // Standard Beagle Object member types
  //! InitializationOp allocator type.
  typedef AbstractAllocT<InitializationOp,Operator::Alloc>
          Alloc;
  //! InitializationOp handle type.
  typedef PointerT<InitializationOp,Operator::Handle>
          Handle;
  //! InitializationOp mixed bag type.
  typedef BagT<InitializationOp,Operator::MixedBag>
          MixedBag;
  //! InitializationOp uniform bag type.
  typedef AbstractUnifBagT<InitializationOp,Operator::UnifBag>
          UnifBag;

  explicit InitializationOp(std::string inName=std::string("InitializationOp"));
  virtual ~InitializationOp() { }  //!< \brief Destructor.

  /*!
   *  \brief Initialize an individual.
   *  \param outIndividual Individual to initialize.
   *  \param ioContext Evolution context.
   */
  virtual void initIndividual(Individual& outIndividual, Context& ioContext) = 0;

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

protected:
  IntegerVector::Handle mPopSize;  //!< Population size for the evolution.

};

}

#endif // Beagle_InitializationOp_hpp
