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
 *  \file   beagle/GP/And.hpp
 *  \brief  Definition of the templated class GP::And.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:46 $
 */

/*!
 *  \defgroup BoolPrimit Boolean GP Primitives
 *  \ingroup Primit
 *  \brief Boolean GP primitives library, part of the GP primitives module.
 */
 
#ifndef Beagle_GP_And_hpp
#define Beagle_GP_And_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Bool.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveInline.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/Datum.hpp"


namespace Beagle {
namespace GP {

/*!
 *  \class And beagle/GP/And.hpp "beagle/GP/And.hpp"
 *  \brief GP boolean AND primitive class.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup BoolPrimit
 */
class And : public Primitive {

public:

  //! GP::And allocator type.
  typedef AllocatorT<And,Primitive::Alloc>
          Alloc;
  //! GP::And handle type.
  typedef PointerT<And,Primitive::Handle>
          Handle;
  //! GP::And bag type.
  typedef ContainerT<And,Primitive::Bag>
          Bag;

  explicit And(std::string inName="AND");
  virtual ~And() { }

  virtual std::string getArgType(unsigned int inN) const;
  virtual std::string getReturnType() const;
  virtual void        execute(GP::Datum& outResult, GP::Context& ioContext);

};

}
}


#endif // Beagle_GP_And_hpp
