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
 *  \file   beagle/SteadyStateOp.hpp
 *  \brief  Definition of the class SteadyStateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2003/04/16 20:17:59 $
 */

#ifndef Beagle_SteadyStateOp_hpp
#define Beagle_SteadyStateOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/CrossoverOp.hpp"
#include "beagle/MutationOp.hpp"
#include "beagle/SelectionOp.hpp"
#include "beagle/EvaluationOp.hpp"


namespace Beagle {

/*!
 *  \class SteadyStateOp beagle/SteadyStateOp.hpp "beagle/SteadyStateOp.hpp"
 *  \brief Steady state adapter operator.
 *  \ingroup ECF
 *  \ingroup Op
 */
class SteadyStateOp : public Operator {

public:

  //! SteadyStateOp allocator type
  typedef AllocatorT<SteadyStateOp,Operator::Alloc>
          Alloc;
  //! SteadyStateOp handle type.
  typedef PointerT<SteadyStateOp,Operator::Handle>
          Handle;
  //! SteadyStateOp bag type.
  typedef ContainerT<SteadyStateOp,Operator::Bag>
          Bag;

  explicit SteadyStateOp(EvaluationOp::Handle inEvaluationOp=NULL,
                         SelectionOp::Handle inSelectionOp=NULL,
                         std::string inName="SteadyStateOp");
  virtual ~SteadyStateOp() { }

  /*!
   *  \brief Set the evaluation operator of the steady state operator.
   *  \return Evaluation operator used.
   */
  EvaluationOp::Handle getEvaluationOp() const
  {
    return mEvaluationOp;
  }

  /*!
   *  \brief Set the selection operator of the steady state operator.
   *  \return Selection operator used.
   */
  SelectionOp::Handle getSelectionOp() const
  {
    return mSelectionOp;
  }

  /*!
   *  \brief Set the evaluation operator of the steady state operator.
   *  \param inEvaluationOp Evaluation operator to use.
   */
  void setEvaluationOp(EvaluationOp::Handle inEvaluationOp)
  {
    mEvaluationOp = inEvaluationOp;
  }

  /*!
   *  \brief Set the selection operator of the steady state operator.
   *  \param inSelectionOp Selection operator to use.
   */
  void setSelectionOp(SelectionOp::Handle inSelectionOp)
  {
    mSelectionOp = inSelectionOp;
  }

  virtual void initialize(System& ioSystem);
          void insertCrossoverOp(CrossoverOp::Handle inCrossoverOp);
          void insertMutationOp(MutationOp::Handle inMutationOp);
  virtual void operate(Deme& ioDeme, Context& ioContext);

protected:
  CrossoverOp::Bag     mCrossoverOpSet;     //!< Set of crossover operators to use.
  MutationOp::Bag      mMutationOpSet;      //!< Set of mutation operators to use.
  EvaluationOp::Handle mEvaluationOp;       //!< Evaluation operator to use.
  SelectionOp::Handle  mSelectionOp;        //!< Selection operator to use.
  Float::Handle        mReproductionProba;  //!< Reproduction probability of the steady state.

};

}

#endif // Beagle_SteadyStateOp_hpp
