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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   LessThan.hpp
 *  \brief  Definition of LessThan primitive used in the spambase problem.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:57 $
 */

#ifndef LessThan_hpp
#define LessThan_hpp

#include <string>
#include "beagle/GP.hpp"


/*!
 *  \class LessThan LessThan.hpp "LessThan.hpp"
 *  \brief LessThan primitive that compare the order of two Double and return a Bool.
 *  \ingroup Spambase
 */
class LessThan : public Beagle::GP::Primitive {

public:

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
