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
 *  \file    IfThenElse.hpp
 *  \brief   Definition of IfThenElse primitive used in the spambase problem.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2002/06/12 16:47:45 $
 */

#ifndef IfThenElse_hpp
#define IfThenElse_hpp

#include <string>
#include "beagle/GP.hpp"


/*!
 *  \brief IfThenElse primitive that test 1st argument, return 2nd if true, 3rd if not.
 */
class IfThenElse : public Beagle::GP::Primitive {

public:

  // Nested standard Beagle Object types
  //! IfThenElse allocator type.
  typedef Beagle::AllocatorT<IfThenElse,Beagle::GP::Primitive::Alloc>
          Alloc;
  //!< IfThenElse handle type.
  typedef Beagle::PointerT<IfThenElse,Beagle::GP::Primitive::Handle>
          Handle;
  //!< IfThenElse bag type.
  typedef Beagle::ContainerT<IfThenElse,Beagle::GP::Primitive::Bag>
          Bag;

  explicit IfThenElse(std::string inName="IF");
  virtual ~IfThenElse() { }

  virtual std::string getArgType(unsigned int inN) const;
  virtual std::string getReturnType() const;
  virtual void        execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);

};


#endif // IfThenElse_hpp
