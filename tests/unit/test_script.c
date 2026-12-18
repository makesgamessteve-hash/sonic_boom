#include "utest.h"
#include "core/vfs.h"
#include "script/script.h"
#include <SDL3/SDL.h>

void sb_api_core_register(void);

static int run(const char *code) {
    lua_State *L = sb_script_L();
    if (luaL_loadstring(L, code) != LUA_OK) return -1;
    if (!sb_script_pcall(0, 1)) return -2;
    int v = (int)lua_tointeger(L, -1);
    lua_pop(L, 1);
    return v;
}

UTEST(script, sandbox_and_require) {
    ASSERT_TRUE(sb_vfs_init(SB_FIXTURES "/data"));
    ASSERT_TRUE(sb_script_init(NULL));
    sb_api_core_register();
    ASSERT_EQ(1, run("return io == nil and os.execute == nil and loadfile == nil and 1 or 0"));
    ASSERT_EQ(42, run("return require('mod.answer')"));
    ASSERT_EQ(-2, run("return require('nope')"));
    ASSERT_TRUE(strstr(sb_script_last_error(), "scripts/nope.lua") != NULL);
    ASSERT_EQ(-2, run("return require('broken')"));
    ASSERT_TRUE(strstr(sb_script_last_error(), "broken.lua") != NULL);
    ASSERT_EQ(-2, run("error('boom')"));
    ASSERT_TRUE(strstr(sb_script_last_error(), "boom") != NULL);
    ASSERT_TRUE(strstr(sb_script_last_error(), "stack traceback") != NULL);
    sb_script_shutdown();
    sb_script_shutdown(); /* idempotent */
    sb_vfs_shutdown();
}

UTEST(script, load_and_register) {
    ASSERT_TRUE(sb_vfs_init(SB_FIXTURES "/data"));
    ASSERT_TRUE(sb_script_init(NULL));
    sb_api_core_register();
    ASSERT_TRUE(sb_script_load("scripts/mod/answer.lua"));
    lua_pop(sb_script_L(), 1);
    ASSERT_FALSE(sb_script_load("scripts/missing.lua"));
    ASSERT_FALSE(sb_script_load("scripts/broken.lua"));
    static const luaL_Reg none[] = { { NULL, NULL } };
    sb_script_register("extra", none);
    sb_script_register("extra", none); /* reuses the existing table */
    ASSERT_EQ(1, run("return type(sb.extra) == 'table' and 1 or 0"));
    ASSERT_EQ(1, run("sb.log('hello', 1, true, nil); return 1"));
    ASSERT_EQ(1, run("return sb.read('scripts/mod/answer.lua'):find('return x') and 1 or 0"));
    ASSERT_EQ(1, run("local s, e = sb.read('../x'); return (s == nil and e:find('cannot read')) and 1 or 0"));
    ASSERT_EQ(1, run("return (sb.exists('scripts/broken.lua') and not sb.exists('x')) and 1 or 0"));
    ASSERT_EQ(1, run("return (type(sb.platform()) == 'string' and sb.time() >= 0 and sb.version) and 1 or 0"));
    sb_script_add_search_dir(SB_FIXTURES "/lua");
    ASSERT_EQ(7, run("return require('plain')"));
    sb_script_shutdown();
    sb_vfs_shutdown();
}

UTEST(script, coverage_file) {
    const char *out = SB_BINARY_DIR "/unit_cov.info";
    ASSERT_TRUE(sb_vfs_init(SB_FIXTURES "/data"));
    ASSERT_TRUE(sb_script_init(out));
    ASSERT_EQ(42, run("return require('mod.answer')"));
    ASSERT_EQ(42, run("return require('mod.answer')"));
    sb_script_shutdown();
    size_t len;
    char *txt = SDL_LoadFile(out, &len);
    ASSERT_TRUE(txt != NULL);
    ASSERT_TRUE(strstr(txt, "SF:scripts/mod/answer.lua") != NULL);
    ASSERT_TRUE(strstr(txt, "DA:2,1") != NULL);
    ASSERT_TRUE(strstr(txt, "end_of_record") != NULL);
    SDL_free(txt);
    /* unwritable path: logged, not fatal */
    ASSERT_TRUE(sb_script_init(SB_BINARY_DIR "/no/such/dir/cov.info"));
    sb_script_shutdown();
    sb_vfs_shutdown();
}

UTEST(script, instruction_limit) {
    ASSERT_TRUE(sb_script_init(NULL));
    ASSERT_EQ(7, run("local ok, v = sb.limit(function() return 7 end, 1000); return ok and v"));
    ASSERT_EQ(1, run("local ok, e = sb.limit(function() while true do end end, 100000)\n"
                     "return (not ok and e:find('instruction limit')) and 1 or 0"));
    ASSERT_EQ(1, run("local ok, e = sb.limit(function() error('bad') end, 1000)\n"
                     "return (not ok and e:find('bad')) and 1 or 0"));
    ASSERT_EQ(1, run("local ok, e = sb.limit(function() coroutine.yield() end, 1000)\n"
                     "return (not ok and e:find('yield')) and 1 or 0"));
    ASSERT_EQ(-2, run("sb.limit(function() end, 0)"));
    sb_script_shutdown();
}
