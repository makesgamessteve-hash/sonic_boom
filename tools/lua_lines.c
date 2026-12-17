/* Prints the executable line numbers of Lua source files, one "file:line" per line.
   Used by tools/coverage.py to compute Lua line coverage. */
#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"
#include "lobject.h"
#include "lfunc.h"
#include "ldebug.h"
#include "lopcodes.h"

static void walk(const char *file, const Proto *p) {
    for (int pc = 0; pc < p->sizecode; pc++) {
        if (GET_OPCODE(p->code[pc]) == OP_VARARGPREP) continue; /* never fires a line hook */
        printf("%s:%d\n", file, luaG_getfuncline(p, pc));
    }
    for (int i = 0; i < p->sizep; i++) walk(file, p->p[i]);
}

int main(int argc, char **argv) {
    lua_State *L = luaL_newstate();
    int rc = 0;
    for (int i = 1; i < argc; i++) {
        if (luaL_loadfile(L, argv[i]) != LUA_OK) {
            fprintf(stderr, "%s\n", lua_tostring(L, -1));
            rc = 1;
        } else {
            walk(argv[i], getproto(s2v(L->top.p - 1)));
        }
        lua_settop(L, 0);
    }
    lua_close(L);
    return rc;
}
