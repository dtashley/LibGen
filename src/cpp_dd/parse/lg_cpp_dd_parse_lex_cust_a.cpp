//--------------------------------------------------------------------------------------------------
//Custom lexical analyzer A
// 
//Lexically analyzes (breaks into tokens) the content of a buffer of bytes, according to
//a custom scheme denoted "A".  This scheme is meant for configuration files where the tokens
//involve braces, brackets, commas, colons, quoted strings with escapes, 32-bit signed integers,
//and identifiers.
//--------------------------------------------------------------------------------------------------
//This file is part of LibGen, https://github.com/dtashley/DtaPublic, and is provided
//under The Unlicense, reproduced below.
//--------------------------------------------------------------------------------------------------
//This is free and unencumbered software released into the public domain.
//
//Anyone is free to copy, modify, publish, use, compile, sell, or
//distribute this software, either in source code form or as a compiled
//binary, for any purpose, commercial or non-commercial, and by any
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
#define MODULE_LG_CPP_DD_PARSE_LEX_CUST_A

#include <iostream>
#include <sstream>
#include <string>

#include "lg_cpp_dd_parse_lex_cust_a.hpp"

#include "lg_cpp_cm_fio.hpp"
#include "lg_cpp_dd_charf.hpp"
#include "lg_cpp_dd_parse_rdp_buf_uint8.hpp"
#include "lg_cpp_dd_rpt_errlst_cd_a.hpp"


/*!
 * \brief                       Default constructor.  Constructs a new object.
 *
 * \reentrancyandthreadsafety   Not evaluated.
 *
 * \errorsandexceptions         No errors or exceptions are possible.
 */
LgCppDdParseLexCustA::LgCppDdParseLexCustA() noexcept
{
   //No additional initialization needed.  The vector member
   //is automatically constructed.
}


/*!
 * \brief                       Destructor.  Destroys an object.
 *
 * \reentrancyandthreadsafety   Not evaluated.
 *
 * \errorsandexceptions         No errors or exceptions are possible.
 */
LgCppDdParseLexCustA::~LgCppDdParseLexCustA() noexcept
{
   //No additional dextruction needed.  The vector member
   //is automatically destroyed.
}


/*!
 * \brief Attempts to parse in_buf into a list of tokens appropriate for custom lexical
 *        analyzer A.
 *
 *        An allocation failure is possible, in which case an out of memory exception
 *        will be generated.
 *
 * \param[in]     in_buf                       The buffer containing to attempt to tokenize.  This is usually
 *                                             the content of a file.
 * \param[out]    out_success                  Mirror of the return value of the function.  The pointer may legall be
 *                                             nullptr, in which case it will not be dereferenced.
 * \param[in,out] out_warnings_and_errors      The list of warnings and errors provided by the caller will be appended to
 *                                             with any warnings and errors detected during the tokenization.
 *                                             The most normal case is for the caller to provide an empty list.
 *
 * \returns                                    true if no warnings or errors occurred during the tokenization, or false
 *                                             otherwise.  This will be identical to the value provided through *out_success
 *                                             if a non-nullptr value is provided for the pointer.
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgCppDdParseLexCustA::Parse(const LgBufUint8& in_buf, bool* out_success, LgCppDdErrlistCdA& out_warnings_and_errors)
{
   bool exit_flag = false;
   const size_t n = in_buf.Nelem();
   size_t i;
   size_t tentative_token_end = 0;
   size_t line_no;
   size_t column_no;
   bool rv = true;
   constexpr bool local_debug = false;
   std::ostringstream oss;

   //Loop through, looking for characters that don't belong.
   line_no = 1;
   column_no = 1;
   for (i = 0; i < n; i++)
   {
      if (in_buf[i] == 10)
      {
         line_no++;
         column_no = 1;
      }
      else if (in_buf[i] == 13)
      {
      }
      else if (LgCppDd_CharfAsciiCharIsLargelyPrintable(in_buf[i]))
      {
         column_no++;
      }
      else
      {
         oss << "Invalid byte, value: " << in_buf[i];
         out_warnings_and_errors.AppendFull(
                                            in_buf,
                                            "",
                                            "",
                                            i + 1,
                                            line_no,
                                            column_no,
                                            LgCppDdErrlistCdASeverity::High,
                                            "",
                                            "Invalid byte",
                                            oss.str()
                                           );
         rv = false;
      }
   }

   //If no invalid characters found, proceed with parse.
   if (rv)
   {
      i = 0;
      line_no = 1;
      column_no = 1;
      int32_t out_int32;
      std::string dq_string;

      while ((i < n) && (!exit_flag))
      {
         if (LgPrdpBu8ParseSpcTbNoEols(in_buf, i, tentative_token_end))
         {
            //Whitespace was found.  Whitespace is not a token, so just remove.
            //it.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): whitespace, start: " << i << " end: " << tentative_token_end << std::endl;
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseSingleEolAnyPfm(in_buf, i, tentative_token_end, nullptr, &line_no, &column_no))
         {
            //End of line found.  Advance line and column number appropriately.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): EOL, start: " << i << " end: " << tentative_token_end << std::endl;
            }
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseCppComment(in_buf, i, tentative_token_end))
         {
            //C++-style comment was found.  This is not a token, so just remove
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): C++-style comment, start: " << i << " end: " << tentative_token_end << std::endl;
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseComma(in_buf, i, tentative_token_end))
         {
            //Comma was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): ',', start: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::Comma;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseColon(in_buf, i, tentative_token_end))
         {
            //Colon was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): ':', start: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype        = LgCppDdParseCustLexATokenType::Colon;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32              = 0;
               element_to_add.charnum          = i + 1;
               element_to_add.linenum          = line_no;
               element_to_add.columnnum        = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseCurlyBraceLeft(in_buf, i, tentative_token_end))
         {
            //Left curly brace was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): '{', start: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype        = LgCppDdParseCustLexATokenType::BraceLeft;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32              = 0;
               element_to_add.charnum          = i + 1;
               element_to_add.linenum          = line_no;
               element_to_add.columnnum        = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseCurlyBraceRight(in_buf, i, tentative_token_end))
         {
            //Left curly brace was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): '}', start: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::BraceRight;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseSquareBracketLeft(in_buf, i, tentative_token_end))
         {
            //Left square bracket was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): '[', start: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::BracketLeft;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseSquareBracketRight(in_buf, i, tentative_token_end))
         {
            //Left square bracket was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): ']', start: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::BracketRight;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseStdIdentifier(in_buf, i, tentative_token_end))
         {
            //Identifier was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): Identifier, start: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::Identifier;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseDoubleQuotedString(in_buf, i, tentative_token_end, dq_string))
         {
            //Double-quoted string was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): Identifier, DoubleQuotedString: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::DoubleQuotedString;
               element_to_add.tokentext = dq_string;
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8Parse32BitSignedInteger(in_buf, i, tentative_token_end, nullptr, &out_int32))
         {
            //Identifier was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): Identifier, IntSigned32: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::IntSigned32;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = out_int32;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseIntegerBlob(in_buf, i, tentative_token_end))
         {
            //Identifier was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): Identifier, IntegerBlob: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::IntegerBlob;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else if (LgPrdpBu8ParseBlob(in_buf, i, tentative_token_end))
         {
            //Identifier was found.  This is a token.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): Identifier, Blob: " << i << " end: " << tentative_token_end << std::endl;
            }

            {
               tLgCppDdParseLexCustAStruct element_to_add;  //Will be constructed as it comes into scope.

               //Form up the record to be added.
               element_to_add.tokentype = LgCppDdParseCustLexATokenType::Blob;
               element_to_add.tokentext.append((char*)in_buf.GetBufPtr() + i, tentative_token_end - i);
               element_to_add.i32 = 0;
               element_to_add.charnum = i + 1;
               element_to_add.linenum = line_no;
               element_to_add.columnnum = column_no;

               //Add the record.
               m_tokenlist.push_back(element_to_add);
            }

            column_no += (tentative_token_end - i);
            i = tentative_token_end;
         }
         else
         {
            //Incomplete parse.  Failure.
            if (local_debug)
            {
               std::cout << "LgCppDdParseLexCustA::Parse(): Unable to parse, start: " << i << std::endl;
            }

            out_warnings_and_errors.AppendFull(in_buf, "", "", i + 1, line_no, column_no, LgCppDdErrlistCdASeverity::High, "", "", "");
            rv = false;

            exit_flag = true;
         }
      }
   }

   if (out_success)
      *out_success = rv;
   return rv;
}


/*!
 * \brief Returns the number of tokens present in the parser.
 *
 * \returns                                    Number of tokens in the parser.
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
size_t LgCppDdParseLexCustA::Ntokens(void) const
{
   size_t rv;

   rv = m_tokenlist.size();

   return rv;
}


/*!
 * \brief Provides the caller with a copy of the specified vector element.
 *
 * \param[in]     in_n                         Index of the element to provide a copy of.  The first index is [0],
 *                                             and the valid range of values is [0] through [Ntokens - 1].
 *                                             The index is checked for validity, and no undesirable behavior will result
 *                                             if in_n is out of range.
 * \param[out]    out_token                    Caller's variable where the record describing the token will be copied.
 *                                             If in_n is out of range, the caller's record will be set to a freshly
 *                                             constructed record.
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
void LgCppDdParseLexCustA::GetTokenCopy(size_t in_n, tLgCppDdParseLexCustAStruct& out_token) const
{
   size_t nelem;
   tLgCppDdParseLexCustAStruct rv;
      //Record to be copied out to the caller's area.  Because of structure definition,
      //all fields should be initialized automatically.

   nelem = m_tokenlist.size();

   if (in_n < nelem)
      rv = m_tokenlist[in_n];

   out_token = rv;
}


/*!
 * \brief Emits the record of an individual token to the specified output stream, using text
 *        suitable for console-mode output.
 *
 * \param[in]     in_output_stream               The stream on which to output.
 * \param[in]     in_token                       Reference to the token record to emit.
 * \param[in]     in_tokenidx                    The index of the token in the std::vector, first element
 *                                               is [0].
 * \param[in]     in_ntokens                     The number of tokens in the list.
 
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
static void LgCppDdParseLexCustA_EmitTokenToStreamText(std::ostream& in_output_stream, const tLgCppDdParseLexCustAStruct &in_token, size_t in_tokenidx, size_t in_n_tokens)
{
   std::string token_str;

   //Index
   in_output_stream << "token [" << in_tokenidx << "], " << in_tokenidx+1 << "/" << in_n_tokens;

   //Token type.
   LgCppDdParseLexCustA_TokenTypeToString(in_token.tokentype, token_str);
   in_output_stream << ", tokentype: " << token_str;

   //Token text.
   in_output_stream << ", tokentext: \"" << in_token.tokentext << "\"";

   //Integer equivalent.
   in_output_stream << ", i32: " << in_token.i32;

   //Character number.
   in_output_stream << ", charnum: " << in_token.charnum;

   //Line number.
   in_output_stream << ", linenum: " << in_token.linenum;

   //Column number.
   in_output_stream << ", columnnum: " << in_token.columnnum;

   in_output_stream << std::endl;
}


/*!
 * \brief Emits the list of parsed tokens associated with a parser instance to the specified output stream, using text
 *        suitable for console-mode output.
 *
 * \param[in]     in_output_stream               The stream on which to output.
 * \param[in]     in_title                       The title to use.  If the empty string is passed, no title will be
 *                                               printed.

 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
void LgCppDdParseLexCustA::EmitTokenListToStreamText(std::ostream& in_output_stream, const std::string in_title) const
{
   size_t n_in_list;
      //Number of elements in the list.

   //Figure out how many elements in the list.
   n_in_list = m_tokenlist.size();

   //If there is a title, print it.
   if (in_title.size())
   {
      in_output_stream << in_title << std::endl;
      LgCppCm_FioHlineStream(in_output_stream);
   }

   if (!n_in_list)
   {
      in_output_stream << "No elements." << std::endl;
   }
   else
   {
      for (const auto& token : m_tokenlist)
      {
         LgCppDdParseLexCustA_EmitTokenToStreamText(in_output_stream, token, &token - &m_tokenlist[0], n_in_list);
      }
   }

   LgCppCm_FioHlineStream(in_output_stream);
}


/*!
 * \brief Maps from enumeration of type LgCppDdParseCustLexATokenType to the text of the enumeration
 *        constant.
 *
 * \param[in]     in_type                  The enumeration constant to retrive the associated string for.
 * \param[out]    out_str                  The string associated with the enumeration constant, or "<illegal_value>"
 *                                         if the value is not valid as a type of warning/error.
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
void LgCppDdParseLexCustA_TokenTypeToString(const LgCppDdParseCustLexATokenType in_type, std::string& out_str)
{
   switch (in_type)
   {
      case LgCppDdParseCustLexATokenType::Undefined:
         out_str = "Undefined";
         break;
      case LgCppDdParseCustLexATokenType::Comma:
         out_str = "Comma";
         break;
      case LgCppDdParseCustLexATokenType::Colon:
         out_str = "Colon";
         break;
      case LgCppDdParseCustLexATokenType::BraceLeft:
         out_str = "BraceLeft";
         break;
      case LgCppDdParseCustLexATokenType::BraceRight:
         out_str = "BraceRight";
         break;
      case LgCppDdParseCustLexATokenType::BracketLeft:
         out_str = "BracketLeft";
         break;
      case LgCppDdParseCustLexATokenType::BracketRight:
         out_str = "BracketRight";
         break;
      case LgCppDdParseCustLexATokenType::Identifier:
         out_str = "Identifier";
         break;
      case LgCppDdParseCustLexATokenType::DoubleQuotedString:
         out_str = "DoubleQuotedString";
         break;
      case LgCppDdParseCustLexATokenType::IntSigned32:
         out_str = "IntSigned32";
         break;
      case LgCppDdParseCustLexATokenType::IntegerBlob:
         out_str = "IntegerBlob";
         break;
      case LgCppDdParseCustLexATokenType::Blob:
         out_str = "Blob";
         break;
      default:
         out_str = "<illegal_value>";
         break;
   }
}
