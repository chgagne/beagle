/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2004 by Christian Gagne and Marc Parizeau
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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/HierarchicalFairCompetitionOp.hpp
 *  \brief  Definition of the class HierarchicalFairCompetitionOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1 $
 *  $Date: 2004/07/04 16:58:23 $
 */


#ifndef Beagle_HierarchicalFairCompetitionOp_hpp
#define Beagle_HierarchicalFairCompetitionOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/ContainerAllocator.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/ReplacementStrategyOp.hpp"
#include "beagle/Float.hpp"
#include "beagle/UInt.hpp"

namespace Beagle {

/*!
 *  \class HierarchicalFairCompetitionOp beagle/HierarchicalFairCompetitionOp.hpp
 *    "beagle/HierarchicalFairCompetitionOp.hpp"
 *  \brief Hierarchical fair competition replacement strategy operator class.
 *  \ingroup ECF
 *  \ingroup Op
 *
 *  Hierachical Fair Competition (HCF) operator inspired by the work of Jianjun Hu
 *  and Erik Goodman (Michigan State University). The operator is actually
 *  implemented as a migration operator that is at the same time a replacement
 *  strategy. The breeder tree of the replacement strategy is called to
 *  generate the new individuals.
 *
 *  The operator acts on the population by migrating individuals from low-index
 *  to high-index demes. Let M be the number of migrants. For the first deme, M
 *  new individuals are generated using the breeder tree and inserted
 *  in the deme. The M best individuals of the first deme are selected to
 *  migrate to the next deme. Then the M best individuals of deme i are
 *  inserted into deme i+1, from which the the M best individuals are selected
 *  to be inserted in deme i+2, and like this until the last deme. For the last
 *  deme, M best individuals of previous deme are inserted in the actual deme and
 *  then the M worst individuals are deleted from the deme.
 *
 *  For an example of a XML configuration file with HFC operator, see file
 *  "symbreg-hfc.conf" in symbolic regression example.
 *
 *  References:
 *  Jianjun Hu and E. Goodman. Adaptive Hierarchical Fair Competition Model for
 *  Parallel Evolutionary Algorithms. Genetic and Evolutionary Computation
 *  Conference 2002, New York.
 *
 */
class HierarchicalFairCompetitionOp : public ReplacementStrategyOp {

public:

  //! HierarchicalFairCompetitionOp allocator type.
  typedef AllocatorT<HierarchicalFairCompetitionOp,ReplacementStrategyOp::Alloc>
          Alloc;
  //! HierarchicalFairCompetitionOp handle type.
  typedef PointerT<HierarchicalFairCompetitionOp,ReplacementStrategyOp::Handle>
          Handle;
  //! HierarchicalFairCompetitionOp bag type.
  typedef ContainerT<HierarchicalFairCompetitionOp,ReplacementStrategyOp::Bag>
          Bag;

           HierarchicalFairCompetitionOp(std::string inName="HierarchicalFairCompetitionOp");
  virtual ~HierarchicalFairCompetitionOp() { }

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

protected:
  Individual::Bag generateIndividuals(unsigned int inN, Deme& ioDeme, Context& ioContext) const;

  Individual::Bag       mMigrationBuffer;    //!< Individual buffer for the HFC migration.
  UInt::Handle          mMigrationInterval;  //!< Random ring migration interval (in generation).
  UInt::Handle          mNumberMigrants;     //!< Number of migrants.
  IntegerVector::Handle mPopSize;            //!< Population size for the evolution.
  
};

}

#endif // Beagle_HierarchicalFairCompetitionOp_hpp

