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
 *  \file    beagle/GP.hpp
 *  \brief   File to include to import all the GP specific Beagle classes.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.21 $
 *  $Date: 2002/06/12 16:47:46 $
 */

/*!
 *  \namespace Beagle::GP
 *  \brief     Namespace of all the classes of the Open Beagle GP framework.
 */


#ifndef Beagle_GP_hpp
#define Beagle_GP_hpp


// Beagle generic components

#include "beagle/Beagle.hpp"

// GP framework

#include "beagle/GP/Context.hpp"
#include "beagle/GP/Datum.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveSet.hpp"
#include "beagle/GP/PrimitiveSuperSet.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/PrimitiveInline.hpp"
#include "beagle/GP/Deme.hpp"
#include "beagle/GP/Vivarium.hpp"
#include "beagle/GP/KozaFitness.hpp"
#include "beagle/GP/CrossoverOp.hpp"
#include "beagle/GP/StandardMutationOp.hpp"
#include "beagle/GP/ShrinkMutationOp.hpp"
#include "beagle/GP/SwapMutationOp.hpp"
#include "beagle/GP/InitFullOp.hpp"
#include "beagle/GP/InitGrowOp.hpp"
#include "beagle/GP/InitHalfOp.hpp"
#include "beagle/GP/EvaluationOp.hpp"
#include "beagle/GP/MaxHitsTermOp.hpp"
#include "beagle/GP/ReadMilestoneOp.hpp"
#include "beagle/GP/GenerationalEvolver.hpp"
#include "beagle/GP/SteadyStateEvolver.hpp"
#include "beagle/GP/TokenT.hpp"
#include "beagle/GP/AdfT.hpp"
#include "beagle/GP/EphemeralT.hpp"
#include "beagle/GP/EphemeralDouble.hpp"
#include "beagle/GP/AddT.hpp"
#include "beagle/GP/SubtractT.hpp"
#include "beagle/GP/MultiplyT.hpp"
#include "beagle/GP/DivideT.hpp"
#include "beagle/GP/Sin.hpp"
#include "beagle/GP/Cos.hpp"
#include "beagle/GP/Exp.hpp"
#include "beagle/GP/Log.hpp"
#include "beagle/GP/And.hpp"
#include "beagle/GP/Or.hpp"
#include "beagle/GP/Xor.hpp"
#include "beagle/GP/Nand.hpp"
#include "beagle/GP/Nor.hpp"
#include "beagle/GP/Not.hpp"

#endif // Beagle_GP_hpp

