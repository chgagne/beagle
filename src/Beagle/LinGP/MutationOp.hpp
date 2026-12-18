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
 *  \file   Beagle/LinGP/MutationOp.hpp
 *  \brief  Definition of the class LinGP::MutationOp.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::MutationOp, the instruction replacement mutation of
 *  linear GP.
 */

#ifndef Beagle_LinGP_MutationOp_hpp
#define Beagle_LinGP_MutationOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/MutationOp.hpp"


namespace Beagle
{
namespace LinGP
{

/*!
 *  \class MutationOp Beagle/LinGP/MutationOp.hpp "Beagle/LinGP/MutationOp.hpp"
 *  \brief Linear GP mutation: replaces instructions by random instructions of
 *    the same set.
 *  \ingroup LinGPF
 *  \ingroup LinGPOp
 *
 *  The default `MutationOp` of the LinGP package. Like every
 *  Beagle::EC::MutationOp, it is applied to an individual with the individual
 *  mutation probability, as a breeder or as a standard operator (see
 *  Beagle::EC::MutationOp); this class implements mutate().
 *
 *  \par Algorithm
 *  For each program \e i of the individual and each position \e j of the
 *  program, a number is drawn uniformly in [0, 1); if it is at most the
 *  instruction mutation probability \e p (`lingp.mut.instructpb`), the
 *  instruction at \e j is replaced by an instruction drawn uniformly from
 *  instruction set \e i of the Beagle::LinGP::InstructionSuperSet (through its
 *  giveReference()). Each instruction is thus replaced with probability \e p,
 *  and a program of \e n instructions has on average \f$p\,n\f$ positions
 *  redrawn; since the draw may return the instruction already there, fewer
 *  actually change. The length of the program never changes. With \e p >= 1
 *  every position is redrawn. With \e p = 0 a position is still redrawn when
 *  the draw is exactly 0, which happens with probability \f$2^{-32}\f$
 *  (Beagle::Randomizer::rollUniform() divides a 32-bit word by \f$2^{32}\f$).
 *  mutate() returns true if at least one position was redrawn.
 *
 *  \par
 *  The super set must hold a non-empty instruction set for each program of the
 *  individual; mutate() checks it (Beagle::LinGP::InstructionSuperSet::checkInstructionSets()).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `lingp.mut.indpb` | Double | 1.0 | Probability that an individual is mutated (see Beagle::EC::MutationOp). |
 *  | `lingp.mut.instructpb` | Double | 0.05 | Probability \e p that each instruction is redrawn; must be >= 0. |
 *  Both keys are constructor arguments. This class registers the individual
 *  probability before Beagle::EC::MutationOp does, so its default, 1.0,
 *  replaces the base class's 0.1.
 *
 *  \par XML
 *  The operator's name with two optional attributes: `mutationpb`, the key of
 *  the individual mutation probability, and `mutinstructpb`, the key of the
 *  instruction mutation probability (defaults: the constructor arguments). Both
 *  are written.
 *  \code{.xml}
 *  <LinGP-MutationOp mutationpb="lingp.mut.indpb" mutinstructpb="lingp.mut.instructpb"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per system; \e p is read from the register at
 *  each call of mutate(), and the draws use the system's randomizer (the
 *  calling thread's under OpenMP).
 *
 *  \sa Beagle::EC::MutationOp, Beagle::LinGP::InstructionSet
 */
class MutationOp : public EC::MutationOp
{

public:

	//! LinGP::MutationOp allocator type.
	typedef AllocatorT<MutationOp, EC::MutationOp::Alloc> Alloc;
	//! LinGP::MutationOp handle type.
	typedef PointerT<MutationOp, EC::MutationOp::Handle> Handle;
	//! LinGP::MutationOp bag type.
	typedef ContainerT<MutationOp, EC::MutationOp::Bag> Bag;

	explicit MutationOp(std::string inMutationPbName = "lingp.mut.indpb",
	                    std::string inInstructMutatePbName = "lingp.mut.instructpb",
	                    std::string inName = "LinGP-MutationOp");
	//! Destructor.
	virtual ~MutationOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Double::Handle mInstructMutateProba;  //!< Probability that each instruction is redrawn (`lingp.mut.instructpb`).
	std::string    mInstructMutatePbName;  //!< Register key of the instruction mutation probability.
};

}
}

#endif // Beagle_LinGP_MutationOp_hpp
