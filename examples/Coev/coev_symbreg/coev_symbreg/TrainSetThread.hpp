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
 *  \file   TrainSetThread.hpp
 *  \brief  Definition of the type TrainSetThread.
 *  \author Jiachuan Wang <jiacwang@ecs.umass.edu>
 *  \author Christian Gagne <cgagne@gel.ulaval.ca>
 *  $Revision: 1.1 $
 *  $Date: 2003/11/04 13:12:22 $
 */

#ifndef TrainSetThread_hpp
#define TrainSetThread_hpp

#include <vector>

#include "Threading/Threading.hpp"

#include "beagle/Beagle.hpp"
#include "beagle/GA.hpp"
#include "beagle/GP.hpp"
#include "beagle/Coev.hpp"


/*!
 *  \class TrainSetThread TrainSetThread.hpp "TrainSetThread.hpp"
 *  \brief Thread class for the training set population.
 *  \ingroup TrainSet
 */
class TrainSetThread : public Threading::Thread {
  
public: 
  TrainSetThread(std::string inConfigFilename="trainset-thread.conf");
  ~TrainSetThread();

protected:
  virtual void main();

  std::string mConfigFilename;   //!< Configuration filename
  
};

#endif // TrainSetThread_hpp

