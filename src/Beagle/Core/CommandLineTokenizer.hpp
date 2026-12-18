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
 *  \file   Beagle/Core/CommandLineTokenizer.hpp
 *  \brief  Internal helper: splits the text of one -OB argument into tokens.
 *
 *  Declares Beagle::detail::CommandLineTokenizer, used by
 *  Beagle::System::parseCommandLine() and Beagle::Evolver::parseCommandLine().
 */

#ifndef Beagle_Core_CommandLineTokenizer_hpp
#define Beagle_Core_CommandLineTokenizer_hpp

#include <cstddef>
#include <string>

namespace Beagle
{
namespace detail
{

/*!
 *  \brief Tokenizer for the text after "-OB" on the command line (internal, not part of the API).
 *
 *  Reproduces PACC::Tokenizer with no white space and the single-character delimiters '='
 *  and ',': each delimiter comes back as a token of its own, and the text between two
 *  delimiters comes back as one token, spaces included. A token is never empty;
 *  getNextToken() returns false, with an empty token, at the end of the text.
 *
 *  For the argument `-OBec.pop.size=50,ec.term.maxgen=3`, the callers pass the text
 *  after `-OB` and get the tokens:
 *  \verbatim
    "ec.pop.size"  "="  "50"  ","  "ec.term.maxgen"  "="  "3"
    \endverbatim
 *  The callers check the sequence name, `=`, value, `,`; two delimiters in a row
 *  (`a==b`, `a=,b`) give a delimiter where a value is expected, which they reject.
 */
class CommandLineTokenizer
{
public:

	/*!
	 *  \brief Constructs a tokenizer positioned at the start of a text.
	 *  \param inText Text to split, copied.
	 */
	explicit CommandLineTokenizer(const std::string& inText) :
		mText(inText),
		mPos(0)
	{ }

	/*!
	 *  \brief Reads the next token.
	 *  \param outToken Set to the token: a single '=' or ',', or the longest run of
	 *    other characters; cleared at the end of the text.
	 *  \return False if the whole text has been read, true otherwise.
	 */
	bool getNextToken(std::string& outToken)
	{
		outToken.clear();
		if(mPos >= mText.size()) return false;
		outToken += mText[mPos++];
		if(isDelimiter(outToken[0])) return true;
		while(mPos < mText.size() && !isDelimiter(mText[mPos])) outToken += mText[mPos++];
		return true;
	}

private:

	//! Returns whether \p inChar is a delimiter ('=' or ',').
	static bool isDelimiter(char inChar) { return inChar == '=' || inChar == ','; }

	std::string mText;     //!< Text to split.
	std::size_t mPos;      //!< Index of the next character to read.
};

}
}

#endif // Beagle_Core_CommandLineTokenizer_hpp
