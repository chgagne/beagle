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
 *  \file   beagle/ConfigurationDumper.hpp
 *  \brief  Definition of the class ConfigurationDumper.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:47 $
 */

#ifndef Beagle_ConfigurationDumper_hpp
#define Beagle_ConfigurationDumper_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/String.hpp"
#include "beagle/XMLNode.hpp"


namespace Beagle {

// Forward declaration
class System;
class Evolver;

/*!
 *  \class ConfigurationDumper beagle/ConfigurationDumper.hpp "beagle/ConfigurationDumper.hpp"
 *  \brief Configuration dumper class parameter.
 */
class ConfigurationDumper : public String {

public:

  //! ConfigurationDumper allocator.
  typedef AllocatorT<ConfigurationDumper,String::Alloc>
          Alloc;
  //! ConfigurationDumper handle.
  typedef PointerT<ConfigurationDumper,String::Handle>
          Handle;
  //! ConfigurationDumper bag.
  typedef ContainerT<ConfigurationDumper,String::Bag>
          Bag;

  explicit ConfigurationDumper(System& inSystem, Evolver& inEvolver, std::string inName="");
  virtual ~ConfigurationDumper() { }

  virtual void read(XMLNode::Handle& inNode);

protected:
  System&  mSystem;     //!< Reference to the associated system.
  Evolver& mEvolver;    //!< Reference to the associated evolver.

};

}

#endif // Beagle_ConfigurationDumper_hpp

