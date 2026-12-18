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
 *  \file   Beagle/GP/Invoker.hpp
 *  \brief  Definition of the class GP::Invoker.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *
 *  Declares Beagle::GP::Invoker, the base class of the primitives that call
 *  another tree (ADFs and modules).
 */

#ifndef Beagle_GP_Invoker_hpp
#define Beagle_GP_Invoker_hpp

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

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \class Invoker Beagle/GP/Invoker.hpp "Beagle/GP/Invoker.hpp"
 *  \brief Base class of the primitives that call another tree: the node's
 *    children are the arguments, the called tree computes the value.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *
 *  An invoker node works like a function call. Its arity is the number of
 *  arguments of the called tree (Beagle::GP::Tree::getNumberArguments()); inside
 *  the called tree, argument primitives (Beagle::GP::Argument) named by the
 *  invoker's argument name (getArgsName()) stand for the values of the node's
 *  children. Invoker implements what is common to the two kinds of calls; the
 *  subclasses say which trees can be called and where they are:
 *  - Beagle::GP::ADF calls another tree of the same individual (automatically
 *    defined functions);
 *  - Beagle::GP::Module calls a module tree stored in the system's
 *    Beagle::GP::ModuleVectorComponent (evolutionary module acquisition).
 *
 *  \par Generator and bound invokers
 *  Like an ephemeral constant, an invoker is in one of two states, given by its
 *  index (getIndex()):
 *  - a **generator** has the index Beagle::GP::Invoker::eGenerator and usually the
 *    arity Beagle::GP::Primitive::eAny. This is the instance put in a primitive
 *    set. Its selection weight is the number of trees it could call in the
 *    current context (getCandidatesToInvoke()), so it is never drawn when there
 *    is none. When an operator draws it, giveReference() picks one candidate
 *    uniformly and generateInvoker() returns a new instance bound to it;
 *  - a **bound** invoker has the index of the called tree and that tree's arity.
 *    It is what tree nodes hold.
 *
 *  \par Execution
 *  execute() gets the called tree (getInvokedTree()). If the call has
 *  arguments, it looks up, in the called tree's primitive set, the argument
 *  primitive named getArgsName() and pushes an argument frame on it
 *  (Beagle::GP::Argument::pushExecutionContext(): depending on the argument's
 *  evaluation mode, it evaluates the node's children right away, or keeps a
 *  copy of the context set to this node so that the children are evaluated
 *  when the called tree reads its arguments). It then calls invoke(), which the subclass
 *  defines to switch the context to the called tree and execute its root, and
 *  pops the argument frame. An exception thrown during the call pops the frame
 *  too, then goes on to the caller.
 *
 *  \par XML
 *  A bound invoker is written with the index of the called tree in the attribute
 *  `id`, its children being the argument subtrees:
 *  \code{.xml}
 *  <ADF id="1"><X/><MUL><X/><X/></MUL></ADF>
 *  \endcode
 *  On reading, the arity is the number of child elements.
 *
 *  \sa Beagle::GP::ADF, Beagle::GP::Module, Beagle::GP::Argument
 */
class Invoker : public Primitive
{

public:

	//! Special values of the invoked tree index.
	enum InvokerKind
	{
		eGenerator = UINT_MAX  //!< The invoker is a generator, bound to no tree (see the class description).
	};

	//! GP::Invoker allocator type.
	typedef AbstractAllocT<Invoker, Primitive::Alloc>
		Alloc;
	//! GP::Invoker handle type.
	typedef PointerT<Invoker, Primitive::Handle>
		Handle;
	//! GP::Invoker bag type.
	typedef ContainerT<Invoker, Primitive::Bag>
		Bag;

	explicit Invoker(unsigned int inIndex = eGenerator,
	                 unsigned int inNumberArgs = Beagle::GP::Primitive::eAny,
	                 std::string  inName = "INVK",
	                 std::string  inArgsName = "ARG");
	//! Destructor.
	virtual ~Invoker()
	{ }

	/*!
	 *  \brief Creates a new invoker of the subclass, bound to a tree.
	 *  \param inIndex Index of the tree to call, as given by
	 *    getCandidatesToInvoke(); giveReference() passes eGenerator when there is
	 *    no candidate.
	 *  \param inName Name of the new primitive (giveReference() passes the
	 *    generator's).
	 *  \param inArgsName Argument name of the new primitive (giveReference() passes
	 *    the generator's).
	 *  \param ioContext Evolutionary context.
	 *  \return Handle to the new invoker, whose arity is the called tree's number
	 *    of arguments.
	 */
	virtual Handle generateInvoker(unsigned int inIndex,
	                               std::string  inName,
	                               std::string  inArgsName,
	                               GP::Context& ioContext) const = 0;

	/*!
	 *  \brief Lists the trees an invoker placed at the context's position may call.
	 *  \param outCandidates Receives the indices of the callable trees; cleared first.
	 *  \param inNumberArguments Arity asked: a number of arguments,
	 *    Beagle::GP::Primitive::eAny (any tree) or eBranch (trees with at least one
	 *    argument).
	 *  \param ioContext GP context; its genotype, genotype index and call stack
	 *    describe the position of the node in the tree being built or checked.
	 *
	 *  The subclass rules out calls that would recurse (see Beagle::GP::ADF and
	 *  Beagle::GP::Module).
	 */
	virtual void getCandidatesToInvoke(std::vector<unsigned int>& outCandidates,
	                                   unsigned int               inNumberArguments,
	                                   GP::Context&               ioContext) const = 0;

	/*!
	 *  \brief Returns the tree this bound invoker calls.
	 *  \param ioContext GP context, which gives the individual or the system.
	 *  \return Handle to the called tree.
	 */
	virtual GP::Tree::Handle getInvokedTree(GP::Context& ioContext) const = 0;

	/*!
	 *  \brief Executes the called tree and returns its value; the arguments are
	 *    already prepared by execute().
	 *  \param outResult Receives the value of the called tree's root.
	 *  \param ioTree Tree to execute.
	 *  \param ioContext GP context; the subclass switches its genotype to
	 *    \p ioTree, pushes the root on the call stack, and restores both afterwards.
	 */
	virtual void invoke(GP::Datum& outResult, GP::Tree::Handle ioTree, GP::Context& ioContext) = 0;

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual double                getSelectionWeight(unsigned int inNumberArguments, GP::Context& ioContext) const;
	virtual GP::Primitive::Handle giveReference(unsigned int inNumberArguments, GP::Context& ioContext);
	virtual void                  execute(GP::Datum& outResult, GP::Context& ioContext);
	virtual bool                  isSelectionWeightStable(unsigned int inNumberArguments) const;
	virtual void                  readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext);
	virtual bool                  validate(GP::Context& ioContext) const;
	virtual void                  writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the name of the argument primitives the called tree uses.
	 *  \return Argument name given to the constructor (for example `ARG`).
	 */
	inline std::string getArgsName() const
	{
		Beagle_StackTraceBeginM();
		return mArgsName;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the index of the called tree.
	 *  \return Index of the tree (in the individual for an ADF, in the module
	 *    vector for a module), or eGenerator for a generator.
	 */
	inline unsigned int getIndex() const
	{
		Beagle_StackTraceBeginM();
		return mIndex;
		Beagle_StackTraceEndM();
	}

protected:

	std::string  mArgsName;  //!< Name of the argument primitives of the called tree.
	unsigned int mIndex;     //!< Index of the called tree, or eGenerator.
};

}
}


#endif // Beagle_GP_Invoker_hpp
