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
 *  \file   beagle/GA/InitializationOp.hpp
 *  \brief  Definition of the class GA::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#ifndef Beagle_GA_InitializationOp_hpp
#define Beagle_GA_InitializationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/InitializationOp.hpp"
#include "beagle/Float.hpp"
#include "beagle/GA/Individual.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \class InitializationOp beagle/GA/InitializationOp.hpp "beagle/GA/InitializationOp.hpp"
 *  \brief GA bit string initialization operator class.
 *  \ingroup GAF
 *  \ingroup GAOp
 */
class InitializationOp : public Beagle::InitializationOp {

public:

  //! GA::InitializationOp allocator type.
  typedef AllocatorT<InitializationOp,Beagle::InitializationOp::Alloc>
          Alloc;
  //! GA::InitializationOp handle type.
  typedef PointerT<InitializationOp,Beagle::InitializationOp::Handle>
          Handle;
  //! GA::InitializationOp bag type.
  typedef ContainerT<InitializationOp,Beagle::InitializationOp::Bag>
          Bag;

  explicit InitializationOp(IntegerVector inBitStringSize=IntegerVector(),
                            std::string inName="GA-InitializationOp");
  virtual ~InitializationOp() { }

  virtual void initialize(System& ioSystem);
  virtual void initIndividual(Beagle::Individual& outIndividual, Context& ioContext);

  /*!
   *  \return Bit string size to use for initialization.
   */
  const IntegerVector& getBitStringSize() const
  {
    return *mBitStringSize;
  }
  
  /*!
   *  \return Bit string size to use for initialization.
   */
  IntegerVector& getBitStringSize()
  {
    return *mBitStringSize;
  }
  
protected:
  IntegerVector::Handle mBitStringSize;  //!< Individual bit string size.
  Float::Handle         mBitOneProba;    //!< Probability that a bit is initalisez to one.
  
};

}
}

#endif // Beagle_GA_InitializationOp_hpp
