/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    TournamentSelectionOp.hpp
 *  \brief   Definition of the class TournamentSelectionOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 19, 2002
 *
 *  $Id: TournamentSelectionOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_TournamentSelectionOp_hpp
#define Beagle_TournamentSelectionOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/SelectionOp.hpp"


namespace Beagle {

/*!
 *  \brief Tournament selection operator class.
 */
class TournamentSelectionOp : public SelectionOp {

public:

  // Standard Beagle Object member types
  //! TournamentSelectionOp allocator type.
  typedef AllocatorT<TournamentSelectionOp,SelectionOp::Alloc>
          Alloc;
  //! TournamentSelectionOp handle type.
  typedef PointerT<TournamentSelectionOp,SelectionOp::Handle>
          Handle;
  //! TournamentSelectionOp mixed bag type.
  typedef BagT<TournamentSelectionOp,SelectionOp::MixedBag>
          MixedBag;
  //! TournamentSelectionOp uniform bag type.
  typedef UniformBagT<TournamentSelectionOp,SelectionOp::UnifBag>
          UnifBag;

  explicit TournamentSelectionOp(std::string inName=std::string("TournamentSelectionOp"));
  virtual ~TournamentSelectionOp() { }  //!< \brief Destructor.

  virtual void         initialize(System& ioSystem);
  virtual unsigned int selectIndividual(Deme& ioDeme, Context& ioContext);

protected:
  UInt::Handle mNumberParticipants;  //!< Number of participants to each tournament.

};

}

#endif // Beagle_TournamentSelectionOp_hpp
