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
 */

/*!
 *  \file   beagle/GP/MilestoneReadOp.hpp
 *  \brief  Definition of the class GP::MilestoneReadOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2003/04/16 20:17:56 $
 */

#ifndef Beagle_GP_MilestoneReadOp_hpp
#define Beagle_GP_MilestoneReadOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/MilestoneReadOp.hpp"


namespace Beagle {
namespace GP {

/*!
 *  \class MilestoneReadOp beagle/GP/MilestoneReadOp.hpp "beagle/GP/MilestoneReadOp.hpp"
 *  \brief Read a GP milestone operator class.
 *  \ingroup GPF
 *  \ingroup GPOp
 */
class MilestoneReadOp : public Beagle::MilestoneReadOp {

public:

  //! GP::MilestoneReadOp allocator type
  typedef AllocatorT<MilestoneReadOp,Beagle::MilestoneReadOp::Alloc>
          Alloc;
  //! GP::MilestoneReadOp handle type.
  typedef PointerT<MilestoneReadOp,Beagle::MilestoneReadOp::Handle>
          Handle;
  //! GP::MilestoneReadOp bag type.
  typedef ContainerT<MilestoneReadOp,Beagle::MilestoneReadOp::Bag>
          Bag;

  explicit MilestoneReadOp(std::string inName="GP-MilestoneReadOp");
  virtual ~MilestoneReadOp() { }

  virtual void readMilestone(Beagle::Vivarium& outVivarium,
                             Beagle::Context& ioContext,
                             std::string inFilename);
};

}
}

#endif // Beagle_GP_MilestoneReadOp_hpp
