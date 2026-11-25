//--------------------------------------------------------------------------------------------------
//Recursive Descent Parser Functions Operating on a Uint8 Buffer
// 
//Functions to support recursive descent parsing operating on a Uint8
//buffer.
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
#define MODULE_LG_CPP_DD_PARSE_RDP_BUF_UINT8

#include <assert.h>
#include <fstream>
#include <istream>
#include <iostream>
#include <iomanip>
#include <string.h>

#include "lg_cpp_dd_parse_rdp_buf_uint8.hpp"

#include "lg_cpp_cm_fio.hpp"
#include "lg_cpp_dd_charf.hpp"
#include "lg_cpp_dd_malloc_alt.hpp"
#include "lg_cpp_dd_size_t.hpp"


/*!
 * \brief Attempts to parse conventional whitespace (space and tab characters only),
 *        starting at a given point in a LgBufUint8 buffer.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseSpcTbNoEols(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      while ((i < nelem) && ((in_buf[i] == (uint8_t)' ') || (in_buf[i] == (uint8_t)'\t')))
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single EOL appropriate to any platforms. If there are malformed
 *        line endings (such as CR-CR-LF), it will consume them by repeated calls so as not to
 *        stall parsing.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 * \param[in,out] io_linenum     The caller's current line number.  As each newline sequence is
 *                               encountered, this will be incremented.  nullptr is an acceptable
 *                               value, and indicates that the caller has no desire to have the
 *                               line number incremented.
 * \param[in,out] io_colnum      The caller's current column number. As each newline sequence is
 *                               encountered, this will be set to 1.  nullptr is an acceptable
 *                               value, and indicates that the caller has no desire to have the
 *                               line number incremented.
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseSingleEolAnyPfm(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found, size_t* io_linenum, size_t* io_colnum)
{
   bool rv_found = false;
   const size_t nelem = in_buf.Nelem();
   size_t i;
   size_t local_linenum;
   size_t local_colnum;

   //Load up the local copies of line and column numbers, if the pointers are non-null.
   //We only store them back if the pointers are non-null.
   if (io_linenum)
      local_linenum = *io_linenum;
   else
      local_linenum = 0;

   if (io_colnum)
      local_colnum = *io_colnum;
   else
      local_colnum = 0;


   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Chew through an unlimited number of CRs (ASCII 13).  This also covers the case
      //of malformed EOL sequences.
      while ((i < nelem) && (in_buf[i] == 13))
      {
         i++;
         local_colnum++;
      }

      //Consume exactly one LF (ASCII 10) if it exists.
      if ((i < nelem) && (in_buf[i] == 10))
      {
         i++;
         local_linenum++;
         local_colnum = 1;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   //Store back the I/O values provided/accepted by pointer.
   if (io_linenum)
      *io_linenum = local_linenum;

   if (io_colnum)
      *io_colnum = local_colnum;

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a C++ comment.  This would start with "//" and extend until the end of
 *        the line, but not include EOL characters.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseCppComment(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Try to absorb a single slash, if it is there.  Valid access guaranteed by test above.
      if (in_buf[i] == (uint8_t)'/')
      {
         i++;

         //Try to absorb the second slash, if it is there.
         if ((i < nelem) && (in_buf[i] == (uint8_t)'/'))
         {
            i++;

            //The second slash was there.  Advance until end of line or end of buffer.  It is
            //possible that there are no bytes to consume.
            while ((i < nelem) && ((in_buf[i] != 13) && (in_buf[i] != 10)))
            {
               i++;
            }
         }
         else
         {
            //The second slash wasn't there.  Have to reset i for a failure return.
            i = in_start;
         }
      }
      else
      {
         //The first slash was not there, so will fail.
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single comma (',').
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseComma(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Consume exactly one ':' if it exists.  Guaranteed in bounds by test above.
      if (in_buf[i] == ',')
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single colon (':').
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseColon(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Consume exactly one ':' if it exists.  Guaranteed in bounds by test above.
      if (in_buf[i] == ':')
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single left brace curly brace ('{').
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseCurlyBraceLeft(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Consume exactly one '{' if it exists.  Guaranteed in bounds by test above.
      if (in_buf[i] == '{')
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single right brace curly brace ('}').
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseCurlyBraceRight(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Consume exactly one '}' if it exists.    Guaranteed in bounds by test above.
      if (in_buf[i] == '}')
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single left square bracket ('[').
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseSquareBracketLeft(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Consume exactly one '[' if it exists.  Guaranteed in bounds by test above.
      if (in_buf[i] == '[')
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single right square bracket (']').
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseSquareBracketRight(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Consume exactly one '{' if it exists.  Guaranteed in bounds by test above.
      if (in_buf[i] == ']')
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a single standard identifier.  This would be one or more letters
 *        followed by zero or more letters, digits, and underscores.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseStdIdentifier(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
   size_t nelem = in_buf.Nelem();
   size_t i;

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Parse any number of letters.

      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Consume an unlimited number of letters of either case.
      while ((i < nelem) && (LgCppDd_CharfIsLetter(in_buf[i])))
      {
         i++;
      }

      if (i != in_start)
      {
         //At least one letter consumed.  Can try to consume any mix of letters, digits, and underscores.
         while ((i < nelem) && (LgCppDd_CharfIsLetterDigitOrUnderscore(in_buf[i])))
         {
            i++;
         }
      }
      else
      {
         //Didn't start with a letter.  Not a standard identifier.
      }

      if (i != in_start)
      {
         //At least one byte was consumed.
         rv_found = true;
         out_end = i;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a double-quoted string.  A double-quoted string can have the following
 *        escapes embedded in it:
 *           o '\"' for an embedded double-quote.
 *           o '\\' for a backslash character.
 *           o '\n' for an embedded Unix newline (ASCII 10, LF).
 *           o '\Xnn' or '\xnn' for an arbitrary hexadecimal value, except that the value 0 may
 *             not be encoded.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_start.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_dq_string  If a double-quoted string could be consumed (function returns true),
 *                               the full string without the quotes, and with escape sequences processed.
 *                               This function will not recognize a double-quoted string that contains
 *                               0's (direct from in_buf), and because \X00 won't be processed, this
 *                               will contain no 0's and so will be safe to transfer and
 *                               manipulate as a C string.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseDoubleQuotedString(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, std::string &out_dq_string, bool* out_found)
{
   bool rv_found = false;
      //Value that will be returned to caller, both through the parameter list
      //and through *out_found.
   size_t nelem = in_buf.Nelem();
      //Number of bytes in the passed in_buf.
   size_t i;
      //Index of byte from buffer being examined.
   std::string rv_string;
      //Initializes to "".

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
      rv_found = false;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      //Skip past an opening double-quote if it exists.
      if (in_buf[i] == (uint8_t)'\"')
      {
         bool exit_fail_flag = false;
            //Set true if error detected where must exit and fail the parsing attempt.

         i++;

         //Skip through ordinary characters and escape sequences.  Stop at naked \0,
         //end of buffer, or naked double-quotes.
         while ((i < nelem) && (!exit_fail_flag) && (in_buf[i] != 0) && (in_buf[i] != (uint8_t)'\"'))
         {
            if (in_buf[i] == (uint8_t)'\\')  //Possible escape sequence.
            {
               //Look for "\\", which would be a single backslash.
               if (((nelem - i) >= 2) && (in_buf[i+1] == (uint8_t)'\\'))
               {
                  //There is an additional character beyond the first '\', and it is also a '\'.
                  //Remove them both and place a single character in the output string.
                  rv_string += "\\";
                  i += 2;
               }
               //Look for '\"', which would be a single backslash.
               else if (((nelem - i) >= 2) && (in_buf[i + 1] == (uint8_t)'\"'))
               {
                  //There is an additional character beyond the first '\', a '"'.
                  rv_string.push_back('\"');
                  i += 2;
               }
               //Look for "\n", which would be a single backslash.
               else if (((nelem - i) >= 2) && (in_buf[i + 1] == (uint8_t)'n'))
               {
                  //There is an additional character beyond the first '\', an 'n'.
                  rv_string.push_back(10);
                  i += 2;
               }
               //Look for escape sequence \xnn.
               else if (
                          ((nelem - i) >= 4)
                          && 
                          (
                             (in_buf[i + 1] == (uint8_t)'x')
                             ||
                             (in_buf[i + 1] == (uint8_t)'X')
                          )
                          && 
                          (LgCppDd_CharfIsDigitHexadecimalLcOrUc(in_buf[i + 2]))
                          && 
                          (LgCppDd_CharfIsDigitHexadecimalLcOrUc(in_buf[i + 3]))
                       )
               {
                  uint8_t value_to_add;

                  value_to_add = LgCppDd_CharfDigitHexadecimalX2ToVal(in_buf[i + 2], in_buf[i + 3]);

                  rv_string.push_back(value_to_add);

                  i += 4;
               }
               else
               {
                  //Unrecognized escape sequence.  That will fail the parse.
                  exit_fail_flag = true;
               }
            }
            else
            {
               //Ordinary character, not part of an escape sequence.
               rv_string.push_back(in_buf[i]);
               i++;
            }
         } //End while()

         //We exited the while() loop for at least one of these reasons.  Have to treat individually.
         //a)Ran out of buffer without finding terminating '\"'.
         //b)Start of escape sequence, but no valid following characters.
         //c)0 character in input.
         //d)Normal exit with valid string.
         if (exit_fail_flag)
         {
            //Exited due to bad escape sequence.  Parse fail.
            out_end = in_start;
            rv_found = false;
            rv_string = "";
         }
         else if (i >= nelem)
         {
            //Reached end without finding terminating '\"'.  Also a parse failure.
            out_end = in_start;
            rv_found = false;
            rv_string = "";
         }
         else if (in_buf[i] == 0)
         {
            //Encountered 0 character.  Also a parse failure.
            out_end = in_start;
            rv_found = false;
            rv_string = "";
         }
         else
         {
            //Reached end of string with proper '\"'.  This is the success path.
            i++;  //Go to next character beyond closing quote.  This may be one past end of buffer.
            out_end = i; //This is the proper end of the token:  next character is past closing quote.
            rv_found = true;
            //rv_string has been assigned correctly through concatenation.
         }
      }
      else
      {
         //There is not the required starting double quote.  Can't be a double-quoted
         //string.
         out_end = in_start;
         rv_found = false;
      }
   }

   out_dq_string = rv_string;

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a 32-bit signed integer.  This would be an optional '-' followed by
 *        digits only (no commas or spaces), with no leading '0' allowed.  A '+' is not allowed.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 * \param[out]    out_int32      If successful (function returns true), the integer parsed, otherwise this
 *                               value will be 0. nullptr is a valid value, and is a signal that the
 *                               caller has no interest in receiving the parsed value.
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8Parse32BitSignedInteger(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found, int32_t *out_int32)
{
   bool rv_found = false;
      //Value that will be returned to caller, both through the parameter list
      //and through *out_found.
   int32_t i_rv = 0;
      //int32_t value that will be returned to caller if the parse is successful.
   size_t nelem = in_buf.Nelem();
      //Number of bytes in the passed in_buf.
   constexpr int64_t i32_min_abs = 2147483648;
      //Absolute value of minimum value for a 32-bit signed integer.  The actual minimum value
      //is -2,147,483,648.
   constexpr int64_t i32_max = 2147483647;
      //Maximum value for a 32-bit signed integer.
   size_t i;
      //Index of byte from buffer being examined.

   //Note:  Algorithm used is to form the integer using the traditional
   //       multiply-and-add algorithm, but to do it with a signed 64-bit integer,
   //       and then to realize the number can't be parsed as a 32-bit signed
   //       integer when it goes outside those bounds.
   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
      rv_found = false;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      if (in_buf[i] == (uint8_t)'-')
      {
         //Starts with a '-' sign.
         i++;

         if (i >= nelem)
         {
            //Ran out of buffer after only the '-' sign.  Not a valid integer.
            out_end = in_start;
            rv_found = false;
            //i_rv set up in variable initialization.
         }
         else if (in_buf[i] == (uint8_t)'0')
         {
            //'-' sign followed by '0'.  Never valid.
            out_end = in_start;
            rv_found = false;
            //i_rv set up in variable initialization.
         }
         else if (LgCppDd_CharfIsDigit(in_buf[i]))
         {
            int64_t test_integer;
               //64-bit signed integer used to calculate a running total as digits
               //are analyzed.  It will be detected when/if this goes outside the
               //bounds of a 32-bit signed integer, and at that point it would
               //be clear that this is not a 32-bit signed integer.
            bool overflow_flag = false;

            //'-' sign followed by non-zero digit.  Parse until success or overflow.
            test_integer = 0;

            while ((i < nelem) && (LgCppDd_CharfIsDigit(in_buf[i])) && (!overflow_flag))
            {
               test_integer *= 10;
               test_integer += LgCppDd_CharfDigitToVal(in_buf[i]);

               if (test_integer > i32_min_abs)
                  overflow_flag = true;

               i++;
            }

            if (!overflow_flag)
            {
               //Exited due to running out of digits, either end of buffer or character identity.  Valid integer.
               out_end = i;
               i_rv = (int32_t)test_integer;
               i_rv = -i_rv; //Handle leading '-'.
               rv_found = true;
            }
            else
            {
               //Overflow.  Not a valid i32.  Parse failure.
               out_end = in_start;
               rv_found = false;
               //i_rv set up in variable initialization.
            }
         }
         else
         {
            //'-' sign followed by non-digit.  Not a valid integer.
            out_end = in_start;
            rv_found = false;
            //i_rv set up in variable initialization.
         }
      }
      else if (LgCppDd_CharfIsDigit(in_buf[i]))
      {
         //First byte is a digit.
         if (in_buf[i] == (uint8_t)'0')
         {
            //The first digit is '0'.
            i++;

            if (i >= nelem)
            {
               //Out of buffer, '0' was the only digit.  '0' is a correctly-formed integer.
               out_end = i;
               rv_found = true;
               //i_rv set up in variable initialization.
            }
            else if (!LgCppDd_CharfIsDigit(in_buf[i]))
            {
               //This is valid.  '0' was the only digit.  '0' is a correctly-formed integer.
               out_end = i;
               rv_found = true;
               //i_rv set up in variable initialization.
            }
            else
            {
               //Not out of buffer, and next character, after a leading '0' is a digit.  Malformed
               //integer, not valid.
               out_end = in_start;
               rv_found = false;
            }
         }
         else
         {
            int64_t test_integer;
               //64-bit signed integer used to calculate a running total as digits
               //are analyzed.  It will be detected when/if this goes outside the
               //bounds of a 32-bit signed integer, and at that point it would
               //be clear that this is not a 32-bit signed integer.
            bool overflow_flag = false;

            //First character is a non-'0' digit.  There is no preceding '-' sign.  So, this will parse
            //as a positive integer.
            test_integer = 0;

            while ((i < nelem) && (LgCppDd_CharfIsDigit(in_buf[i])) && (!overflow_flag))
            {
               test_integer *= 10;
               test_integer += LgCppDd_CharfDigitToVal(in_buf[i]);

               if (test_integer > i32_max)
                  overflow_flag = true;

               i++;
            }

            if (!overflow_flag)
            {
               //Exited due to running out of digits, either end of buffer or character identity.  Valid integer.
               out_end = i;
               i_rv = (int32_t)test_integer;
               rv_found = true;
            }
            else
            {
               //Overflow.  Not a valid i32.  Parse failure.
               out_end = in_start;
               rv_found = false;
               //i_rv set up in variable initialization.
            }
         }
      }
      else
      {
         //There has been no '-' sign, and the first byte is not a digit.  This is not an integer.
         out_end = in_start;
         rv_found = false;
      }
   }

   if (out_int32)
      *out_int32 = i_rv;

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse an integer blob.  An "integer blob" is a valid integer (from a string
 *        parsing point of view) that out out of the range to be represented in any of the 
 *        defined fixed-size types.  This would be an optional '-' followed by
 *        digits only (no commas or spaces), with no leading '0' allowed.  A '+' is not allowed.
 *        A blob is a properly-formatted integer of any length.  No attempt is made to
 *        parse the integer into a value.
 * 
 *        Typically, in a parsing attempt, an attempt is made to parse fixed-size integers
 *        before parsing an integer blob.  Any size of integer will parse as a blob.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseIntegerBlob(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
      //Value that will be returned to caller, both through the parameter list
      //and through *out_found.
   size_t nelem = in_buf.Nelem();
      //Number of bytes in the passed in_buf.
   size_t i;
      //Index of byte from buffer being examined.

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
   }
   else
   {
      //Possible to parse.
      i = in_start;
      out_end = in_start;

      if (in_buf[i] == (uint8_t)'-')
      {
         //Starts with a '-' sign.
         i++;

         if (i >= nelem)
         {
            //Ran out of buffer after only the '-' sign.  Not a valid integer.
            out_end = in_start;
            rv_found = false;
         }
         else if (in_buf[i] == (uint8_t)'0')
         {
            //'-' sign followed by '0'.  Never valid.
            out_end = in_start;
            rv_found = false;
         }
         else if (LgCppDd_CharfIsDigit(in_buf[i]))
         {
            //'-' sign followed by non-zero digit.  Parse until run out of digits.
            while ((i < nelem) && (LgCppDd_CharfIsDigit(in_buf[i])))
            {
               i++;
            }

            out_end = i;
            rv_found = true;
         }
         else
         {
            //'-' sign followed by non-digit.  Not a valid integer.
            out_end = in_start;
            rv_found = false;
         }
      }
      else if (LgCppDd_CharfIsDigit(in_buf[i]))
      {
         //First byte is a digit.

         if (in_buf[i] == (uint8_t)'0')
         {
            //The first digit is '0'.
            i++;

            if (i >= nelem)
            {
               //Out of buffer, '0' was the only digit.  '0' is a correctly-formed integer.
               out_end = i;
               rv_found = true;
            }
            else if (!LgCppDd_CharfIsDigit(in_buf[i]))
            {
               //This is valid.  '0' was the only digit.  '0' is a correctly-formed integer.
               out_end = i;
               rv_found = true;
            }
            else
            {
               //Not out of buffer, and next character, after a leading '0', is a digit.  Malformed
               //integer, not valid.
               out_end = in_start;
               rv_found = false;
            }
         }
         else
         {
            //First character is a non-'0' digit.  There is no preceding '-' sign.  So, this will parse
            //as a positive integer.
            while ((i < nelem) && (LgCppDd_CharfIsDigit(in_buf[i])))
            {
               i++;
            }

            out_end = i;
            rv_found = true;
         }
      }
      else
      {
         //There has been no '-' sign, and the first digit is not '0'.  This is not an integer.
         out_end = in_start;
         rv_found = false;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}


/*!
 * \brief Attempts to parse a blob.  An "blob" is any contiguous sequence of digits, letters, and
 *        underscores.
 *
 * \param[in]     in_buf         The buffer to parse.
 * \param[in]     in_start       The index of the first byte to examine.  If this byte is outside
 *                               the buffer, no invalid dreferencing will occur, out_end will be
 *                               set to one byte beyond the end of the buffer, and nothing can
 *                               be parsed.
 * \param[out]    out_end        One past the last byte consumed.  If the desired item could not
 *                               be consumed, out_end will be set to the value of in_buf.  If the
 *                               buffer is fully consumed, out_end will be set to one beyond beyond
 *                               the end of the buffer.
 * \param[out]    out_found      true if at least one byte could be consumed, or false otherwise.
 *                               nullptr is a valid value, and is a signal that the caller has no
 *                               interest in receiving the value through the parameter list (it is
 *                               still provided as a return value from the function).
 *
 * \returns                      true if at least one byte could be consumed, or false otherwise (mirror
 *                               of out_found).
 *
 * \reentrancyandthreadsafety    Not evaluated.
 *
 * \errorsandexceptions          Out of memory is a possible exception.
 */
bool LgPrdpBu8ParseBlob(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found)
{
   bool rv_found = false;
      //Value that will be returned to caller, both through the parameter list
      //and through *out_found.
   size_t nelem = in_buf.Nelem();
      //Number of bytes in the passed in_buf.
   size_t i;
      //Index of byte from buffer being examined.

   if (in_start >= nelem)
   {
      //The start index is one past the buffer (buffer exhausted), or even larger (invalid
      //start value).  In either case, the return value is false and out_end will be set
      //to one past the end of the buffer.
      out_end = nelem;
      rv_found = false;
   }
   else
   {
      //Possible to parse.
      i = in_start;

      //Go while have valid characters and buffer.
      while ((i < nelem) && (LgCppDd_CharfIsLetterDigitOrUnderscore(in_buf[i])))
      {
         i++;
      }

      if (i != in_start)
      {
         //We able to consume at least one character.
         out_end = i;
         rv_found = true;
      }
      else
      {
         //Were not able to consume anything.
         out_end = in_start;
         rv_found = false;
      }
   }

   if (out_found)
      *out_found = rv_found;

   return rv_found;
}

//End of lg_parse_rdp_buf_uint8.cpp
