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
 *  \file   beagle/Stats.hpp
 *  \brief  Definition of class Stats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.21 $
 *  $Date: 2003/09/18 15:55:22 $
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
#include "beagle/RunTimeException.hpp"
#include "beagle/XMLParser.hpp"
#include "beagle/XMLStreamer.hpp"

namespace Beagle {


/*!
 *  \struct Measure beagle/Stats.hpp "beagle/Stats.hpp"
 *  \brief Statistical measure of an evolution.
 *  \ingroup ECF
 *  \ingroup FitStats
 */
struct Measure {
  std::string mId;    //!< Id of the measure.
  double      mAvg;   //!< Average of the statistic measure.
  double      mStd;   //!< Standard deviation of the statistic measure.
  double      mMax;   //!< Maximum of the statistic measure.
  double      mMin;   //!< Minimum of the statistic measure.

  explicit Measure(std::string inId = "",
                   double inAvg = 0.0,
                   double inStd = 0.0,
                   double inMax = 0.0,
                   double inMin = 0.0);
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
                 unsigned int inPopSize=0,
                 bool         inValid=false);  
  virtual ~Stats() { }

  virtual void read(XMLNode::Handle& inNode);
  virtual void write(XMLStreamer& ioStreamer) const;     

  /*!
   *  \brief Add an item to the statistics.
   *  \param inTag Tag of the statistics item.
   *  \param inValue Value of item to add.
   *  \throw RunTimeException If the item is already in the stats.
   */
  inline void addItem(std::string inTag, double inValue)
  {
    std::map<std::string,double>::const_iterator lIterObj = mItemMap.find(inTag);
    if(lIterObj != mItemMap.end())
      throw Beagle_RunTimeExceptionM("Could not add item to statistics as it already exist!");
    mItemMap[inTag] = inValue;
  }

  /*!
   *  \brief Clear items of the statistics.
   */
  inline void Stats::clearItems()
  {
    mItemMap.clear();
  }

  /*!
   *  \brief  Delete an item from the statistics.
   *  \param  inTag Tag of the statistics item.
   *  \return Value item deleted.
   *  \throw  RunTimeException If the item is not in the stats.
   */
  inline double deleteItem(std::string inTag)
  {
    std::map<std::string,double>::iterator lIterObj = mItemMap.find(inTag);
    if(lIterObj == mItemMap.end()) {
      std::ostringstream lOSS;
      lOSS << "Item named \"" << inTag << "\" is not in the statistics!";
      throw Beagle_RunTimeExceptionM(lOSS.str());
    }
    double lValue = lIterObj->second;
    mItemMap.erase(lIterObj);
    return lValue;
  }
   
  /*!
   *  \brief  Get value of an item of the statistics.
   *  \param  inTag Item of the statistics item.
   *  \return Value of item.
   *  \throw  RunTimeException if there is no entry associated with the tag.
   */
  inline double& getItem(std::string inTag)
  {
    std::map<std::string,double>::iterator lIterObj = mItemMap.find(inTag);
    if(lIterObj == mItemMap.end()) {
      std::ostringstream lOSS;
      lOSS << "Item named \"" << inTag << "\" is not in the statistics!";
      throw Beagle_RunTimeExceptionM(lOSS.str());
    }
    return lIterObj->second;
  }

  /*!
   *  \brief  Get value of an item of the statistics.
   *  \param  inTag Item of the statistics item.
   *  \return Value of item.
   *  \throw  RunTimeException if there is no entry associated with the tag.
   */
  inline const double& getItem(std::string inTag) const
  {
    std::map<std::string,double>::const_iterator lIterObj = mItemMap.find(inTag);
    if(lIterObj == mItemMap.end()) {
      std::ostringstream lOSS;
      lOSS << "Item named \"" << inTag << "\" is not in the statistics!";
      throw Beagle_RunTimeExceptionM(lOSS.str());
    }
    return lIterObj->second;
  }
  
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
   *  \return Population size associated to the stats.
   */
  inline unsigned int getPopSize() const
  {
    return mPopSize;
  }
  
  /*!
   *  \brief Is given item is in the statistics.
   *  \param inTag Tag of the statistics item.
   */
  inline bool existItem(std::string inTag) const
  {
    std::map<std::string,double>::const_iterator lIterObj = mItemMap.find(inTag);
    return (lIterObj != mItemMap.end());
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
   *  \brief Add an item to the statistics.
   *  \param inTag Tag of the statistics item.
   *  \param inValue Value of item to modify.
   */
  inline void modifyItem(std::string inTag, double inValue)
  {
    mItemMap[inTag] = inValue;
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
   *  \brief Set the generational values of the stats.
   *  \param inId Stats id.
   *  \param inGeneration Generation value.
   *  \param inPopSize Population size.
   *  \param inValid If the stats are valid or not.
   */  
  inline void setGenerationValues(std::string inId,
                                  unsigned int inGeneration,
                                  unsigned int inPopSize,
                                  bool inValid=true)
  {
    mId = inId;
    mGeneration = inGeneration;
    mPopSize = inPopSize;
    mValid = inValid;
  }
  
protected:
  std::map<std::string,double>  mItemMap;     //!< Statistics item evaluated.
  std::string                   mId;          //!< Id of the stats.
  unsigned int                  mGeneration;  //!< Generation at which the measure had been taken.
  unsigned int                  mPopSize;     //!< Population size.
  bool                          mValid;       //!< Flag that indicate whether the stats are valids.
  
};

}

#endif // Beagle_Stats_hpp
