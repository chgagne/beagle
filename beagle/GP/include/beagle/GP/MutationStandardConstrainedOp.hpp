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
 *  \file   beagle/GP/MutationStandardConstrainedOp.hpp
 *  \brief  Definition of the class GP::MutationStandardConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:47 $
 */

#ifndef Beagle_GP_MutationStandardConstrainedOp_hpp
#define Beagle_GP_MutationStandardConstrainedOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/MutationOp.hpp"
#include "beagle/UInt.hpp"
#include "beagle/Float.hpp"
#include "beagle/Bool.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/GP/MutationStandardOp.hpp"

namespace Beagle {
namespace GP {

/*!
 *  \class MutationStandardConstrainedOp
 *    beagle/GP/MutationStandardConstrainedOp.hpp "beagle/GP/MutationStandardConstrainedOp.hpp"
 *  \brief GP standard mutation operator class, as described in Genetic Programming I.
 *  \ingroup GPF
 *  \ingroup GPOp
 */
class MutationStandardConstrainedOp : public MutationStandardOp {

public:

  //! GP::MutationStandardConstrainedOp allocator type.
  typedef AllocatorT<MutationStandardConstrainedOp,MutationStandardOp::Alloc>
          Alloc;
  //! GP::MutationStandardConstrainedOp handle type.
  typedef PointerT<MutationStandardConstrainedOp,MutationStandardOp::Handle>
          Handle;
  //! GP::MutationStandardConstrainedOp bag type.
  typedef ContainerT<MutationStandardConstrainedOp,MutationStandardOp::Bag>
          Bag;

  explicit MutationStandardConstrainedOp(std::string inMutationPbName="gp.mutstd.indpb",
                                         std::string inMaxRegenDepthName="gp.mutstd.maxdepth",
                                         std::string inName="GP-MutationStandardConstrainedOp");
  virtual ~MutationStandardConstrainedOp() { }

  virtual void initialize(Beagle::System& ioSystem);
  virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
  
protected:
  unsigned int initConstrainedSubTreeGrow(GP::Tree& ioTree,
                                          unsigned int inMinDepth,
                                          unsigned int inMaxDepth,
                                          GP::Context& ioContext) const;

  UInt::Handle  mNumberAttempts;  //!< Number of attempts in each initialization.

};

}
}

#endif // Beagle_GP_MutationStandardConstrainedOp_hpp
