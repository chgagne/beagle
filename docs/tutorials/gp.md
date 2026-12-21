---
title: Genetic programming (symbreg)
parent: Tutorials
nav_order: 2
---

# Tutorial: genetic programming

This tutorial shows how to solve a problem with tree-based genetic programming
(GP) in Open BEAGLE, following the `symbreg` example in
[`src/Beagle-Examples/symbreg/`](https://github.com/chgagne/beagle/tree/devel/src/Beagle-Examples/symbreg).
It assumes the [genetic algorithm tutorial](ga.md), which introduces the
system, packages, evaluation operator and configuration file; this page covers
what GP adds. The code blocks are quoted from the files of the example and of
the library, without change.

## What GP needs

To evolve programs for a problem with GP, three things must be defined:

- the **type of data** the programs handle. Open BEAGLE calls it the *datum*;
  it can be any Open BEAGLE object, here `Double`, a floating-point number;
- the **primitives**, the operations and values from which the program trees
  are built: functions, which take arguments (`+`, `sin`, ...), and terminals,
  which take none (a variable, a constant). They form the *primitive set*;
  a valid set has at least one function and one terminal;
- the **fitness**: how good a program is on the problem.

For an introduction to GP itself, see J. R. Koza, *Genetic Programming: On the
Programming of Computers by Means of Natural Selection*, MIT Press, 1992, and
W. Banzhaf, P. Nordin, R. E. Keller and F. D. Francone, *Genetic Programming:
An Introduction*, Morgan Kaufmann, 1998.

## The symbolic regression problem

Symbolic regression searches for a function, in symbolic form, that fits a set
of data points. The example is the problem of Koza (1992, pages 162 to 169):

| | |
|---|---|
| Objective | Find the function f(x) = x<sup>4</sup> + x<sup>3</sup> + x<sup>2</sup> + x from 20 sampled points (x<sub>i</sub>, f(x<sub>i</sub>)). |
| Datum | `Double` |
| Terminals | `X` (the variable), `E` (ephemeral random constants drawn in [-1, 1]) |
| Functions | `ADD`, `SUB`, `MUL`, `DIV` (protected: returns 1 when the denominator is within 0.001 of 0), `SIN`, `COS`, `EXP`, `LOG` (protected: log of the absolute value, 1 near 0) |
| Fitness cases | 20 points with x<sub>i</sub> drawn uniformly in [-1, 1] |
| Fitness | 1 / (1 + RMSE), where RMSE is the root mean square error over the 20 points; 1 is a perfect fit |
| Termination | 50 generations (`ec.term.maxgen`), or a fitness of 1 |

The example's `ReadMe.txt` also lists a terminal `PI`; its line in `main` is
commented out, so the runs below do not use it.

## The main routine

`SymbRegMain.cpp`:

```cpp
int main(int argc, char *argv[])
{
	try {

		// Build primitives
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
		lSet->insert(new GP::Add);
		lSet->insert(new GP::Subtract);
		lSet->insert(new GP::Multiply);
		lSet->insert(new GP::Divide);
		lSet->insert(new GP::Sin);
		lSet->insert(new GP::Cos);
		lSet->insert(new GP::Exp);
		lSet->insert(new GP::Log);
		lSet->insert(new GP::TokenT<Double>("X"));
		lSet->insert(new GP::EphemeralDouble);
		// lSet->insert(new GP::TokenT<Double>("Pi", Double(M_PI)));

		// Build a system with GP package
		System::Handle lSystem = new System;
		lSystem->addPackage(new GP::PackageBase(lSet));
		lSystem->addPackage(new STGP::PackageConstrained);

		// Add data set for regression component
		lSystem->addComponent(new DataSetRegression);

		// Add evaluation operator allocator
		lSystem->setEvaluationOp("SymbRegEvalOp", new SymbRegEvalOp::Alloc);

		// Initialize the evolver
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);

		// Create population
		Vivarium::Handle lVivarium = new Vivarium;

		// Launch evolution
		lEvolver->evolve(lVivarium, lSystem);

	} catch(Exception& inException) {
		inException.terminate();
	} catch(exception& inException) {
		cerr << "Standard exception caught:" << endl;
		cerr << inException.what() << endl << flush;
		return 1;
	} catch(...) {
		cerr << "Unknown exception caught!" << endl << flush;
		return 1;
	}
	return 0;
}
```

The steps are those of the [GA tutorial](ga.md#the-main-routine), with three
additions:

1. **The primitive set.** A `GP::PrimitiveSet` receives one instance of each
   primitive, allocated with `new` (the set then owns it). `GP::Add` to
   `GP::Log` are arithmetic primitives of the library on `Double`.
   `GP::TokenT<Double>("X")` is a terminal that holds a value set by the
   program, the variable of the problem; its name is `"X"`.
   `GP::EphemeralDouble` is an ephemeral random constant: each time
   it is placed in a tree, it takes a new random value.
2. **The packages.** `GP::PackageBase(lSet)` is the GP package, built on the
   primitive set; it adds the GP classes to the factory (trees, GP
   individuals, the GP context, initialization, crossover and mutation
   operators) and the primitive set to the system. `STGP::PackageConstrained`
   adds the operators of constrained GP, which respect the argument and return
   types of the primitives, and makes them the default initialization,
   crossover and mutation. The configuration files choose the operators
   explicitly, so these defaults apply only to a run without `-OBconf`.
3. **The data set.** `DataSetRegression` is a component of the system: an
   object that the system holds by name, that operators can look up and that
   is written to the milestone. It holds the points to fit.

The order of the handles matters: the system is declared before the vivarium,
so the vivarium, and every tree in it, is destroyed first. Since 4.1.0, the
system owns the primitives of the sets and deletes them when it is destroyed,
and the tree nodes do not count their references to them: a tree must never
outlive its system. Keep the system handle for as long as you keep
individuals (a Debug build stops with a message if a tree outlives it).

## Primitives

A primitive is a class derived from `GP::Primitive` that defines `execute`.
The library's `GP::Add` is `GP::AddT<Double>`, declared in
`src/Beagle/GP/AddT.hpp`:

```cpp
template <class T>
class AddT : public Primitive
{

public:

	//! GP::AddT allocator type.
	typedef AllocatorT<AddT<T>,Primitive::Alloc>
	Alloc;
	//! GP::AddT handle type.
	typedef PointerT<AddT<T>,Primitive::Handle>
	Handle;
	//! GP::AddT bag type.
	typedef ContainerT<AddT<T>,Primitive::Bag>
	Bag;

	explicit AddT(std::string inName="ADD");
	virtual ~AddT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual std::string deparse(std::vector<std::string>& lSubTrees) const;
	virtual void        execute(GP::Datum& outResult, GP::Context& ioContext);

};
```

The constructor gives the number of arguments, 2, and the name of the
primitive, `ADD` by default:

```cpp
template <class T>
Beagle::GP::AddT<T>::AddT(std::string inName) :
		Beagle::GP::Primitive(2, inName)
{ }
```

`execute` computes the value of the primitive:

```cpp
template <class T>
void Beagle::GP::AddT<T>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	T& lResult = castObjectT<T&>(outResult);
	get1stArgument(lResult, ioContext);
	T lArg2;
	get2ndArgument(lArg2, ioContext);
	lResult += lArg2;
	Beagle_StackTraceEndM();
}
```

`outResult` receives the result. It is a `GP::Datum`, which is `Beagle::Object`,
so `castObjectT` turns it into a reference to the datum type. `get1stArgument`
and `get2ndArgument` evaluate the two subtrees of the node and put their values
in their first argument. `deparse` writes the primitive in infix notation, and
`getArgType` and `getReturnType` give the types used by strongly typed GP.

A primitive of your own follows the same pattern: derive from
`GP::Primitive`, call its constructor with the number of arguments and a name,
define `execute`, and insert an instance in the primitive set. The primitive
names are the element names of the trees in the logs and milestones, as shown
below.

## The evaluation operator

As in the [GA tutorial](ga.md#the-evaluation-operator), `evaluate` runs on
several threads at once in a build with OpenMP; `setValue` sets the value of a
terminal for the thread of the context, so the code below is thread-safe.
`SymbRegEvalOp.hpp`:

```cpp
class SymbRegEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! SymbRegEvalOp allocator type.
	typedef Beagle::AllocatorT< SymbRegEvalOp, Beagle::GP::EvaluationOp::Alloc > Alloc;
	//!< SymbRegEvalOp handle type.
	typedef Beagle::PointerT< SymbRegEvalOp, Beagle::GP::EvaluationOp::Handle > Handle;
	//!< SymbRegEvalOp bag type.
	typedef Beagle::ContainerT <SymbRegEvalOp, Beagle::GP::EvaluationOp::Bag > Bag;

	SymbRegEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	        Beagle::GP::Context& ioContext);
	virtual void init(Beagle::System& ioSystem);

protected:

	Beagle::DataSetRegression::Handle mDataSet;  //!< Set of sampled data.

};
```

For GP, the base class is `GP::EvaluationOp`, and `evaluate` receives a
`GP::Individual` and a `GP::Context`. `SymbRegEvalOp.cpp`:

```cpp
SymbRegEvalOp::SymbRegEvalOp() :
		GP::EvaluationOp("SymbRegEvalOp")
{ }


/*!
 *  \brief Evaluate the individual fitness for the symbolic regression problem.
 *  \param inIndividual Individual to evaluate.
 *  \param ioContext Evolutionary context.
 *  \return Handle to the fitness measure,
 */
Fitness::Handle SymbRegEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	const GP::InputSlot lSlotX = bindInput("X", ioContext);
	double lSquareError = 0.;
	for(unsigned int i=0; i<mDataSet->size(); i++) {
		Beagle_AssertM((*mDataSet)[i].second.eigen().size() == 1);
		const Double lX((*mDataSet)[i].second.eigen()[0]);
		setValue(lSlotX, lX, ioContext);
		const Double lY((*mDataSet)[i].first);
		Double lResult;
		inIndividual.run(lResult, ioContext);
		const double lError = lY-lResult;
		lSquareError += (lError*lError);
	}
	const double lMSE  = lSquareError / mDataSet->size();
	const double lRMSE = sqrt(lMSE);
	const double lFitness = 1. / (1. + lRMSE);
	return new EC::FitnessSimple(lFitness);
}


/*!
 * \brief Initialize the operator by sampling the function to regress.
 * \param ioSystem System to use to sample.
 */
void SymbRegEvalOp::init(System& ioSystem)
{
	GP::EvaluationOp::init(ioSystem);

	// Get reference to data set component
	mDataSet = castHandleT<Beagle::DataSetRegression>(ioSystem.getComponent("DataSetRegression"));
	if(mDataSet == NULL) {
		throw Beagle_RunTimeExceptionM("'DataSetRegression' component not found in System, impossible to proceed further!");
	}

	// If data set is empty, initialize it with random samples of quartic polynomial
	if(mDataSet->size() == 0) {
		mDataSet->resize(20);
		for(unsigned int i=0; i<mDataSet->size(); i++) {
			const double lX = ioSystem.getRandomizer().rollUniform(-1., 1.);
			const double lY = lX*(lX*(lX*(lX+1.)+1.)+1.);
			(*mDataSet)[i].first = lY;
			(*mDataSet)[i].second.eigen().resize(1);
			(*mDataSet)[i].second.eigen()[0] = lX;
		}
	}
}
```

**`evaluate`** runs the individual on each point of the data set.
`bindInput("X", ioContext)` finds, once per evaluation, the primitives named
`X` (the `GP::TokenT<Double>` of `main`) in the primitive sets;
`setValue(lSlotX, lX, ioContext)` sets their value for each point (the slot is
valid in this evaluation only: bind it again at each call of `evaluate`;
`setValue("X", lX, ioContext)` does the same with a lookup by name), then
`inIndividual.run(lResult, ioContext)` interprets the tree and puts its value
in `lResult`. The method sums the squared errors and returns the fitness,
1 / (1 + RMSE), as an `EC::FitnessSimple`.

**`init`** is called once, after the parameters are read and the system is
initialized, and before the first evaluation. That is the place for setup
that needs the random number generator, whose seed may come from the command
line or a configuration file. It looks up the `DataSetRegression` component of
the system and, if it is empty, fills it with 20 random points of the quartic
polynomial. An overridden `init` must call the `init` of its base class first.

## The configuration file

`symbreg-generational.conf`:

```xml
<?xml version="1.0" encoding="ISO-8859-1"?>
<Beagle>
  <Evolver>
    <BootStrapSet>
      <GP-InitHalfOp/>
      <SymbRegEvalOp/>
      <GP-StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <TermMaxFitnessOp fitness="1.0"/>
      <MilestoneWriteOp/>
    </BootStrapSet>
    <MainLoopSet>
      <GenerationalOp>
        <SymbRegEvalOp>
          <GP-CrossoverOp>
            <SelectTournamentOp/>
            <SelectTournamentOp/>
          </GP-CrossoverOp>
        </SymbRegEvalOp>
        <SymbRegEvalOp>
          <GP-MutationStandardOp>
            <SelectTournamentOp/>
          </GP-MutationStandardOp>
        </SymbRegEvalOp>
        <SymbRegEvalOp>
          <GP-MutationShrinkOp>
            <SelectTournamentOp/>
          </GP-MutationShrinkOp>
        </SymbRegEvalOp>
        <SymbRegEvalOp>
          <GP-MutationSwapOp>
            <SelectTournamentOp/>
          </GP-MutationSwapOp>
        </SymbRegEvalOp>
        <SelectTournamentOp/>
      </GenerationalOp>
      <MigrationRingOp/>
      <GP-StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <TermMaxFitnessOp fitness="1.0"/>
      <MilestoneWriteOp/>
    </MainLoopSet>
  </Evolver>
  <System>
    <Register>
      <Entry key="ec.repro.prob">0.05</Entry>
      <Entry key="gp.cx.indpb">0.8</Entry>
      <Entry key="gp.mutshrink.indpb">0.05</Entry>
      <Entry key="gp.mutstd.indpb">0.05</Entry>
      <Entry key="gp.mutswap.indpb">0.05</Entry>
    </Register>
  </System>
</Beagle>
```

The structure is that of the [onemax configuration](ga.md#the-configuration-file),
with the GP operators:

- `GP-InitHalfOp`: ramped half-and-half initialization, half of the trees
  built with the *grow* method and half with the *full* method, with depths
  between `gp.init.mindepth` and `gp.init.maxdepth`;
- `GP-CrossoverOp`: exchange of two subtrees between two individuals;
- `GP-MutationStandardOp` (replace a subtree by a new random one),
  `GP-MutationShrinkOp` (replace a node by one of its subtrees) and
  `GP-MutationSwapOp` (replace a node by another primitive with the same
  number of arguments);
- `GP-StatsCalcFitnessSimpleOp`: the fitness statistics, plus the depth and
  size of the trees.

The four branches of the `GenerationalOp` are drawn with the probabilities set
in the `Register`: 0.8 for crossover, 0.05 for each mutation and 0.05 for
reproduction. `MigrationRingOp` exchanges individuals between demes; with the
default single deme it does nothing, and the program says so in its log.
The GP package sets the default population size to 500.

`symbreg-steadystate.conf` has the same operators under a `SteadyStateOp`. The
other files try other algorithms: `symbreg-hillclimbing.conf`,
`symbreg-hfc.conf` (hierarchical fair competition), `symbreg-ema.conf`
(modules, with `GP-ModuleCompressOp` and `GP-ModuleExpandOp`) and
`symbreg-adfs.conf` (automatically defined functions).

## Running

```
cd build/bin/symbreg
./symbreg -OBconf=symbreg-generational.conf -OBec.rand.seed=1
```

The log on the console starts as in the GA tutorial. Each generation logs the
statistics of the deme and of the vivarium, with two measures more than for a
GA: the depth and the size (number of nodes) of the trees. Generation 0
(output of an Apple clang Release build, trimmed where marked with `...`):

```
    ...
    <Log>Evolving generation 0</Log>
    <Log>
      <Stats type="Stats" id="deme0" generation="0" popsize="500">
        <Item key="processed">500</Item>
        <Item key="total-processed">500</Item>
        <Measure id="fitness">
          <Avg>0.356073833722</Avg>
          <Std>0.104391644093</Std>
          <Max>0.6486875248</Max>
          <Min>0.00160400050628</Min>
        </Measure>
        <Measure id="treedepth">
          <Avg>3.40000009537</Avg>
          <Std>1.13603746891</Std>
          <Max>5</Max>
          <Min>2</Min>
        </Measure>
        <Measure id="treesize">
          <Avg>6.44000005722</Avg>
          <Std>4.73320245743</Std>
          <Max>25</Max>
          <Min>2</Min>
        </Measure>
      </Stats>
    </Log>
    ...
```

and the last generation:

```
    ...
    </Log>
    <Log>
      <Stats type="Stats" id="vivarium" generation="50" popsize="500">
        <Item key="processed">284</Item>
        <Item key="total-processed">21143</Item>
        <Measure id="fitness">
          <Avg>0.906987150643</Avg>
          <Std>0.14397630393</Std>
          <Max>0.988380948452</Max>
          <Min>0.208239518741</Min>
        </Measure>
        <Measure id="treedepth">
          <Avg>16.8659992218</Avg>
          <Std>0.949656605721</Std>
          <Max>17</Max>
          <Min>2</Min>
        </Measure>
        <Measure id="treesize">
          <Avg>59.9099998474</Avg>
          <Std>7.39535522461</Std>
          <Max>87</Max>
          <Min>2</Min>
        </Measure>
      </Stats>
    </Log>
    <Log>Writing milestone file 'beagle.obm.gz'</Log>
    <Log>Current date and time: 22:52:25 15 Dec 2026</Log>
    <Log>End of (unsuccessful) evolution</Log>
  </Logger>
</Beagle>
```

No individual reached the fitness 1, so the run stops after 50 generations,
"unsuccessful". The best fitness is 0.9884, a root mean square error of about
0.012 on the 20 points. Between the two generations the trees grew from an
average of 6 nodes to 60.

The best individual is at the end of the log file, `beagle.log` (the tree is
cut here):

```
    <Log>Logging hall-of-fame of the vivarium</Log>
    <Log>
      <HallOfFame type="HallOfFame" size="1">
        <Member generation="50" deme="0">
          <Individual type="GP-Individual">
            <Fitness type="FitnessSimple" valid="yes">0.988380948452</Fitness>
            <Genotype type="GP-Tree" size="61" depth="17" primitSetId="0" nbArgs="0"><MUL><X/><ADD><MUL><MUL><ADD><SIN><X/></SIN><COS> ...
```

A tree is written in prefix form, one XML element per node, named after its
primitive: `<MUL><X/><ADD>...</ADD></MUL>` is X times (...). An ephemeral
constant carries its value as an attribute, as in `<E value="0.570331"/>`. The
tree has 61 nodes and a depth of 17. Such a solution fits the points but is
much larger than the target polynomial: GP trees tend to grow without bound
when nothing limits them (*bloat*). The maximum depth is the parameter
`gp.tree.maxdepth` (17 by default).

## Experimenting with the example

**Parameters.** `./symbreg -OBusage` lists the parameters, and `-OBhelp`
describes them. For example, a smaller maximum depth and more generations:

```
./symbreg -OBconf=symbreg-generational.conf -OBgp.tree.maxdepth=8,ec.term.maxgen=100,ec.rand.seed=1
```

With the seed 1, the best fitness after 100 generations is 0.983 and the
largest tree of the last generation has 42 nodes, against 0.988 and 87 nodes
for the first run.

**Other algorithms.** Replace `symbreg-generational.conf` by one of the other
configuration files; with `symbreg-steadystate.conf` and the seed 1, the best
fitness after 50 generations is 0.918.

**Your own data.** `init` samples the polynomial only when the data set is
empty. The data set is a component of the system, so a configuration file can
give the points in its `System` element, as the milestone writes them. A file
`data.conf`:

```xml
<?xml version="1.0"?>
<Beagle>
  <System>
    <DataSetRegression size="3">
      <Data target="0">0</Data>
      <Data target="4">1</Data>
      <Data target="0">-1</Data>
    </DataSetRegression>
  </System>
</Beagle>
```

Each `Data` element is one point: the attribute `target` is the value to
reach, f(x), and the content is x. Loaded after the algorithm:

```
./symbreg -OBconf=symbreg-generational.conf -OBconf=data.conf
```

the evaluation uses these three points instead of the 20 random ones, and the
milestone of the run holds them in its `DataSetRegression` element. The log
notes that `data.conf` has no
`Evolver` and no `Register` element ("File 'data.conf' has no Evolver
element", "... has no Register element"); the rest of the configuration comes from the
first file.

**Other primitives.** In `main`, insert other primitives of the library in the
set (for example `GP::TokenT<Double>("Pi", Double(M_PI))`) or primitives of
your own, rebuild and run.

## Evaluating many cases at once

The evaluation above runs each tree 20 times, once per sample. The program
`symbreg-batch`, built from the same directory, runs it once on all the
samples (see [Batch evaluation](../modules/gp.md#batch-evaluation)): each
value is a `GP::BatchDouble`, 32 numbers, one per sample, and each primitive
computes all of them. It takes the same configuration files:

```
cd build/bin/symbreg-batch
./symbreg-batch -OBconf=symbreg-generational.conf -OBec.rand.seed=1
```

Three things change in the source.

**The primitives.** `SymbRegBatchMain.cpp` builds the same set with the batch
types, in the same order and under the same names, and first puts the batch
primitives under the predefined names of the super set, for the ADF and module
configurations:

```cpp
GP::PrimitiveSuperSet::Handle lSuperSet = new GP::PrimitiveSuperSet;
GP::addBatchPrimitives<GP::BatchDouble>(*lSuperSet);
GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
lSet->insert(new GP::AddT<GP::BatchDouble>);
...
lSet->insert(new GP::DivideT<GP::BatchDouble>);
lSet->insert(new GP::SinT<GP::BatchDouble>);
...
lSet->insert(new GP::TokenT<GP::BatchDouble>("X"));
lSet->insert(new GP::EphemeralBatchT<GP::BatchDouble>);
lSuperSet->insert(lSet);
lSystem->addPackage(new GP::PackageBase(lSuperSet));
```

**The data.** `SymbRegBatchEvalOp::init()` cuts the samples into chunks of 32
cases with `GP::BatchDataT`: a column `X` for the inputs, and a column without
a name for the targets. The 20 samples fill one chunk; its last 12 lanes are
padding, which the sum skips.

**The evaluation.** `evaluate()` runs the tree once per chunk and sums the
squared errors of the valid lanes:

```cpp
double lSquareError = 0.;
runChunks(inIndividual, ioContext, mData,
          [&](const GP::BatchDouble& inResult, unsigned int inChunk, unsigned int inCount) {
            lSquareError += GP::sumSquaredErrors(inResult, mData.getChunk(mTargets, inChunk), inCount);
          });
```

A primitive of your own must be written for the batch type: it casts the
datum to `GP::BatchDouble`, evaluates its children and computes every lane. A
conditional evaluates both branches and chooses lane by lane, since different
samples take different branches. The fitness of a batch run equals that of
`symbreg` up to the last bits of the sum (the compiler may add the squares in
a different way), so after many generations the two runs can drift apart.

## Next

- [User guide](../user-guide.md): parameters, configuration files, custom
  algorithms and operators.
- [Architecture](../architecture.md): the classes behind the system, the
  population and the operators.
- The other GP examples in `src/Beagle-Examples/`: `parity` and `multiplexer`
  (Boolean functions), `ant` (the artificial ant, a program with side
  effects), `spambase` (strongly typed GP for classification),
  `coev_symbreg` (co-evolution of expressions and training sets).
