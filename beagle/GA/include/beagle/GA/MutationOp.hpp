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
 *  \file   beagle/GA/MutationOp.hpp
 *  \brief  Definition of the class GA::MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#ifndef Beagle_GA_MutationOp_hpp
#define Beagle_GA_MutationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/MutationOp.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \class MutationOp beagle/GA/MutationOp.hpp "beagle/GA/MutationOp.hpp"
 *  \brief GA mutation operator class.
 *  \ingroup GAF
 *  \ingroup GAOp
 */
class MutationOp : public Beagle::MutationOp {

public:

  //! GA::MutationOp allocator type.
  typedef AllocatorT<MutationOp,Beagle::MutationOp::Alloc>
          Alloc;
  //! GA::MutationOp handle type.
  typedef PointerT<MutationOp,Beagle::MutationOp::Handle>
          Handle;
  //! GA::MutationOp bag type.
  typedef ContainerT<MutationOp,Beagle::MutationOp::Bag>
          Bag;

  explicit MutationOp(std::string inMutationPbName="ga.mut.indpb",
                      std::string inBitMutatePbName="ga.mut.bitpb",
                      std::string inName="GA-MutationOp");
  virtual ~MutationOp() { }

  virtual void initialize(System& ioSystem);
  virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
  virtual void readWithMap(XMLNode::Handle& inNode, OperatorMap& inOpMap);
  virtual void writeContent(XMLStreamer& ioStreamer) const;

protected:
  Float::Handle mBitMutateProba;   //!< Single bit mutation probability.
  std::string   mBitMutatePbName;  //!< Single bit mutation prob. parameter name.
  
};

}
}

#endif // Beagle_GA_MutationOp_hpp
