/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   SpambaseEvalOp.hpp
 *  \brief  Definition of the type SpambaseEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2002/07/16 19:44:45 $
 */

#ifndef SpambaseEvalOp_hpp
#define SpambaseEvalOp_hpp

#include <string>
#include <vector>
#include "beagle/GP.hpp"

#define Spambase_Filename "../data/spambase.data"
#define Spambase_DataSize 4601
#define Spambase_TestSize 400


/*!
 *  The spambase problem consist into classifying e-mails into category spam and non-spam.
 *  \brief The individual evaluation class operator for the spambase problem.
 */
class SpambaseEvalOp : public Beagle::GP::EvaluationOp {

public:

  //! SpambaseEvalOp allocator type.
  typedef Beagle::AllocatorT<SpambaseEvalOp,Beagle::GP::EvaluationOp::Alloc>
          Alloc;
  //!< SpambaseEvalOp handle type.
  typedef Beagle::PointerT<SpambaseEvalOp,Beagle::GP::EvaluationOp::Handle>
          Handle;
  //!< SpambaseEvalOp bag type.
  typedef Beagle::ContainerT<SpambaseEvalOp,Beagle::GP::EvaluationOp::Bag>
          Bag;

  explicit SpambaseEvalOp(std::string inName="SpambaseEvalOp");

  virtual void initialize(Beagle::System& ioSystem);
  virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
                                           Beagle::GP::Context& ioContext);
          void readData(std::string inFilename, unsigned int inSizeData);

protected:
  Beagle::String::Handle mSpambaseFilename;  //!< Name of the file containing the data.
  std::vector< std::vector<Beagle::Double> > mInputs;  //!< Spambase data inputs.
  std::vector<Beagle::Bool> mOutputs;        //!< Desired tags of the data (1=spam,0=non-spam).
  std::vector<unsigned int> mShuffledTable;  //!< Shuffled index table of the data.

};

#endif // SpambaseEvalOp_hpp
