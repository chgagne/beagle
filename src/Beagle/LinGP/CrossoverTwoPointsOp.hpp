/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/LinGP/CrossoverTwoPointsOp.hpp
 *  \brief  Definition of the class LinGP::CrossoverTwoPointsOp.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::CrossoverTwoPointsOp, the two-point crossover of
 *  linear GP programs.
 */

#ifndef Beagle_LinGP_CrossoverTwoPointsOp_hpp
#define Beagle_LinGP_CrossoverTwoPointsOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/CrossoverOp.hpp"
#include "Beagle/EC/CrossoverTwoPointsOpT.hpp"
#include "Beagle/LinGP/Program.hpp"

namespace Beagle
{
namespace LinGP
{

/*!
 *  \class CrossoverTwoPointsOp Beagle/LinGP/CrossoverTwoPointsOp.hpp "Beagle/LinGP/CrossoverTwoPointsOp.hpp"
 *  \brief Two-point crossover of linear GP programs.
 *  \ingroup LinGPF
 *  \ingroup LinGPOp
 *
 *  Beagle::EC::CrossoverTwoPointsOpT applied to Beagle::LinGP::Program, with its
 *  own register key; the algorithm, the XML element and the threading are
 *  described there. The parents exchange the segment of instruction handles
 *  between two cut points; when an individual has several programs, one
 *  program, chosen with probability proportional to its usable length, is
 *  crossed and the others are left unchanged.
 *
 *  \par
 *  Program lengths never change: positions are exchanged one for one, and
 *  only the positions that exist in both parents (up to the shorter program)
 *  take part, so a longer program keeps its tail. With the mutation, which also
 *  replaces in place, a program keeps the length it received at
 *  initialization for the whole run.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `lingp.cx2p.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor argument `inMatingPbName`.
 *
 *  \sa Beagle::LinGP::CrossoverOnePointOp, Beagle::LinGP::CrossoverUniformOp
 */
class CrossoverTwoPointsOp : public EC::CrossoverTwoPointsOpT<Program>
{

public:

	//! LinGP::CrossoverTwoPointsOp allocator type.
	typedef AllocatorT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<Program>::Alloc> Alloc;
	//! LinGP::CrossoverTwoPointsOp handle type.
	typedef PointerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<Program>::Handle> Handle;
	//! LinGP::CrossoverTwoPointsOp bag type.
	typedef ContainerT<CrossoverTwoPointsOp, EC::CrossoverTwoPointsOpT<Program>::Bag> Bag;

	/*!
	 *  \brief Constructs a linear GP two-point crossover operator.
	 *  \param inMatingPbName Register key of the mating probability; the XML
	 *    attribute `matingpb` can replace it.
	 *  \param inName Name of the operator, its XML tag and factory name.
	 */
	explicit CrossoverTwoPointsOp(std::string inMatingPbName = "lingp.cx2p.prob",
	                              std::string inName = "LinGP-CrossoverTwoPointsOp") :
		EC::CrossoverTwoPointsOpT<Program>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverTwoPointsOp()
	{ }
};

}
}

#endif // Beagle_LinGP_CrossoverTwoPointsOp_hpp
