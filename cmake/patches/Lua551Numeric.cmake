# SPDX-License-Identifier: MIT
# Lua edits: Copyright (c) 1994-2026 Lua.org, PUC-Rio.
# Source provenance and license: LICENSES/Lua-NOTICES.txt.

function(hacker_elite_patch_lua directory)
    # https://github.com/lua/lua/commit/e8533201cd2448d668c9b64758fc44205544b27f
    file(SHA256 "${directory}/src/lvm.c" actual)
    if(actual STREQUAL "632ca1fc6400301e3b11195d4830e948e6b4a50b6262187307eb8afe1f769c22")
        file(READ "${directory}/src/lvm.c" content)
        string(REPLACE [=[      if (step < 0) return 1;  /* initial value must be less than it */
      *p = LUA_MAXINTEGER;  /* truncate */
    }
    else {  /* it is less than min integer */
      if (step > 0) return 1;  /* initial value must be greater than it */
      *p = LUA_MININTEGER;  /* truncate */
    }
  }
  return (step > 0 ? init > *p : init < *p);  /* not to run? */
}
]=] [=[      if (step < 0) return 1;  /* initial value must be less than it */
      *p = LUA_MAXINTEGER;  /* truncate */
    }
    else if (luai_numgt(0, flim)) {  /* if it is negative, it is too small */
      if (step > 0) return 1;  /* initial value must be greater than it */
      *p = LUA_MININTEGER;  /* truncate */
    }
    else return 1;  /* limit is NaN (neither 0 nor positive nor negative) */
  }
  return (step > 0 ? init > *p : init < *p);  /* not to run? */
}
]=] content "${content}")
        string(REPLACE [=[      luaG_forerror(L, pinit, "initial value");
    if (step == 0)
      luaG_runerror(L, "'for' step is zero");
    if (luai_numlt(0, step) ? luai_numlt(limit, init)
                            : luai_numlt(init, limit))
      return 1;  /* skip the loop */
    else {
      /* make sure all values are floats */
]=] [=[      luaG_forerror(L, pinit, "initial value");
    if (step == 0)
      luaG_runerror(L, "'for' step is zero");
    if (!(luai_numge(0, step) ? luai_numge(init, limit)
                              : luai_numge(limit, init)))
      return 1;  /* skip the loop */
    else {
      /* make sure all values are floats */
]=] content "${content}")
        string(SHA256 patched "${content}")
        if(NOT patched STREQUAL "7b055ea5535e81dee3cb4556eea8bae3a4198cd76f85dcc0af194eace2e0868d")
            message(FATAL_ERROR "Lua numeric patch produced unexpected source bytes")
        endif()
        file(WRITE "${directory}/src/lvm.c" "${content}")
    elseif(NOT actual STREQUAL "7b055ea5535e81dee3cb4556eea8bae3a4198cd76f85dcc0af194eace2e0868d")
        message(FATAL_ERROR "Unexpected Lua lvm.c; use the pinned release and reviewed patches")
    endif()

    # https://github.com/lua/lua/commit/b35736b9d71182bae67492af2a387b3f6e89fd05
    file(SHA256 "${directory}/src/lcode.c" actual)
    if(actual STREQUAL "9ad73605143555e094f00bd87b0dadb3002c440e7ed743bdd09637e73466cbb6")
        file(READ "${directory}/src/lcode.c" content)
        string(REPLACE [=[
/* Try to code a binary operator negating its second operand.
** For the metamethod, 2nd operand must keep its original value.
*/
static int finishbinexpneg (FuncState *fs, expdesc *e1, expdesc *e2,
                             OpCode op, int line, TMS event) {
  if (!isKint(e2))
    return 0;  /* not an integer constant */
  else {
    lua_Integer i2 = e2->u.ival;
    if (!(fitsC(i2) && fitsC(-i2)))
      return 0;  /* not in the proper range */
    else {  /* operating a small integer constant */
      int v2 = cast_int(i2);
      finishbinexpval(fs, e1, e2, op, int2sC(-v2), 0, line, OP_MMBINI, event);
]=] [=[
/* Try to code a binary operator negating its second operand.
** For the metamethod, 2nd operand must keep its original value.
** As a special case, avoid the optimization for (exp - 0), because
** (-0.0 - 0) is -0.0, while (-0.0 + 0) is +0.0.
*/
static int finishbinexpneg (FuncState *fs, expdesc *e1, expdesc *e2,
                            OpCode op, int line, TMS event) {
  if (!isKint(e2))
    return 0;  /* not an integer constant */
  else {
    lua_Integer i2 = e2->u.ival;
    if (!(fitsC(i2) && fitsC(-i2)))
      return 0;  /* not in the proper range */
    if (event == TM_SUB && i2 == 0)
      return 0;  /* do not optimize (exp - 0) */
    else {  /* operating a small integer constant */
      int v2 = cast_int(i2);
      finishbinexpval(fs, e1, e2, op, int2sC(-v2), 0, line, OP_MMBINI, event);
]=] content "${content}")
        string(SHA256 patched "${content}")
        if(NOT patched STREQUAL "79f5c2ac0d701adbb9f488e1bf2f443f6a189ab3cc98d552f4c4812a1569fe69")
            message(FATAL_ERROR "Lua numeric patch produced unexpected source bytes")
        endif()
        file(WRITE "${directory}/src/lcode.c" "${content}")
    elseif(NOT actual STREQUAL "79f5c2ac0d701adbb9f488e1bf2f443f6a189ab3cc98d552f4c4812a1569fe69")
        message(FATAL_ERROR "Unexpected Lua lcode.c; use the pinned release and reviewed patches")
    endif()

endfunction()
