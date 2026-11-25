//--------------------------------------------------------------------------------------------------
//Header for functions to support recursive descent parsing operating on a Uint8
//buffer.
//--------------------------------------------------------------------------------------------------
//This file is part of LibGen, https://github.com/dtashley/LibGen, and is provided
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
//software to the public domain. We make this dedication for the benefit
//of the public at large and to the detriment of our heirs and
//successors. We intend this dedication to be an overt act of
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
#ifndef LG_CPP_DD_PARSE_RDP_BUF_UINT8_INCLUDED
#define LG_CPP_DD_PARSE_RDP_BUF_UINT8_INCLUDED

#include <cstdint>
#include <string>

#include "lg_cpp_dd_buf_uint8.hpp"

extern bool LgPrdpBu8ParseSpcTbNoEols(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool * out_found = nullptr);
extern bool LgPrdpBu8ParseSingleEolAnyPfm(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr, size_t* io_linenum = nullptr, size_t* io_colnum = nullptr);
extern bool LgPrdpBu8ParseCppComment(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseComma(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseColon(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseCurlyBraceLeft(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseCurlyBraceRight(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseSquareBracketLeft(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseSquareBracketRight(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseStdIdentifier(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseDoubleQuotedString(const LgBufUint8& in_buf,
                                             size_t in_start,
                                             size_t& out_end,
                                             std::string& out_dq_string,
                                             bool* out_found = nullptr);
extern bool LgPrdpBu8Parse32BitSignedInteger(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr, int32_t* out_int32 = nullptr);
extern bool LgPrdpBu8ParseIntegerBlob(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);
extern bool LgPrdpBu8ParseBlob(const LgBufUint8& in_buf, size_t in_start, size_t& out_end, bool* out_found = nullptr);

#endif

//End of lg_cpp_dd_parse_rdp_buf_uint8.hpp.
