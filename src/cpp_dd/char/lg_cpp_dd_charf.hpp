//--------------------------------------------------------------------------------------------------
//Header file for character functions.
//--------------------------------------------------------------------------------------------------
//This file is part of LibGen, https://github.com/dtashley/LibGen, and is provided
//under The Unlicense, reproduced below.
//--------------------------------------------------------------------------------------------------
//This is free and unencumbered software released into the public domain.
//
//Anyone is free to copy, modify, publish, use, compile, sell, or
//distribute this software, either in source code form or as a compiled
//binary, for any purpose, commercial or non - commercial, and by any
//means.
//
//In jurisdictions that recognize copyright laws, the author or authors
//of this software dedicate any and all copyright interest in the
//software to the public domain.We make this dedication for the benefit
//of the public at large and to the detriment of our heirs and
//successors.We intend this dedication to be an overt act of
//relinquishment in perpetuity of all present and future rights to this
//software under copyright law.
//
//THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
//EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
//MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
//IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
//OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
//ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
//OTHER DEALINGS IN THE SOFTWARE.
//
//For more information, please refer to <https://unlicense.org>
//--------------------------------------------------------------------------------------------------
#ifndef LG_CPP_DD_CHARF_HPP_INCLUDED
   #define LG_CPP_DD_CHARF_HPP_INCLUDED

   extern bool LgCppDd_CharfIsDigit(const char in_digit) noexcept;
   extern bool LgCppDd_CharfIsDigitHexadecimalLcOrUc(const char in_digit) noexcept;
   extern bool LgCppDd_CharfIsLetterLc(const char in_char) noexcept;
   extern bool LgCppDd_CharfIsLetterUc(const char in_char) noexcept;
   extern bool LgCppDd_CharfIsLetter(const char in_char) noexcept;
   extern bool LgCppDd_CharfIsLetterOrDigit(const char in_char) noexcept;
   extern bool LgCppDd_CharfIsLetterDigitOrUnderscore(const char in_char) noexcept;
   extern unsigned LgCppDd_CharfDigitToVal(const char in_digit) noexcept;
   extern unsigned LgCppDd_CharfDigitHexadecimalToVal(const char in_digit) noexcept;
   extern unsigned LgCppDd_CharfDigitHexadecimalX2ToVal(const char in_digit_msb, const char in_digit_lsb) noexcept;
   extern bool LgCppDd_CharfAsciiCharIsLargelyPrintable(const char in_c) noexcept;
   extern char LgCppDd_CharfNibbleToLcHexDigit(const unsigned in_nibble) noexcept;
   extern void LgCppDd_CharfIntToLcHexRev(const int in_arg,
                                          char* const s,
                                          const size_t in_n_chars_avail) noexcept;
#endif

//End of lg_cpp_dd_charf.hpp.
