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
 *  \file    MigrationOp.hpp
 *  \brief   Definition of the class MigrationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: MigrationOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_MigrationOp_hpp
#define Beagle_MigrationOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Individuals migration operator class.
 */
class MigrationOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! MigrationOp allocator type
  typedef AbstractAllocT<MigrationOp,Operator::Alloc>
          Alloc;
  //! MigrationOp handle type.
  typedef PointerT<MigrationOp,Operator::Handle>
          Handle;
  //! MigrationOp mixed bag type.
  typedef BagT<MigrationOp,Operator::MixedBag>
          MixedBag;
  //! MigrationOp uniform bag type.
  typedef AbstractUnifBagT<MigrationOp,Operator::UnifBag>
          UnifBag;

  explicit MigrationOp(std::string inName=std::string("MigrationOp"));
  virtual ~MigrationOp() { }   //!< \brief Destructor.

  /*!
   *  \brief Migrate individuals of a deme.
   *  \param ioDeme Deme containing individuals to migrate.
   *  \param ioContext Evolution context.
   *  \param inNumberMigrants Number of migrants to use.
   */
  virtual void migrate(Deme& ioDeme, Context& ioContext, unsigned int inNumberMigrants) = 0;

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

private:
  UInt::Handle mMigrationInterval;  //!< Random ring migration interval (in generation).
  UInt::Handle mNumberMigrants;     //!< Number of migrants

};

}

#endif // Beagle_MigrationOp_hpp
