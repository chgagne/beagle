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
 *  \file    LessThan.hpp
 *  \brief   Definition of LessThan primitive used in the spambase problem.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2002/06/12 16:47:45 $
 */

#ifndef LessThan_hpp
#define LessThan_hpp

#include <string>
#include "beagle/GP.hpp"


/*!
 *  \brief LessThan primitive that compare the order of two Double and return a Bool.
 */
class LessThan : public Beagle::GP::Primitive {

public:

  // Nested standard Beagle Object types
  //! LessThan allocator type.
  typedef Beagle::AllocatorT<LessThan,Beagle::GP::Primitive::Alloc>
          Alloc;
  //!< LessThan handle type.
  typedef Beagle::PointerT<LessThan,Beagle::GP::Primitive::Handle>
          Handle;
  //!< LessThan bag type.
  typedef Beagle::ContainerT<LessThan,Beagle::GP::Primitive::Bag>
          Bag;

  explicit LessThan(std::string inName="<");
  virtual ~LessThan() { }

  virtual std::string getArgType(unsigned int inN) const;
  virtual std::string getReturnType() const;
  virtual void        execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);

};


#endif // LessThan_hpp
