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
 *  \file   Beagle/LinGP/CrossoverOnePointOp.hpp
 *  \brief  Definition of the class LinGP::CrossoverOnePointOp.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::CrossoverOnePointOp, the one-point crossover of
 *  linear GP programs.
 */

#ifndef Beagle_LinGP_CrossoverOnePointOp_hpp
#define Beagle_LinGP_CrossoverOnePointOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/CrossoverOp.hpp"
#include "Beagle/EC/CrossoverOnePointOpT.hpp"
#include "Beagle/LinGP/Program.hpp"

namespace Beagle
{
namespace LinGP
{

/*!
 *  \class CrossoverOnePointOp Beagle/LinGP/CrossoverOnePointOp.hpp "Beagle/LinGP/CrossoverOnePointOp.hpp"
 *  \brief One-point crossover of linear GP programs.
 *  \ingroup LinGPF
 *  \ingroup LinGPOp
 *
 *  Beagle::EC::CrossoverOnePointOpT applied to Beagle::LinGP::Program, with its
 *  own register key; the algorithm, the XML element and the threading are
 *  described there. The parents exchange the instruction handles before a cut
 *  point; when an individual has several programs, the cut is drawn over their
 *  concatenation (each program counted up to the shorter of the two parents'),
 *  the programs before the cut program are exchanged whole, and the programs
 *  after it are left unchanged. It is the default `CrossoverOp` of the LinGP
 *  package.
 *
 *  \par
 *  Program lengths never change: within the cut program, positions are
 *  exchanged one for one, and only the positions that exist in both parents
 *  (up to the shorter program) take part, so a longer program keeps its tail;
 *  a program exchanged whole moves to the other individual with its length. With the mutation, which also
 *  replaces in place, a program keeps the length it received at
 *  initialization for the whole run.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `lingp.cx1p.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor argument `inMatingPbName`.
 *
 *  \sa Beagle::LinGP::CrossoverTwoPointsOp, Beagle::LinGP::CrossoverUniformOp
 */
class CrossoverOnePointOp : public EC::CrossoverOnePointOpT<Program>
{

public:

	//! LinGP::CrossoverOnePointOp allocator type.
	typedef AllocatorT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<Program>::Alloc> Alloc;
	//! LinGP::CrossoverOnePointOp handle type.
	typedef PointerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<Program>::Handle> Handle;
	//! LinGP::CrossoverOnePointOp bag type.
	typedef ContainerT<CrossoverOnePointOp, EC::CrossoverOnePointOpT<Program>::Bag> Bag;

	/*!
	 *  \brief Constructs a linear GP one-point crossover operator.
	 *  \param inMatingPbName Register key of the mating probability; the XML
	 *    attribute `matingpb` can replace it.
	 *  \param inName Name of the operator, its XML tag and factory name.
	 */
	explicit CrossoverOnePointOp(std::string inMatingPbName = "lingp.cx1p.prob",
	                             std::string inName = "LinGP-CrossoverOnePointOp") :
		EC::CrossoverOnePointOpT<Program>(inMatingPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverOnePointOp()
	{ }
};

}
}

#endif // Beagle_LinGP_CrossoverOnePointOp_hpp
