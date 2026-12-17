---
title: Doxygen style
nav_exclude: true
---

# Doxygen comment style

This page fixes how the C++ sources of Open BEAGLE are documented, so that the
reference manual (`beagle_doc`, built from `Doxyfile.in`) reads the same from one
class to the next. It applies to the built libraries and to the examples.

## Where comments go

- **Class documentation** goes in the header, in the block just before the class.
- **Method documentation** goes at the definition: in the `.cpp` for out-of-line
  methods, in the header for inline and template methods. A method is documented
  once; the declaration in the class body carries no comment.
- **Data members** get a `//!<` comment on the same line, or a `//!` line before
  them when the comment does not fit.
- **Each file** starts with a `\file` block: `\file`, `\brief`, the authors, and,
  for a header, one sentence on what the file declares.

## Language

- English, present tense, third person: "Selects an individual", not "Select" or
  "This method will select".
- Plain and exact. Say what the code does, including its limits, and nothing it
  does not do. No marketing words ("powerful", "efficient", "elegant").
- Name things as the code does. Register keys appear in backticks with their
  full name (`ec.sel.tournsize`). Classes are written with their namespace the
  first time (`Beagle::EC::SelectionOp`), so that Doxygen links them.
- A sentence that the code would contradict is a defect. If a comment and the
  code disagree, find out which one is wrong. Do not quietly make the comment
  match the code.

## Depth

Write more where the reader needs it, not everywhere. A getter needs one line.
A class whose behaviour depends on a data layout, an algorithm or a protocol
needs that layout, algorithm or protocol explained in full, conceptually first,
then how the code does it:

- **Data layouts:** how the data is stored and why, with a small worked example
  (a table or a `\verbatim` diagram) and the invariants that code changing it
  must keep. Example: the prefix-order vector of `GP::Tree`, with its subtree
  sizes and how children, parents and subtrees are found.
- **Algorithms:** the steps in order, the quantities computed (with formulas,
  `\f$ ... \f$`), the edge cases, and the reference followed. Name the
  departures from the reference.
- **Protocols and life cycles:** which method is called when, by whom, and what
  each step may assume about the previous ones (registerParams, init,
  operate; read before or after the register; restarts).
- **Interactions:** what the class expects from the classes it works with, and
  what they can rely on from it.

Do not repeat in each method what the class block explains: refer to it ("see
the class description"). Do not pad: a sentence that does not tell the reader
something about the code is removed.

## Class block

Use this order. The four sections in the middle are added when they apply:
leave a section out rather than write "none".

```cpp
/*!
 *  \class SelectTournamentOp Beagle/EC/SelectTournamentOp.hpp "Beagle/EC/SelectTournamentOp.hpp"
 *  \brief One line: what the class is.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  One or more paragraphs: its role in the framework, when to use it, how it
 *  relates to its base class and to the classes it works with.
 *
 *  \par Algorithm
 *  The steps it performs, the edge cases (empty pool, size 1, ties, bounds),
 *  and the reference it follows, with any departure from that reference.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.sel.tournsize` | UInt | 2 | Participants per tournament; must be > 0. |
 *  Parameters registered by a base class are listed in that class and named
 *  here in one sentence ("Also uses `ec.repro.prob`, see SelectionOp").
 *
 *  \par XML
 *  The element the class reads and writes, with its attributes and an example:
 *  \code{.xml}
 *  <SelectTournamentOp repropb="ec.repro.prob"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  When registerParams(), init() and operate() run, what is shared between
 *  threads, and what changes under BEAGLE_OMP_MODE=STATIC or DYNAMIC.
 *
 *  \sa Related classes.
 */
```

- **Register parameters:** the table is filled from the `registerParams` code
  (key, wrapper type, default object), never copied from an older comment. When
  the key name is a constructor argument, the table gives the default name and
  says so.
- **Algorithm:** cite the reference by author and year ("Miller and Goldberg,
  1995"). Where a departure from it was decided (rulings in the ChangeLog), state
  the departure.
- **XML:** show the element as it appears in a configuration file or milestone.
  Say which attributes are optional and what their defaults are.

## Method block

```cpp
/*!
 *  \brief One line, starting with a verb: "Selects one individual by tournament."
 *  \param ioPool Pool the individual is drawn from; it is not modified.
 *  \param ioContext Evolutionary context; its randomizer is used.
 *  \return Index of the selected individual in \p ioPool.
 *  \throw Beagle::ValidationException If `ec.sel.tournsize` is 0.
 *
 *  Paragraphs when the behaviour is not obvious from the brief: what is drawn,
 *  modified, logged; preconditions and postconditions (\pre, \post when they
 *  are checked or relied on).
 */
```

- Every parameter has a `\param`. The `in`, `io` and `out` prefixes in parameter
  names mean read-only, read and modified, and written. The description says
  what the method does with the argument, not only what it is.
- `\return` describes the value, including special values (NULL handle, 0, an
  empty string).
- `\throw` lists the exceptions the method itself throws, by class, with the
  condition. Exceptions that merely pass through from called code are not listed,
  unless they are part of the method's contract.
- Overrides of a virtual method (`registerParams`, `operate`, `read`, `write`,
  `init`) say what this class adds; the general contract is in the base class.
- Use `\p name` to refer to a parameter in the text, and `\c` or backticks for
  code.

## Groups and pages

- Each class carries its library group (`\ingroup EC`) and, where one exists, a
  topic group (`\ingroup Op`, `\ingroup Pop`, `\ingroup Except`).
- The `\defgroup` blocks describe their topic in full paragraphs: they are the
  entry pages of the manual.

## Checks

- The documentation build produces no warning (`WARN_IF_UNDOCUMENTED`,
  `WARN_NO_PARAMDOC`, `WARN_AS_ERROR` in the docs workflow).
- A change to comments changes nothing else: with comments removed, the sources
  are identical (`scripts/strip-comments-compare.py`, used in review).
