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
 *  \file   beagle/Stats.hpp
 *  \brief  Definition of class Stats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2003/04/30 18:28:42 $
 */

#ifndef Beagle_Stats_hpp
#define Beagle_Stats_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/ContainerAllocatorT.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

namespace Beagle {


/*!
 *  \struct Measure beagle/Stats.hpp "beagle/Stats.hpp"
 *  \brief Statistical measure of an evolution.
 *  \ingroup ECF
 *  \ingroup FitStats
 */
struct Measure {
  std::string mId;    //!< Id of the measure.
  float       mAvg;   //!< Average of the statistic measure.
  float       mStd;   //!< Standard deviation of the statistic measure.
  float       mMax;   //!< Maximum of the statistic measure.
  float       mMin;   //!< Minimum of the statistic measure.

  explicit Measure(std::string inId = "",
                   float inAvg = 0.0,
                   float inStd = 0.0,
                   float inMax = 0.0,
                   float inMin = 0.0);
};


/*!
 *  \class Stats beagle/Stats.hpp "beagle/Stats.hpp"
 *  \brief Generation statistics measure.
 *  \ingroup ECF
 *  \ingroup FitStats
 */
class Stats : public Object,
              public std::vector<Measure> {

public:

  //! Stats allocator type.
  typedef AllocatorT<Stats,Object::Alloc>
          Alloc;
  //! Stats handle type.
  typedef PointerT<Stats,Object::Handle>
          Handle;
  //! Stats bag type.
  typedef ContainerT<Stats,Object::Bag>
          Bag;

  explicit Stats(std::string  inId="",          
                 unsigned int inGeneration=0,    
                 unsigned int inProcessed=0,
                 unsigned int inTotalProcessed=0,
                 unsigned int inPopSize=0,
                 bool         inValid=false);  
  virtual ~Stats() { }

  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;     

  /*!
   *  \return Id of the stats.
   */
  inline std::string getId() const
  {
    return mId;
  }
      
  /*!
   *  \return Generation of the stats.
   */
  inline unsigned int getGeneration() const
  {
    return mGeneration;
  }

  /*!
   *  \brief Get the number of individuals processed in the generation.
   *  \return Number of individuals processed.
   */
  inline unsigned int getProcessed() const
  {
    return mProcessed;
  }

  /*!
   *  \brief Get the total number of individuals processed in the evolution.
   *  \return Total number of individuals processed.
   */
  inline unsigned int getTotalProcessed() const
  {
    return mTotalProcessed;
  }
  
  /*!
   *  \return Population size of the stats.
   */
  inline unsigned int getPopSize() const
  {
    return mPopSize;
  } 
  
  /*!
   *  \brief Return validity of the stats.
   *  \return True if stats are valid, false if not.
   */
  inline bool isValid() const
  {
    return mValid;
  }

  /*!
   *  \brief Invalidate the stats.
   */
  inline void setInvalid()
  {
    mValid = false;
  }

  /*!
   *  \brief Validate the stats.
   */
  inline void setValid()
  {
    mValid = true;
  }

  /*!
   *  \brief Set the number of individuals processed in the generation.
   *  \param inProcessed Number of individuals processed.
   */
  inline void setProcessed(unsigned int inProcessed)
  {
    mProcessed = inProcessed;
  }

  /*!
   *  \brief Set the total number of individuals processed in the evolution.
   *  \param inTotalProcessed Total number of individuals processed.
   */
  inline void setTotalProcessed(unsigned int inTotalProcessed)
  {
    mTotalProcessed = inTotalProcessed;
  }
      
  /*!
   *  \brief Set the generational values of the stats.
   *  \param inId Stats id.
   *  \param inGeneration Generation value.
   *  \param inPopSize Population size value.
   *  \param inValid If the stats are valid or not.
   */  
  inline void setGenerationValues(std::string  inId,
                                  unsigned int inGeneration,
                                  unsigned int inPopSize,
                                  bool         inValid=true)
  {
    mId = inId;
    mGeneration = inGeneration;
    mPopSize = inPopSize;
    mValid = inValid;
  }
  
  
protected:
  std::string  mId;             //!< Id of the stats.
  unsigned int mGeneration;     //!< Generation at which the measure had been taken.
  unsigned int mProcessed;      //!< Number of individual processed in the generation.
  unsigned int mTotalProcessed; //!< Total number of individual processed in the evolution.
  unsigned int mPopSize;        //!< Population size associated to the stats.
  bool         mValid;          //!< Flag that indicate whether the stats are valids or not.

};

}

#endif // Beagle_Stats_hpp
