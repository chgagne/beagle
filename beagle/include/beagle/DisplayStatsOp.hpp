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
 *  \file   beagle/DisplayStatsOp.hpp
 *  \brief  Definition of the class DisplayStatsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/03/19 21:21:51 $
 */

#ifndef Beagle_DisplayStatsOp_hpp
#define Beagle_DisplayStatsOp_hpp

#include <iostream>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/GenerationStats.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/Vivarium.hpp"
#include "beagle/System.hpp"
#include "beagle/Context.hpp"


namespace Beagle {

/*!
 *  \brief Display statistics progress in a C++ stream class.
 */
class DisplayStatsOp : public Operator {

public:

  //! DisplayStatsOp allocator type
  typedef AllocatorT<DisplayStatsOp,Operator::Alloc>
          Alloc;
  //! DisplayStatsOp handle type.
  typedef PointerT<DisplayStatsOp,Operator::Handle>
          Handle;
  //! DisplayStatsOp bag type.
  typedef ContainerT<DisplayStatsOp,Operator::Bag>
          Bag;

  explicit DisplayStatsOp(std::ostream& inOStream=std::cout, std::string inName="DisplayStatsOp");
  virtual ~DisplayStatsOp() { }

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

  void displayFooter(std::ostream& ioOS) const;
  void displayHeader(unsigned int inGeneration, std::ostream& ioOS) const;
  void displayStats(std::string inStatsTag,
                    const GenerationStats& inGenStats,
                    std::ostream& ioOS) const;
  void displayVivaStats(const Vivarium& inVivarium, std::ostream& ioOS) const;

protected:
  IntegerVector::Handle mPopSize;     //!< Population size for the evolution.

private:
  std::ostream& mOStream;             //!< C++ stream in which stats are displayed.

};

}

#endif // Beagle_DisplayStatsOp_hpp
