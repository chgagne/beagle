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
 *  \file   Beagle/LinGP/CrossoverUniformOp.hpp
 *  \brief  Definition of the class LinGP::CrossoverUniformOp.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::CrossoverUniformOp, the uniform crossover of linear
 *  GP programs.
 */

#ifndef Beagle_LinGP_CrossoverUniformOp_hpp
#define Beagle_LinGP_CrossoverUniformOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/CrossoverOp.hpp"
#include "Beagle/EC/CrossoverUniformOpT.hpp"
#include "Beagle/LinGP/Program.hpp"

namespace Beagle
{
namespace LinGP
{

/*!
 *  \class CrossoverUniformOp Beagle/LinGP/CrossoverUniformOp.hpp "Beagle/LinGP/CrossoverUniformOp.hpp"
 *  \brief Uniform crossover of linear GP programs.
 *  \ingroup LinGPF
 *  \ingroup LinGPOp
 *
 *  Beagle::EC::CrossoverUniformOpT applied to Beagle::LinGP::Program, with its
 *  own register keys; the algorithm, the XML element and the threading are
 *  described there. In every program, each position held by both parents has
 *  its two instruction handles exchanged with the distribution probability.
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
 *  | `lingp.cxunif.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  | `lingp.cxunif.distribprob` | Double | 0.5 | Probability of exchanging each position. |
 *  Both keys are constructor arguments.
 *
 *  \sa Beagle::LinGP::CrossoverOnePointOp, Beagle::LinGP::CrossoverTwoPointsOp
 */
class CrossoverUniformOp : public EC::CrossoverUniformOpT<Program>
{

public:

	//! LinGP::CrossoverUniformOp allocator type.
	typedef AllocatorT<CrossoverUniformOp, EC::CrossoverUniformOpT<Program>::Alloc> Alloc;
	//! LinGP::CrossoverUniformOp handle type.
	typedef PointerT<CrossoverUniformOp, EC::CrossoverUniformOpT<Program>::Handle> Handle;
	//! LinGP::CrossoverUniformOp bag type.
	typedef ContainerT<CrossoverUniformOp, EC::CrossoverUniformOpT<Program>::Bag> Bag;

	/*!
	 *  \brief Constructs a linear GP uniform crossover operator.
	 *  \param inMatingPbName Register key of the mating probability; the XML
	 *    attribute `matingpb` can replace it.
	 *  \param inDistribPbName Register key of the distribution probability; the
	 *    XML attribute `distrpb` can replace it.
	 *  \param inName Name of the operator, its XML tag and factory name.
	 */
	explicit CrossoverUniformOp(std::string inMatingPbName = "lingp.cxunif.prob",
	                            std::string inDistribPbName = "lingp.cxunif.distribprob",
	                            std::string inName = "LinGP-CrossoverUniformOp") :
		EC::CrossoverUniformOpT<Program>(inMatingPbName, inDistribPbName, inName)
	{ }

	//! Destructor.
	virtual ~CrossoverUniformOp()
	{ }
};

}
}

#endif // Beagle_LinGP_CrossoverUniformOp_hpp
