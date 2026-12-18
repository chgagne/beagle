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
 *  \file   Beagle/LinGP/InitializationOp.hpp
 *  \brief  Definition of the class LinGP::InitializationOp.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 *
 *  Declares Beagle::LinGP::InitializationOp, the random initialization of linear
 *  GP individuals.
 */

#ifndef Beagle_LinGP_InitializationOp_hpp
#define Beagle_LinGP_InitializationOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/Int.hpp"

namespace Beagle
{
namespace LinGP
{

/*!
 *  \class InitializationOp Beagle/LinGP/InitializationOp.hpp "Beagle/LinGP/InitializationOp.hpp"
 *  \brief Linear GP initialization: programs of random length filled with random
 *    instructions.
 *  \ingroup LinGPF
 *  \ingroup LinGPOp
 *
 *  The default `InitializationOp` of the LinGP package. Beagle::EC::InitializationOp
 *  sizes the demes, reads seed individuals if a seeds file is given, and calls
 *  initIndividual() for each other individual; this class implements
 *  initIndividual(). The lengths drawn here are final: no LinGP operator changes
 *  the length of a program afterwards.
 *
 *  \par Algorithm
 *  The number of values \e m of `lingp.init.minsize` is the number of programs
 *  per individual. initIndividual() resizes the individual to \e m genotypes and,
 *  for each program \e i:
 *  1. allocates a program with the factory's `Genotype` concept
 *     (`LinGP-Program` by default);
 *  2. draws its length \e n uniformly in \f$[\mathrm{min}_i, \mathrm{max}_i]\f$,
 *     both included, the \e i-th values of `lingp.init.minsize` and
 *     `lingp.init.maxsize`;
 *  3. fills its \e n positions with instructions drawn uniformly from
 *     instruction set \e i of the Beagle::LinGP::InstructionSuperSet, each through
 *     its giveReference().
 *
 *  \par
 *  For example, with `lingp.init.minsize` = `2/5` and `lingp.init.maxsize` =
 *  `10/5`, each individual has two programs, the first of 2 to 10 instructions
 *  and the second of exactly 5.
 *
 *  \par
 *  initIndividual() first checks, in every build, that both parameters have
 *  the same number of values, at least one, that every minimum is above 0, and
 *  that \f$\mathrm{min}_i \le \mathrm{max}_i\f$ for each pair; it throws a
 *  Beagle::ValidationException otherwise. It then checks that the super set has
 *  \e m non-empty instruction sets (Beagle::LinGP::InstructionSuperSet::checkInstructionSets()).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `lingp.init.minsize` | IntArray | 2 | Minimum length of each program at initialization, one value per program (`S1/S2/.../Sn`). |
 *  | `lingp.init.maxsize` | IntArray | 10 | Maximum length of each program at initialization, one value per program. |
 *  The defaults are the constructor arguments. The operator also uses the
 *  parameters registered by Beagle::EC::InitializationOp: `ec.repro.prob`,
 *  `ec.pop.size` and `ec.init.seedsfile`.
 *
 *  \par XML
 *  As for Beagle::EC::InitializationOp, for example `<LinGP-InitializationOp/>`.
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per system; the sizes are read from the register
 *  at each call of initIndividual(), and the draws use the system's randomizer.
 *
 *  \sa Beagle::EC::InitializationOp, Beagle::LinGP::InstructionSet
 */
class InitializationOp : public EC::InitializationOp
{

public:

	//! LinGP::InitializationOp allocator type.
	typedef AllocatorT<InitializationOp, EC::InitializationOp::Alloc> Alloc;
	//! LinGP::InitializationOp handle type.
	typedef PointerT<InitializationOp, EC::InitializationOp::Handle> Handle;
	//! LinGP::InitializationOp bag type.
	typedef ContainerT<InitializationOp, EC::InitializationOp::Bag> Bag;

	explicit InitializationOp(IntArray    inMinInitSize = IntArray(1, 2),
	                          IntArray    inMaxInitSize = IntArray(1, 10),
	                          std::string inName = "LinGP-InitializationOp");
	//! Destructor.
	virtual ~InitializationOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void initIndividual(Beagle::Individual& outIndividual, Beagle::Context& ioContext);

	/*!
	 *  \brief Returns the minimum program lengths, one per program.
	 *  \return Constant reference to the value of `lingp.init.minsize` once
	 *    registerParams() has run, to the constructor's value before.
	 */
	const IntArray& getMinInitSize() const
	{
		return *mMinInitSize;
	}

	/*!
	 *  \brief Returns the minimum program lengths, one per program.
	 *  \return Reference to the value of `lingp.init.minsize` once registerParams()
	 *    has run, to the constructor's value before.
	 */
	IntArray& getMinInitSize()
	{
		return *mMinInitSize;
	}

	/*!
	 *  \brief Returns the maximum program lengths, one per program.
	 *  \return Constant reference to the value of `lingp.init.maxsize` once
	 *    registerParams() has run, to the constructor's value before.
	 */
	const IntArray& getMaxInitSize() const
	{
		return *mMaxInitSize;
	}

	/*!
	 *  \brief Returns the maximum program lengths, one per program.
	 *  \return Reference to the value of `lingp.init.maxsize` once registerParams()
	 *    has run, to the constructor's value before.
	 */
	IntArray& getMaxInitSize()
	{
		return *mMaxInitSize;
	}

protected:

	IntArray::Handle mMinInitSize;  //!< Minimum program lengths (`lingp.init.minsize`); its size is the number of programs.
	IntArray::Handle mMaxInitSize;  //!< Maximum program lengths (`lingp.init.maxsize`).
};

}
}

#endif // Beagle_LinGP_InitializationOp_hpp
