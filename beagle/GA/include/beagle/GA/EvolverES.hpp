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
 *  \file   beagle/GA/EvolverES.hpp
 *  \brief  Definition of the class GA::EvolverES.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1 $
 *  $Date: 2003/12/02 18:02:12 $
 */

#ifndef Beagle_GA_EvolverES_hpp
#define Beagle_GA_EvolverES_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/Evolver.hpp"
#include "beagle/EvaluationOp.hpp"
#include "beagle/TerminationOp.hpp"
#include "beagle/IntegerVector.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \class EvolverES beagle/GA/EvolverES.hpp "beagle/GA/EvolverES.hpp"
 *  \brief Evolution strategy evolver class.
 *  \ingroup GAF
 *  \ingroup GAES
 */
class EvolverES : public Beagle::Evolver {

public:

  //! GA::EvolverES allocator type.
  typedef AllocatorT<EvolverES,Beagle::Evolver::Alloc>
          Alloc;
  //! GA::EvolverES handle type.
  typedef PointerT<EvolverES,Beagle::Evolver::Handle>
          Handle;
  //! GA::EvolverES bag type.
  typedef ContainerT<EvolverES,Beagle::Evolver::Bag>
          Bag;

  explicit EvolverES(Beagle::EvaluationOp::Handle inEvalOp, const IntegerVector& inESVectorSize);
  virtual ~EvolverES() { }

protected:
  void build(Beagle::EvaluationOp::Handle inEvalOp, const IntegerVector& inESVectorSize);

private:
  EvolverES() { }  //!< Prohibited constructor!

};

}
}

#endif // Beagle_GA_EvolverES_hpp
