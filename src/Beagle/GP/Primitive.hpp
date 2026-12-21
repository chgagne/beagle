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
 *  \file   Beagle/GP/Primitive.hpp
 *  \brief  Definition of the type GP::Primitive.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 *
 *  Declares Beagle::GP::Primitive, the base class of the nodes of GP trees. Also
 *  defines the documentation group Primit.
 */

/*!
 *  \defgroup Primit GP Primitives
 *  \ingroup GPF
 *  \brief The primitives of GP trees: the base class, the sets they are drawn from,
 *    and the library of ready-made functions and terminals.
 *
 *  A GP program is a tree whose nodes are primitives: functions, which take the
 *  values of their children as arguments, and terminals, which take none.
 *  Every primitive derives from Beagle::GP::Primitive and implements
 *  Beagle::GP::Primitive::execute(), which computes the node's value and evaluates
 *  the children it needs through the argument methods (get1stArgument() and its
 *  relatives). Interpreting a tree (Beagle::GP::Tree::interpret()) is executing its
 *  root.
 *
 *  The primitives a tree may use form a Beagle::GP::PrimitiveSet: initialization
 *  and mutation operators draw from it, with a selection bias per primitive. The
 *  sets of all the trees of an individual (the main tree and its ADFs) are held by
 *  the Beagle::GP::PrimitiveSuperSet, a System component, which also keeps a map
 *  of primitives by name: the names under which primitive sets are read from a
 *  configuration file and trees from a milestone.
 *
 *  The library primitives are grouped by kind: arithmetic and elementary functions
 *  (MathPrimit), logical operations on Bool values (BoolPrimit), bitwise operations
 *  on Int values (BitwisePrimit) and the functional primitives, which hold values,
 *  draw random constants or call other trees (FunctPrimit). Problem-specific
 *  primitives (the moves of the ant, the comparisons of spambase) are written in
 *  the examples by deriving from Beagle::GP::Primitive.
 */

#ifndef Beagle_GP_Primitive_hpp
#define Beagle_GP_Primitive_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/NamedObject.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/GP/Datum.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

namespace Beagle
{
namespace GP
{

// Forward declaration.
class Context;

/*!
 *  \class Primitive Beagle/GP/Primitive.hpp "Beagle/GP/Primitive.hpp"
 *  \brief Base class of GP primitives, the functions and terminals that form the
 *    nodes of GP trees.
 *  \ingroup GPF
 *  \ingroup Primit
 *
 *  A primitive has a name (Beagle::NamedObject), the XML tag of its nodes and the
 *  key by which primitive sets find it, and a number of arguments, its arity: the
 *  number of children of every node that holds it (0 for a terminal). A subclass
 *  implements execute() and, for strongly typed GP, getArgType() and
 *  getReturnType(); the other virtual methods have defaults suited to a plain
 *  function or terminal.
 *
 *  \par Execution
 *  Interpretation is recursive and driven by the primitives themselves.
 *  Beagle::GP::Tree::interpret() pushes the root index on the context's call stack
 *  and calls the root's execute(). A primitive computes its value in the datum it
 *  is given and obtains the values of its children by calling getArgument(),
 *  getArguments() or get1stArgument(), get2ndArgument(), get3rdArgument(); each of
 *  these finds the child's index in the packed tree (see Beagle::GP::Tree: the
 *  first child of node \e i is \e i + 1, each next one follows the subtree of the
 *  previous one), counts one more executed node and checks the time limit of the
 *  context, pushes the child's index on the call stack, calls the child's
 *  execute(), and pops it. So, inside execute(), the top of the call stack is always the index of the
 *  node being executed, and the stack holds the path from the root. A primitive
 *  chooses which children it evaluates and in what order: an if-then-else evaluates
 *  only one branch, a primitive with side effects (the ant's moves) may evaluate
 *  its children several times or not at all.
 *
 *  \par
 *  The datum passed to execute() is an object of the type the parent expects
 *  (Beagle::Double for the arithmetic primitives); primitives cast it with
 *  castObjectT and write their value into it. Results are computed in place, with
 *  no allocation beyond the temporaries the primitive declares.
 *
 *  \par Arity requests: ArgumentKind
 *  Code that asks a primitive set or a primitive for a primitive passes a
 *  number of arguments: an exact arity (\c 0, eTerminal, for a terminal), or one of
 *  two special values, eBranch (any primitive with at least one argument) and
 *  eAny (any primitive). getSelectionWeight() interprets these values: by default
 *  it returns 1 when the primitive matches the request and 0 otherwise, and
 *  Beagle::GP::PrimitiveSet::select() builds its roulette from these weights times
 *  the primitive's bias.
 *
 *  \par Generators: giveReference()
 *  Trees do not hold copies of their primitives. When a node is created
 *  (initialization, mutation, reading a tree), the code calls giveReference() on
 *  the primitive drawn from the set and stores the handle it returns. The default
 *  returns the primitive itself, so all the nodes of all the trees share the
 *  instance held by the primitive set. A generator returns a new instance instead:
 *  an ephemeral constant (Beagle::GP::EphemeralT) draws a value, a generic
 *  argument (Beagle::GP::Argument) an index, an invoker (Beagle::GP::ADF) a tree to
 *  call. A primitive that keeps per-node data must therefore be a generator.
 *
 *  \par Values
 *  Some primitives hold a value that the program sets or reads by name: the
 *  variables of a problem (Beagle::GP::TokenT), set by an evaluation operator for each
 *  fitness case through Beagle::GP::EvaluationOp::setValue(), and the ephemeral
 *  constants (Beagle::GP::EphemeralT). Such primitives return true from
 *  haveValue() and implement getValue() and setValue(); the defaults throw.
 *  Beagle::GP::EvaluationOp::setValue() calls setInputValue(), which also gets
 *  the evaluation's context (since 4.1.0); its default calls setValue(), and a
 *  per-thread primitive overrides it to write the slot of the context's thread
 *  (Beagle::GP::TokenT does).
 *
 *  \par Strongly typed GP
 *  With RTTI (`BEAGLE_HAVE_RTTI`), getArgType() and getReturnType() give the
 *  types of the arguments and of the value, and validate() checks a node against
 *  its parent (or against the tree's root type for a root). A NULL type matches
 *  any type. The defaults of getArgType() and getReturnType() throw, so every
 *  primitive used by constrained operators or by Beagle::GP::Tree::validate()
 *  must override them; the library primitives do.
 *
 *  \par XML
 *  A node is written as an element named after its primitive, holding the
 *  attributes written by writeContent() (none by default; the value of an
 *  ephemeral, the index of an argument) and, inside a tree, the elements of its
 *  children:
 *  \code{.xml}
 *  <ADD><X/><E value="0.57033052993938327"/></ADD>
 *  \endcode
 *  Beagle::GP::Tree writes the element itself and calls writeContent(); write(),
 *  which writes the element alone, is what serialize() uses. On reading, the tree
 *  calls giveReference() on the primitive of the element's name, then
 *  readWithContext() on the new reference, which checks the tag and reads the
 *  attributes.
 *
 *  \par Threading
 *  A primitive shared by all nodes is executed by every thread that interprets a
 *  tree, so execute() must not write member data. A primitive with state written
 *  during execution or by setValue() (the value of a variable, a stack) keeps it
 *  per thread, in a Beagle::PerThreadT, and resizes it in setNumberOfThreads(),
 *  which Beagle::GP::EvaluationOp calls through the primitive super set before each
 *  evaluation of a deme, outside parallel regions. In execute() and
 *  setInputValue(), the slot to use is that of the context's thread,
 *  `local(ioContext.getThreadIndex())` (see Beagle::ThreadIndex), which needs no
 *  call into the OpenMP runtime.
 *
 *  \sa Beagle::GP::Tree, Beagle::GP::PrimitiveSet, Beagle::GP::Context
 */
class Primitive : public NamedObject
{

public:

	//! Special numbers of arguments, used to ask for a kind of primitive (see the class description).
	enum ArgumentKind
	{
		eTerminal = 0,             //!< A terminal: a primitive of no argument.
		eBranch = (UINT_MAX - 1),  //!< A function: any primitive with at least one argument.
		eAny = UINT_MAX            //!< Any primitive, terminal or function.
	};

	//! GP::Primitive allocator type.
	typedef AbstractAllocT<Primitive, Object::Alloc>
		Alloc;
	//! GP::Primitive handle type.
	typedef PointerT<Primitive, Object::Handle>
		Handle;
	//! GP::Primitive bag type.
	typedef ContainerT<Primitive, Object::Bag>
		Bag;

	explicit Primitive(unsigned int inNumberArguments = GP::Primitive::eAny,
	                   std::string  inName = "UnnamedPrimitive");
	//! Destructor.
	virtual ~Primitive()
	{ }

	/*!
	 *  \brief Computes the value of the node being executed.
	 *  \param outDatum Receives the value; an object of the type the parent expects
	 *    (the tree's result type at the root).
	 *  \param ioContext Context of the interpretation; the top of its call stack is
	 *    the index of this node in the current tree.
	 *
	 *  Implemented by each primitive. It evaluates the children it needs with the
	 *  argument methods (getArgument(), get1stArgument() and the others) and writes its
	 *  value into \p outDatum. See the class description.
	 */
	virtual void execute(GP::Datum& outDatum, GP::Context& ioContext) = 0;

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string deparse(std::vector<std::string>& lSubTrees) const;
	unsigned int        getChildrenNodeIndex(unsigned int inN, GP::Context& ioContext) const;
	inline unsigned int getNumberArguments() const;
	virtual double      getSelectionWeight(unsigned int inNumberArguments,
	                                       GP::Context& ioContext) const;
	virtual void        getValue(Object& outValue);
	virtual bool        haveValue() const;
	virtual Handle      giveReference(unsigned int inNumberArguments, GP::Context& ioContext);
	virtual bool        isEqual(const Object& inRightObj) const;
	virtual bool        isSelectionWeightStable(unsigned int inNumberArguments) const;
	virtual void        registerParams(System& ioSystem);
	virtual void        readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext);
	inline void         setNumberArguments(unsigned int inNumberArguments);
	virtual void        setNumberOfThreads(unsigned int inCount);
	virtual void        setValue(const Object& inValue);
	virtual void        setInputValue(const Object& inValue, GP::Context& ioContext);
	virtual bool        validate(GP::Context& ioContext) const;
	virtual void        write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void        writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	inline unsigned int getArgumentIndex(unsigned int         inN,
	                                     Beagle::GP::Context& ioContext) const;
	inline void         getArgument(unsigned int         inN,
	                                Beagle::GP::Datum&   outResult,
	                                Beagle::GP::Context& ioContext);
	inline void         getArguments(Beagle::GP::Datum    outResults[],
	                                 size_t               inSizeTDatum,
	                                 Beagle::GP::Context& ioContext);
	inline void         get1stArgument(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext);
	inline void         get2ndArgument(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext);
	inline void         get3rdArgument(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext);

private:

	unsigned int mNumberArguments;  //!< Arity: number of children of the nodes holding the primitive.
};

}
}

#endif // Beagle_GP_Primitive_hpp
