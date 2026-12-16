---
title: Naming convention
nav_order: 12
---

# C++ naming convention

Open BEAGLE follows a simple naming convention, stated by the rules below.
Code contributed to the framework should follow it. The examples come from the
4.0 sources.

## Rule 1: words with capitals

An identifier is made of concatenated words, each starting with a capital
letter:

```
MyIdentifier
```

## Rule 2: namespaces, classes, structs and typedefs

Namespace, class, struct and typedef identifiers follow rule 1:

```
namespace   MyNamespace;
class       MyClass;
struct      MyStruct;
typedef int MyInt;
```

In Open BEAGLE: `namespace BitStr`, `class Register`,
`struct Register::Description`, `typedef WrapperT< double > Double`.

## Rule 3: templates end with T

Template identifiers follow rule 1 and end with a capital `T`:

```
template <class T> class MyTemplateT;
```

In Open BEAGLE: `WrapperT`, `PerThreadT`, `GP::TokenT`; the function
templates `castHandleT` and `castObjectT` follow the same rule.

## Rule 4: enumerations

Enumeration types follow rule 1; their values start with a small `e`:

```
enum MyEnum {eValue1, eValue2};
```

In Open BEAGLE: `enum ArgumentKind {eTerminal=0, eBranch=(UINT_MAX-1), eAny=UINT_MAX};`
in `GP::Primitive`, and the log levels `Logger::eBasic`, `Logger::eStats`, and
so on.

## Rule 5: methods

Method identifiers are an exception to rule 1: the first word is all in small
letters. It is usually a verb.

```
void MyClass::setValue(...);
```

In Open BEAGLE: `Register::setEntryDefaultValue`, `Evolver::initialize`,
`HallOfFame::sort`.

## Rule 6: variables

Variable identifiers (class members, parameters, local variables) start with a
prefix in small letters that tells what the variable is:

- A member of a class, struct or template starts with `m`:

  ```
  class MyClass {
    int mAttribute;
  };
  ```

- A static member starts with `sm`:

  ```
  class MyClass {
    static int smStaticAttribute;
  };
  ```

- A parameter of a function starts with `in` (input), `out` (output) or `io`
  (both):

  ```
  void simpleMethod(int inParam1, double& ioParam2, char* outParam3);
  ```

- A local variable starts with `l`:

  ```
  void MyClass::simpleMethod2(...) {
    ...
    int lLocalVariable;
    ...
  }
  ```

- A constant (declared `const`) starts with `c`, and a constant member with
  `cm`.

In Open BEAGLE: `Register::mParameters`, `HallOfFame::Entry::mGeneration`, the
parameters `inTag` and `ioSystem`, the local variable `lRegister` (see the
[API example](api-example.md)).

## Rule 7: macros end with M

Macro identifiers follow rule 1 and end with a capital `M`. A macro that belongs
to a namespace starts with the namespace identifier and an underscore:

```
namespace MyNamespace {
#define MyNamespace_MyMacroM(X) (...)
}
```

In Open BEAGLE: `Beagle_StackTraceBeginM`, `Beagle_LogBasicM`,
`Beagle_AssertM`.

## Exceptions in the current code

- The configuration macros, set by CMake in `Beagle/config.hpp` (for example
  `BEAGLE_NDEBUG`, `BEAGLE_USE_OMP_R`, `BEAGLE_HAVE_LIBZ`), are in capitals, and
  the include guards are named after the file (`Beagle_Core_Randomizer_hpp`).
- The constant static member of `Island::CommunicationsMPI` is named
  `cGoodbye`, with the prefix `c` and not `cm`.
