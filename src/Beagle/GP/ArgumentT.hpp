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
 *  \file   Beagle/GP/ArgumentT.hpp
 *  \brief  Definition and implementation of the class template GP::ArgumentT.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::ArgumentT, the argument terminal of ADF and module trees
 *  for a given value type.
 */

#ifndef Beagle_GP_ArgumentT_hpp
#define Beagle_GP_ArgumentT_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"
#include "Beagle/GP/ArgumentT.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class ArgumentT Beagle/GP/ArgumentT.hpp "Beagle/GP/ArgumentT.hpp"
 *  \brief Argument terminal whose values are of type \p T.
 *  \tparam T Type of the argument values, a Beagle::Object with an allocator type
 *    `T::Alloc` (for example Beagle::Double, Beagle::Int, Beagle::Bool).
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *
 *  The class to instantiate for ADF and module arguments: it gives
 *  Beagle::GP::Argument the allocator of \p T, so that values are allocated,
 *  copied and cached with the right type and, in strongly typed GP, the
 *  argument's return type is \p T. Everything else, the generator, the shared
 *  frame stacks and the evaluation modes, is described in Beagle::GP::Argument.
 *  The primitive super set predefines `ARG` (Double), `ARGI` (Int) and `ARGB`
 *  (Bool), all in eCaching mode.
 *
 *  deparse() writes an argument as its name and index, `ARG0` for the first
 *  argument of the called tree.
 *
 *  \sa Beagle::GP::Argument, Beagle::GP::ADF, Beagle::GP::Module
 */
template <class T>
class ArgumentT : public GP::Argument
{

public:

	//! GP::ArgumentT allocator type.
	typedef AllocatorT<ArgumentT<T>, GP::Argument::Alloc>
		Alloc;
	//! GP::ArgumentT handle type.
	typedef PointerT<ArgumentT<T>, GP::Argument::Handle>
		Handle;
	//! GP::ArgumentT bag type.
	typedef ContainerT<ArgumentT<T>, GP::Argument::Bag>
		Bag;

	explicit ArgumentT(unsigned int inEvalMode = eCaching,
	                   unsigned int inIndex = eGenerator,
	                   std::string  inName = "ARG");
	//! Destructor.
	virtual ~ArgumentT()
	{ }

	virtual std::string          deparse(std::vector<std::string>& lSubTrees) const;
	virtual GP::Argument::Handle generateArgument(unsigned int inIndex) const;

protected:

	explicit ArgumentT(Beagle::GP::Argument::SharedData::Handle inSharedData,
	                   unsigned int inIndex, std::string inName);
};

}
}


/*!
 *  \brief Constructs an argument primitive with new shared data.
 *  \param inEvalMode Evaluation mode (Beagle::GP::Argument::ArgumentsEvaluationMode),
 *    eCaching by default.
 *  \param inIndex Index of the argument; eGenerator (the default) for a generator.
 *  \param inName Name of the primitive; it must match the argument name of the
 *    invokers that call trees using it.
 */
template <class T>
Beagle::GP::ArgumentT<T>::ArgumentT(unsigned int inEvalMode,
                                    unsigned int inIndex,
                                    std::string  inName) :
	Beagle::GP::Argument(new typename T::Alloc, inEvalMode, inIndex, inName)
{ }


/*!
 *  \brief Constructs an instance that shares the data of its generator.
 *  \param inSharedData Shared data of the generator.
 *  \param inIndex Index of the argument.
 *  \param inName Name of the primitive (the generator's).
 */
template <class T>
Beagle::GP::ArgumentT<T>::ArgumentT(Beagle::GP::Argument::SharedData::Handle inSharedData,
                                    unsigned int                             inIndex,
                                    std::string                              inName) :
	Beagle::GP::Argument(inSharedData, inIndex, inName)
{ }


/*!
 *  \brief Writes the argument in an expression as its name followed by its index.
 *  \param lSubTrees Unused (an argument has no child).
 *  \return For example `ARG0` for the first argument of the called tree (the
 *    index is the `id` attribute of the XML node); the name alone for a generator.
 */
template <class T>
std::string Beagle::GP::ArgumentT<T>::deparse(std::vector<std::string>& /*lSubTrees*/) const
{
	if(getIndex() == eGenerator) return getName();
	return getName() + uint2str(getIndex());
}


/*!
 *  \brief Creates an instance of this argument with the given index.
 *  \param inIndex Index of the argument the instance stands for.
 *  \return A new ArgumentT with the same name and shared data.
 */
template <class T>
Beagle::GP::Argument::Handle Beagle::GP::ArgumentT<T>::generateArgument(unsigned int inIndex) const
{
	Beagle_StackTraceBeginM();
	return new GP::ArgumentT<T>(mSharedData, inIndex, getName());
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_ArgumentT_hpp
