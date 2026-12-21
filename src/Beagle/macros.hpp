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
 *  \file   Beagle/macros.hpp
 *  \brief  General macros and inline utility functions of the Core library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares the min, max and square macros, and the inline functions of the
 *  \ref Utils group: NaN and infinity tests, NaN-aware minimum and maximum,
 *  conversions between numbers and strings, ordinals and text wrapping.
 */

/*!
 *  \defgroup Utils Utilities
 *  \ingroup Core
 *  \brief Small inline functions of the Core library: numeric tests, conversions
 *    between numbers and strings, and text formatting.
 *
 *  The functions of this group are templates or inline functions declared in
 *  `Beagle/macros.hpp`, in namespace Beagle. They are used throughout the
 *  framework to write values into logs, milestones and messages and to read them
 *  back:
 *  - isNaN(), isInfinity() and isFinite() test floating-point values; maxOf() and
 *    minOf() ignore a NaN operand (the other one is returned);
 *  - int2str(), uint2str() and dbl2str() write numbers; str2int(), str2uint() and
 *    str2dbl() read them. The readers are lenient: they read the longest valid
 *    prefix and return 0 when there is none, without reporting an error. Code that
 *    must reject malformed values reads them through a wrapper (Beagle::WrapperT
 *    reads strictly). dbl2str() and str2dbl() write and read NaN and infinities as
 *    `nan`, `inf` and `-inf`;
 *  - uint2ordinal() writes "1st", "22nd", "113th" for log messages; wrapString()
 *    wraps exception messages and the descriptions shown by `-OBhelp`.
 *
 *  The macros Beagle_MinM(), Beagle_MaxM() and Beagle_Pow2M() are kept for older
 *  code; they evaluate their arguments more than once.
 */

#ifndef Beagle_macros_hpp
#define Beagle_macros_hpp

#include "Beagle/config.hpp"

#include <cstdlib>
#include <charconv>
#include <cstdio>
#include <system_error>
#include <cmath>

#include <string>
#include <vector>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef BEAGLE_HAVE_NUMERIC_LIMITS
#include <limits>
#endif // BEAGLE_HAVE_NUMERIC_LIMITS


/*!
 *  \def    Beagle_MinM(X1,X2)
 *  \brief  Expands to the smaller of two values; each argument may be evaluated twice.
 *  \param  X1 First value to compare.
 *  \param  X2 Second value to compare.
 *  \return \p X2 if \p X1 < \p X2 is false (equal values, or a NaN), else \p X1.
 *  \deprecated Use the inline function Beagle::minOf instead.
 */
#define Beagle_MinM(X1, X2) (((X1) < (X2)) ? (X1) : (X2))


/*!
 *  \def    Beagle_MaxM(X1,X2)
 *  \brief  Expands to the larger of two values; each argument may be evaluated twice.
 *  \param  X1 First value to compare.
 *  \param  X2 Second value to compare.
 *  \return \p X2 if \p X1 > \p X2 is false (equal values, or a NaN), else \p X1.
 *  \deprecated Use the inline function Beagle::maxOf instead.
 */
#define Beagle_MaxM(X1, X2) (((X1) > (X2)) ? (X1) : (X2))

/*!
 *  \def    Beagle_Pow2M(X)
 *  \brief  Expands to the square of a value; the argument is evaluated twice.
 *  \param  X Value to square.
 *  \return \p X * \p X.
 *  \deprecated Use the inline function Beagle::pow2Of instead.
 */
#define Beagle_Pow2M(X) ((X) * (X))


namespace Beagle
{


/*!
 *  \brief Tests whether a floating-point value is NaN.
 *  \param inValue Value tested.
 *  \return True if \p inValue is NaN, that is if it does not compare equal to itself.
 *  \ingroup Utils
 */
template <class T>
inline bool isNaN(const T& inValue)
{
	return ((inValue == inValue) == false);
}


/*!
 *  \brief Tests whether a floating-point value is plus or minus infinity.
 *  \param inValue Value tested.
 *  \return True if \p inValue equals \f$+\infty\f$ or \f$-\infty\f$, false otherwise
 *    (NaN included).
 *  \ingroup Utils
 */
template <class T>
inline bool isInfinity(const T& inValue)
{
#ifdef BEAGLE_HAVE_NUMERIC_LIMITS
	if(std::numeric_limits<T>::has_infinity) {
		return ((inValue == std::numeric_limits<T>::infinity()) ||
		        (inValue == -std::numeric_limits<T>::infinity()));
	}
#endif // BEAGLE_HAVE_NUMERIC_LIMITS
	T lZero(0.0);
	T lInfinity(1.0 / lZero);
	return ((inValue == lInfinity) || (inValue == -lInfinity));
}


/*!
 *  \brief Tests whether a floating-point value is finite, that is neither NaN nor infinite.
 *  \param inValue Value tested.
 *  \return True if \p inValue is finite.
 *  \ingroup Utils
 */
template <class T>
inline bool isFinite(const T& inValue)
{
	return ((isNaN<T>(inValue) == false) && (isInfinity(inValue) == false));
}


/*!
 *  \brief Returns the larger of two values, ignoring a NaN.
 *  \param inValue1 First value.
 *  \param inValue2 Second value.
 *  \return The larger value. If one value is NaN, the other one is returned
 *    (\p inValue2 if both are); if the values are equal, \p inValue2.
 *  \ingroup Utils
 */
template <class T>
inline T maxOf(const T& inValue1, const T& inValue2)
{
	if(isNaN(inValue1))
		return inValue2;
	else if(isNaN(inValue2))
		return inValue1;
	return ((inValue2 < inValue1) ? inValue1 : inValue2);
}


/*!
 *  \brief Returns the smaller of two values, ignoring a NaN.
 *  \param inValue1 First value.
 *  \param inValue2 Second value.
 *  \return The smaller value. If one value is NaN, the other one is returned
 *    (\p inValue2 if both are); if the values are equal, \p inValue2.
 *  \ingroup Utils
 */
template <class T>
inline T minOf(const T& inValue1, const T& inValue2)
{
	if(isNaN(inValue1))
		return inValue2;
	else if(isNaN(inValue2))
		return inValue1;
	return ((inValue1 < inValue2) ? inValue1 : inValue2);
}


/*!
 *  \brief Returns the square of a value.
 *  \param inValue Value to square.
 *  \return \f$x^2\f$, computed as \p inValue * \p inValue.
 *  \ingroup Utils
 */
template <class T>
inline T pow2Of(const T& inValue)
{
	return (inValue * inValue);
}


/*!
 *  \brief Returns the absolute value of a number.
 *  \param inValue Value.
 *  \return -\p inValue if \p inValue < 0, else \p inValue. Specializations for
 *    double, float, long and int call the C library functions.
 *  \ingroup Utils
 */
template <class T>
inline T absolute(const T& inValue)
{
	return (inValue < 0) ? -inValue : inValue;
}


/*!
 *  \brief Returns the absolute value of a double, with std::fabs.
 *  \param inValue Value.
 *  \return Absolute value of \p inValue.
 *  \ingroup Utils
 */
template <>
inline double absolute(const double& inValue)
{
	return std::fabs(inValue);
}


/*!
 *  \brief Returns the absolute value of a float, with std::fabs.
 *  \param inValue Value.
 *  \return Absolute value of \p inValue.
 *  \ingroup Utils
 */
template <>
inline float absolute(const float& inValue)
{
	return std::fabs(inValue);
}


/*!
 *  \brief Returns the absolute value of a long, with std::labs.
 *  \param inValue Value.
 *  \return Absolute value of \p inValue.
 *  \ingroup Utils
 */
template <>
inline long absolute(const long& inValue)
{
	return std::labs(inValue);
}


/*!
 *  \brief Returns the absolute value of an int, with std::abs.
 *  \param inValue Value.
 *  \return Absolute value of \p inValue.
 *  \ingroup Utils
 */
template <>
inline int absolute(const int& inValue)
{
	return std::abs(inValue);
}


/*!
 *  \brief Rounds a double to the nearest integer, half-way cases away from 0.
 *  \param inValue Value to round.
 *  \return \f$\lfloor x + 0.5 \rfloor\f$ for \f$x \ge 0\f$, \f$\lceil x - 0.5 \rceil\f$
 *    for \f$x < 0\f$ (2.5 gives 3, -2.5 gives -3), as a double.
 *  \ingroup Utils
 */
inline double round(double inValue)
{
	return (inValue < 0.0) ? std::ceil(inValue - 0.5) : std::floor(inValue + 0.5);
}


/*!
 *  \brief  Writes an integer in decimal.
 *  \param  inInteger Integer to write.
 *  \return Decimal text of \p inInteger, with a leading '-' if negative.
 *  \ingroup Utils
 *
 *  Written with std::to_chars since 4.1.0 (before, with a std::ostringstream):
 *  the same text, without the stream, and independent of the locale (a global
 *  C++ locale with digit grouping no longer inserts separators).
 */
inline std::string int2str(long inInteger)
{
	char                       lBuffer[32];
	const std::to_chars_result lResult = std::to_chars(lBuffer, lBuffer + sizeof(lBuffer), inInteger);
	return std::string(lBuffer, lResult.ptr);
}


/*!
 *  \brief  Reads an integer from a string, leniently.
 *  \param  inString Text to read; leading blanks are skipped.
 *  \return The integer read with std::istream (the longest valid prefix, so "12abc"
 *    gives 12). An empty or non-numeric string gives 0, an out-of-range value the
 *    nearest bound of long; no error is reported.
 *  \ingroup Utils
 */
inline long str2int(const std::string& inString)
{
	std::istringstream lStringIS(inString);
	long               lInteger = 0;
	lStringIS >> lInteger;
	return lInteger;
}


/*!
 *  \brief  Writes an unsigned integer in decimal.
 *  \param  inInteger Integer to write.
 *  \return Decimal text of \p inInteger.
 *  \ingroup Utils
 *
 *  Written with std::to_chars since 4.1.0, as int2str().
 */
inline std::string uint2str(unsigned long inInteger)
{
	char                       lBuffer[32];
	const std::to_chars_result lResult = std::to_chars(lBuffer, lBuffer + sizeof(lBuffer), inInteger);
	return std::string(lBuffer, lResult.ptr);
}


/*!
 *  \brief  Reads an unsigned integer from a string, leniently.
 *  \param  inString Text to read; leading blanks are skipped.
 *  \return The value read with std::istream (the longest valid prefix). An empty or
 *    non-numeric string gives 0; no error is reported. A leading '-' is accepted by
 *    the stream and wraps the value ("-1" gives the largest unsigned long).
 *  \ingroup Utils
 */
inline unsigned long str2uint(const std::string& inString)
{
	std::istringstream lStringIS(inString);
	unsigned long      lInteger = 0;
	lStringIS >> lInteger;
	return lInteger;
}


/*!
 *  \brief  Writes a double as text.
 *  \param  inDouble Value to write.
 *  \param  inPrecision Number of significant digits (std::ostream precision in the
 *    default floating-point format, as printf's `%g`).
 *  \return Text of \p inDouble; NaN is written `nan` and infinities `inf` and `-inf`,
 *    which str2dbl() reads back.
 *  \ingroup Utils
 *
 *  The default of 12 digits is meant for messages and descriptions. A value that is
 *  read back (milestones, fitness, data sets) must be written with
 *  std::numeric_limits<double>::max_digits10 (17) digits, the fewest that give back
 *  the same double.
 *
 *  Since 4.1.0 the text is made with `snprintf("%.*g")`, the route std::ostream
 *  takes in both standard libraries, so it is the text of 4.0.0 (written with a
 *  std::ostringstream) when the global C++ locale is the classic one, the
 *  default. When the C library's locale writes another decimal point, or the
 *  text does not fit in 512 characters, the std::ostringstream of 4.0.0 is used.
 *  Under a global C++ locale with digit grouping, a value without a fractional
 *  part is therefore written without grouping (`5050`, where 4.0.0 wrote
 *  `5.050` with de_DE).
 */
inline std::string dbl2str(double inDouble, unsigned int inPrecision = 12)
{
	if(isNaN(inDouble)) return std::string("nan");
	if(isInfinity(inDouble)) return std::string((inDouble < 0.) ? "-inf" : "inf");
	// The C library's %.*g, which libc++ and libstdc++ both use for std::ostream in
	// the default floating-point format: the same text, without the stream.
	// (std::to_chars is not used: on macOS, printf keeps a trailing zero on exact
	// ties, "5.0e+03" for 5050 at precision 2, where std::to_chars writes "5e+03".)
	char      lBuffer[512];
	const int lSize = std::snprintf(lBuffer, sizeof(lBuffer), "%.*g", int(inPrecision), inDouble);
	bool      lPlain = (lSize > 0) && (lSize < int(sizeof(lBuffer)));
	// A C locale (setlocale) whose decimal point is not '.' gives another text:
	// the stream, which follows the global C++ locale as before 4.1.0, writes it.
	for(int i = 0; lPlain && (i < lSize); ++i) {
		const char lChar = lBuffer[i];
		lPlain = ((lChar >= '0') && (lChar <= '9')) || (lChar == '.') || (lChar == '-') || (lChar == '+') || (lChar == 'e');
	}
	if(lPlain) return std::string(lBuffer, std::string::size_type(lSize));
	std::ostringstream lStringOS;
	lStringOS.precision(inPrecision);
	lStringOS << inDouble;
	return lStringOS.str();
}


/*!
 *  \brief  Reads a double from a string, leniently.
 *  \param  inString Text to read. The exact strings `nan`, `inf` and `-inf` give NaN
 *    and the infinities; anything else is read with std::istream.
 *  \return The value read (the longest valid prefix). An empty or non-numeric string
 *    gives 0; no error is reported.
 *  \ingroup Utils
 */
inline double str2dbl(const std::string& inString)
{
	if(inString == "nan") {
		double lZero(0.);
		return (lZero / lZero);
	} else if(inString == "inf") {
#ifdef BEAGLE_HAVE_NUMERIC_LIMITS
		if(std::numeric_limits<double>::has_infinity) {
			return std::numeric_limits<double>::infinity();
		}
#endif // BEAGLE_HAVE_NUMERIC_LIMITS
		double lZero(0.);
		return (1. / lZero);
	} else if(inString == "-inf") {
#ifdef BEAGLE_HAVE_NUMERIC_LIMITS
		if(std::numeric_limits<double>::has_infinity) {
			return -std::numeric_limits<double>::infinity();
		}
#endif // BEAGLE_HAVE_NUMERIC_LIMITS
		double lZero(0.);
		return (-1. / lZero);
	}
	std::istringstream lStringIS(inString);
	double             lDouble = 0.0;
	lStringIS >> lDouble;
	return lDouble;
}


/*!
 *  \brief Writes an unsigned integer as an English ordinal: 1st, 22nd, 113th.
 *  \param inNumber Integer to write.
 *  \return Ordinal text. The suffix is "th" for numbers ending in 11, 12 or 13, else
 *    "st", "nd" or "rd" for a last digit of 1, 2 or 3, else "th". Numbers of five
 *    digits or more get a comma every three digits ("12,345th"); 1000 to 9999 do
 *    not.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *  \ingroup Utils
 */
inline std::string uint2ordinal(unsigned int inNumber)
{
	// Write number to string
	std::ostringstream outStream;
	outStream << inNumber;
	std::string lString = outStream.str();
	// Insert commas for easier reading
	if(inNumber > 9999) {
		unsigned int lCount = 0;
		for(unsigned int i = lString.length(); i > 1; --i) {
			++lCount;
			if(lCount == 3) {
				lString.insert(i - 1, ",");
				lCount = 0;
			}
		}
	}
	// Choose appropriate suffix
	std::string lSuffix = "th";
	switch(inNumber % 10) {
		case 1: {
			lSuffix = "st";
			break;
		}
		case 2: {
			lSuffix = "nd";
			break;
		}
		case 3: {
			lSuffix = "rd";
			break;
		}
	}
	switch(inNumber % 100) {
		case 11:
		case 12:
		case 13: {
			lSuffix = "th";
			break;
		}
	}
	lString.append(lSuffix);
	return lString;
}


/*!
 *  \brief Wraps a text in place to lines of at most a given width.
 *  \param ioString Text to wrap; modified in place.
 *  \param inLineWidth Maximum number of characters per line; 0 leaves the text
 *    unchanged.
 *  \ingroup Utils
 *
 *  The text is scanned once, line by line:
 *  - at the start of each line (the first one, and each line that follows a
 *    newline, inserted or already in the text), the blanks (spaces and tabs) are
 *    removed. After a line break inserted by the wrapping, one newline that comes
 *    next is removed too, so that a break made just before the end of a line of
 *    the text does not leave an empty line; an empty line of the text is kept;
 *  - when a line reaches \p inLineWidth characters, the last blank seen in it is
 *    replaced by a newline; if the line has no blank, a newline is inserted at the
 *    width, cutting the word;
 *  - if only blanks remain, they are erased together with the character before them
 *    (the newline that ended the previous line), or alone if they start the text:
 *    a text made only of blanks becomes empty.
 */
inline void wrapString(std::string& ioString, unsigned int inLineWidth = 80)
{
	// Can't do a line width of zero.  (Setting to zero equates to turning off this algorithm.)
	if(inLineWidth == 0) return;

	bool         lBreakPointValid = false;
	bool         lNewLine = true;
	bool         lInsertedBreak = false;
	unsigned int lBestBreakPoint = 0;
	unsigned int lFixed = 0;

	// Loop through all the characters in the string
	for(unsigned int i = 0; i < ioString.size(); ++i) {

		// Find next character if this is a new line
		if(lNewLine) {
			// Find the next non-whitespace character to start the line.
			std::string::size_type lNextChar = ioString.find_first_not_of(" \t", i);
			if(lNextChar == std::string::npos) {
				// The rest of the string is just whitespace. Dump it, with the
				// newline before it, if any.
				ioString.erase((i == 0) ? 0 : (i - 1));
				return;
			}
			// After a break inserted here, swallow one newline of the text.
			if(lInsertedBreak && (ioString[lNextChar] == '\n')) {
				++lNextChar;
			}
			// Remove the whitespace.
			if(lNextChar > i) {
				ioString.erase(i, lNextChar - i);
			}
			lNewLine = false;
			lInsertedBreak = false;
		}

		// Check if i has gone over line width (this shouldn't happen).
		if(i > lFixed + inLineWidth) return;

		// Check if i is at line width
		if(i == lFixed + inLineWidth) {
			if(!lBreakPointValid) {
				// Breaking in the middle of a word.
				ioString.insert(i, "\n");
				lFixed = i + 1;
				i = lFixed - 1; // because at the continue i will be incremented
				lBreakPointValid = false;
				lNewLine = true;
				lInsertedBreak = true;
				continue;
			} else {
				// Breakpoint valid
				if(ioString[lBestBreakPoint] == ' ' || ioString[lBestBreakPoint] == '\t') {
					ioString[lBestBreakPoint] = '\n';
					lFixed = lBestBreakPoint + 1;
					i = lFixed - 1;
					lBreakPointValid = false;
					lNewLine = true;
					lInsertedBreak = true;
					continue;
				}
			}
		}

		// Check if current char is a newline
		const char lCurrentChar = ioString[i];
		if(lCurrentChar == '\n') {
			lFixed = i + 1;
			lBreakPointValid = false;
			lNewLine = true;
			continue;
		}

		// Look for whitespace to set breakpoints
		if(lCurrentChar == ' ' || lCurrentChar == '\t') {
			lBestBreakPoint = i;
			lBreakPointValid = true;
		}
	}
}

}


#endif // Beagle_macros_hpp
