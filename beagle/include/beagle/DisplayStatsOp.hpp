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
 *  \file    DisplayStatsOp.hpp
 *  \brief   Definition of the class DisplayStatsOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: DisplayStatsOp.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_DisplayStatsOp_hpp
#define Beagle_DisplayStatsOp_hpp

#include <iostream>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Display statistics progress in a C++ stream class.
 */
class DisplayStatsOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! DisplayStatsOp allocator type
  typedef AllocatorT<DisplayStatsOp,Operator::Alloc>
          Alloc;
  //! DisplayStatsOp handle type.
  typedef PointerT<DisplayStatsOp,Operator::Handle>
          Handle;
  //! DisplayStatsOp mixed bag type.
  typedef BagT<DisplayStatsOp,Operator::MixedBag>
          MixedBag;
  //! DisplayStatsOp uniform bag type.
  typedef UniformBagT<DisplayStatsOp,Operator::UnifBag>
          UnifBag;

  explicit DisplayStatsOp(std::ostream& inOStream=std::cout,
                          std::string inName=std::string("DisplayStatsOp"));
  virtual ~DisplayStatsOp() { }   //!< \brief Destructor.

  virtual void operate(Deme& ioDeme, Context& ioContext);

  void displayFooter(std::ostream& ioOS) const;
  void displayHeader(unsigned int inGeneration, std::ostream& ioOS) const;
  void displayStats(std::string inStatsTag, const GenerationStats& inGenStats,
                    std::ostream& ioOS) const;
  void displayVivaStats(const Vivarium& inVivarium, std::ostream& ioOS) const;

private:
  static const char csmHexaTags[11];  //!< Decimal integer -> char lookup table.
  std::ostream& mOStream;             //!< C++ stream in which stats are displayed.

};

}

#endif // Beagle_DisplayStatsOp_hpp
