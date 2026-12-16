---
title: EMO
parent: Modules
nav_order: 7
---

# Multi-objective optimization (EMO)

The EMO module adds evolutionary multi-objective optimization to any
representation: a multi-objective fitness, the selection methods NSGA-II and
NPGA 2, statistics for several objectives and the computation of the Pareto
front. Target `Beagle::EMO`, header `Beagle/EMO.hpp`, namespace `Beagle::EMO`.
Unlike the other modules, EMO registers its classes under their bare names
(`NSGA2Op`, not `EMO-NSGA2Op`).

## Package

`EMO::PackageMultiObj` depends on the EC package and sets these concepts:

| Concept | Type |
|---|---|
| `Algorithm` | `AlgoNSGA2` |
| `Fitness` | `FitnessMultiObj` |
| `HallOfFame` | `ParetoFrontHOF` |
| `SelectionOp` | `NPGA2Op` |
| `StatsCalculateOp` | `StatsCalcFitnessMultiObjOp` |

Add it after the package of the representation, which sets the genotype and
the variation operators. The `knapsack` example does:

```cpp
		const unsigned int lNumberOfBits = 24;
		lSystem->addPackage(new BitStr::Package(lNumberOfBits));
		lSystem->addPackage(new EMO::PackageMultiObj);
```

## Fitness

`EMO::FitnessMultiObj` is a `Fitness` and a `std::vector<double>`, one value
per objective, all maximized: its `isDominated` method is the Pareto
dominance test for maximization. `EMO::FitnessMultiObjMin` minimizes all the
objectives. For a mix of maximized and minimized objectives, derive a class
from `FitnessMultiObj` and redefine `isDominated` (or turn the minimized
objectives into maximized ones, as `knapsack` does with the weight). The
evaluation operator returns the fitness:

```cpp
	EMO::FitnessMultiObj::Handle lFitness = new EMO::FitnessMultiObj(2);
	(*lFitness)[0] = lValue;
	(*lFitness)[1] = (mSumWeight - lWeight);
	return lFitness;
```

`FitnessMultiObj` orders fitnesses lexicographically, first objective first,
for the hall of fame and the statistics.

## Operators

| Factory name | Operation |
|---|---|
| `NSGA2Op` | NSGA-II (Deb, Pratap, Agarwal and Meyarivan, 2002). As a replacement strategy with a breeder tree, it breeds `ec.mulambda.ratio` times the population size of children, merges them with the parents and keeps the best by non-dominated sorting, then crowding distance in the last front. Without a breeder tree, it reduces the deme to its population size (`ec.pop.size`) in the same way, after operators that enlarged it (`OversizeOp`). |
| `NPGA2Op` | NPGA 2 (Erickson, Mayer and Horn, 2001), a selection operator used in place of a single-objective one: Pareto domination tournaments of `ec.npga2.tournsize` individuals, with niching of radius `ec.npga2.nicheradius` |
| `StatsCalcFitnessMultiObjOp` | Statistics of each objective |
| `ParetoFrontCalculateOp` | Replaces the halls of fame of the demes and of the vivarium by the Pareto front of the population; place it after the termination operators and before `MilestoneWriteOp`, so that the front is in the last milestone |
| `ParetoFrontHOF` | Hall of fame that holds a Pareto front (the `HallOfFame` concept of the package) |
| `AlgoNSGA2` | The algorithm of the package |

Without a configuration file, `AlgoNSGA2` builds this evolver (from `-OBdump`
of the `knapsack` example; crossover and mutation come from the concepts of
the BitStr package):

```xml
  <Evolver>
    <BootStrapSet>
      <BitStr-InitUniformOp repropb="ec.repro.prob" />
      <KnapsackEvalOp />
      <StatsCalcFitnessMultiObjOp />
      <TermMaxGenOp />
      <MilestoneWriteOp />
    </BootStrapSet>
    <MainLoopSet>
      <NSGA2Op ratio_name="ec.mulambda.ratio">
        <KnapsackEvalOp>
          <BitStr-CrossoverUniformOp matingpb="bitstr.cxunif.prob" distrpb="bitstr.cxunif.distribprob">
            <SelectRandomOp repropb="ec.repro.prob" />
            <SelectRandomOp repropb="ec.repro.prob" />
          </BitStr-CrossoverUniformOp>
        </KnapsackEvalOp>
        <KnapsackEvalOp>
          <BitStr-MutationFlipBitOp mutationpb="bitstr.mutflip.indpb" mutbitpb="bitstr.mutflip.bitpb">
            <SelectRandomOp repropb="ec.repro.prob" />
          </BitStr-MutationFlipBitOp>
        </KnapsackEvalOp>
      </NSGA2Op>
      <MigrationRingOp select="SelectRandomOp" />
      <StatsCalcFitnessMultiObjOp />
      <TermMaxGenOp />
      <MilestoneWriteOp />
    </MainLoopSet>
  </Evolver>
```

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `ec.mulambda.ratio` | Float | 1 | (Lambda / Mu) ratio | `NSGA2Op` |
| `ec.npga2.nicheradius` | Float | 1 | NPGA2 niche radius | `NPGA2Op` |
| `ec.npga2.tournsize` | UInt | 2 | NPGA2 tournaments size | `NPGA2Op` |


`ec.mulambda.ratio` is also the parameter of the `MuCommaLambdaOp` and
`MuPlusLambdaOp` replacement strategies of the EC package.

## Example

`knapsack` is a 0/1 knapsack problem on 24-bit strings with two objectives,
the value of the objects (maximized) and the weight (minimized). Its
configurations: `knapsack-nsga2.conf` (NSGA-II with a breeder tree; the
`beagle.conf` read at start-up is the same file), `knapsack-nsga2-non-breeder.conf` (NSGA-II
after an `OversizeOp`), `knapsack-npga2.conf` (NPGA 2). The NSGA-II one:

```xml
  <Evolver>
    <BootStrapSet>
      <BitStr-InitUniformOp/>
      <KnapsackEvalOp/>
      <StatsCalcFitnessMultiObjOp/>
      <TermMaxGenOp/>
      <MilestoneWriteOp/>
    </BootStrapSet>
    <MainLoopSet>
      <NSGA2Op>
        <KnapsackEvalOp>
          <BitStr-CrossoverOnePointOp>
            <SelectRandomOp/>
            <SelectRandomOp/>
          </BitStr-CrossoverOnePointOp>
        </KnapsackEvalOp>
        <KnapsackEvalOp>
          <BitStr-MutationFlipBitOp>
            <SelectRandomOp/>
          </BitStr-MutationFlipBitOp>
        </KnapsackEvalOp>
      </NSGA2Op>
      <StatsCalcFitnessMultiObjOp/>
      <TermMaxGenOp/>
      <MilestoneWriteOp/>
    </MainLoopSet>
  </Evolver>
  <System>
    <Register>
      <Entry key="bitstr.cx1p.prob">0.6</Entry>
      <Entry key="bitstr.mutflip.indpb">0.4</Entry>
      <Entry key="bitstr.mutflip.bitpb">0.025</Entry>
      <Entry key="ec.hof.vivasize">1</Entry>
      <Entry key="ec.hof.demesize">0</Entry>
    </Register>
  </System>
```

```
cd build/bin/knapsack
./knapsack -OBconf=knapsack-npga2.conf -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::EMO`](../refman/namespace_beagle_1_1_e_m_o.html).
