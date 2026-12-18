#include "utest.h"
#include "core/args.h"

#define PARSE(...) do { char *argv[] = { "sb", __VA_ARGS__ }; \
    ok = sb_args_parse(&a, (int)(sizeof argv / sizeof argv[0]), argv, err, sizeof err); } while (0)

UTEST(args, defaults) {
    sb_args a; char err[128]; char *argv[] = { "sb" };
    ASSERT_TRUE(sb_args_parse(&a, 1, argv, err, sizeof err));
    ASSERT_EQ(1280, a.width); ASSERT_EQ(720, a.height);
    ASSERT_FALSE(a.headless); ASSERT_TRUE(a.data_dir == NULL); ASSERT_EQ(0, a.frames);
}

UTEST(args, all_options) {
    sb_args a; char err[128]; bool ok;
    PARSE("--headless", "--audio", "--data", "d", "--run", "t.lua", "--lua-coverage", "c.info", "--frames", "5", "--size", "320x200",
          "--user", "u", "--screenshot", "s.png");
    ASSERT_TRUE(ok);
    ASSERT_STREQ("u", a.user_dir); ASSERT_STREQ("s.png", a.screenshot);
    ASSERT_TRUE(a.headless); ASSERT_TRUE(a.audio); ASSERT_STREQ("d", a.data_dir); ASSERT_STREQ("t.lua", a.run_script);
    ASSERT_STREQ("c.info", a.lua_coverage); ASSERT_EQ(5, a.frames);
    ASSERT_EQ(320, a.width); ASSERT_EQ(200, a.height);
}

UTEST(args, errors) {
    sb_args a; char err[128]; bool ok;
    PARSE("--bogus"); ASSERT_FALSE(ok); ASSERT_TRUE(strstr(err, "--bogus") != NULL);
    PARSE("--data"); ASSERT_FALSE(ok); ASSERT_TRUE(strstr(err, "needs a value") != NULL);
    PARSE("--run"); ASSERT_FALSE(ok);
    PARSE("--lua-coverage"); ASSERT_FALSE(ok);
    PARSE("--frames"); ASSERT_FALSE(ok);
    PARSE("--frames", "0"); ASSERT_FALSE(ok);
    PARSE("--size"); ASSERT_FALSE(ok);
    PARSE("--size", "abc"); ASSERT_FALSE(ok);
    PARSE("--size", "0x5"); ASSERT_FALSE(ok);
}
