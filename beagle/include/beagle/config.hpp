/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/config.hpp
 *  \brief   Contains all the customizable macros.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:48:04 $
 */

#ifndef Beagle_config_hpp
#define Beagle_config_hpp


// --------- Configuration of the environment (define the desired macros here). ----------

// #define Beagle_NoDebug   0
// #define Beagle_UseRTTI   1
// #define Beagle_UseSGISTL 1

// --------------------- End of the configuration of the environment ---------------------


/*!
 * Do not define this flag unless your application is renowned stable. Desactivate several bound
 *  checking, cast validation and internal state validity. By default, the macro is not set unless
 *  the "standard" macro NDEBUG is set.
 * \def   Beagle_NoDebug
 * \brief Preprocessing flag that desactivate several internal checking when defined.
 */
#ifdef NDEBUG

#ifndef Beagle_NoDebug
#define Beagle_NoDebug 0
#elif   Beagle_NoDebug != 0
#if     Beagle_NoDebug != 1
#define Beagle_NoDebug 1
#endif  // Beagle_NoDebug != 1
#endif  // Beagle_NoDebug

#else  // NDEBUG

#ifndef Beagle_NoDebug
#define Beagle_NoDebug 1
#elif   (Beagle_NoDebug != 0) & (Beagle_NoDebug != 1)
#define Beagle_NoDebug 1
#endif  // Beagle_NoDebug

#endif // NDEBUG


/*!
 * Mainly to enable the use of dynamic_cast instead of static_cast in the templated
 *  castObjectT functions.
 * \def   Beagle_UseRTTI
 * \brief Preprocessing flag to activate RunTime Type Identification use in Beagle.
 */
#ifndef Beagle_UseRTTI
#define Beagle_UseRTTI 0
#elif   (Beagle_UseRTTI != 0) & (Beagle_UseRTTI != 1)
#define Beagle_UseRTTI 1
#endif  // Beagle_UseRTTI


/*!
 * Mainly to enable the use of std::hash_map instead of std::map.
 * \def   Beagle_UseSGISTL
 * \brief Preprocessing flag to activate if you use the SGI STL.
 */
#ifndef Beagle_UseSGISTL
#define Beagle_UseSGISTL 0
#elif   (Beagle_UseSGISTL != 0) & (Beagle_UseSGISTL != 1)
#define Beagle_UseSGISTL 1
#endif  // Beagle_UseSGISTL


#endif // Beagle_config_hpp

