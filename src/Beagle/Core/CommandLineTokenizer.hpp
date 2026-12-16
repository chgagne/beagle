/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 3 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

/*!
 *  \file   Beagle/Core/CommandLineTokenizer.hpp
 *  \brief  Internal helper: splits the text of one -OB argument into tokens.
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
 */
class CommandLineTokenizer
{
public:

	explicit CommandLineTokenizer(const std::string& inText) :
		mText(inText),
		mPos(0)
	{ }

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

	static bool isDelimiter(char inChar) { return inChar == '=' || inChar == ','; }

	std::string mText;     //!< Text to split.
	std::size_t mPos;      //!< Index of the next character to read.
};

}
}

#endif // Beagle_Core_CommandLineTokenizer_hpp
