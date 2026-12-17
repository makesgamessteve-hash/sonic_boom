#include "utest.h"
#include "core/vfs.h"
#include <SDL3/SDL.h>

UTEST(vfs, safe_paths) {
    ASSERT_TRUE(sb_vfs_is_safe("scripts/main.lua"));
    ASSERT_TRUE(sb_vfs_is_safe("a/..b/c"));
    ASSERT_TRUE(sb_vfs_is_safe("a/b.."));
    ASSERT_FALSE(sb_vfs_is_safe(NULL));
    ASSERT_FALSE(sb_vfs_is_safe(""));
    ASSERT_FALSE(sb_vfs_is_safe("/etc/passwd"));
    ASSERT_FALSE(sb_vfs_is_safe("\\server\\x"));
    ASSERT_FALSE(sb_vfs_is_safe("C:/x"));
    ASSERT_FALSE(sb_vfs_is_safe(".."));
    ASSERT_FALSE(sb_vfs_is_safe("../x"));
    ASSERT_FALSE(sb_vfs_is_safe("a/../../x"));
    ASSERT_FALSE(sb_vfs_is_safe("a\\..\\x"));
}

UTEST(vfs, override_and_read) {
    ASSERT_TRUE(sb_vfs_init(SB_SOURCE_DATA "/"));
    ASSERT_STREQ(SB_SOURCE_DATA, sb_vfs_root());
    size_t len = 0;
    char *src = sb_vfs_read("scripts/main.lua", &len);
    ASSERT_TRUE(src != NULL);
    ASSERT_TRUE(len > 0);
    ASSERT_EQ(0, (int)src[len]);
    SDL_free(src);
    ASSERT_TRUE(sb_vfs_mtime("scripts/main.lua") > 0);
    ASSERT_EQ(-1, (int)sb_vfs_mtime("scripts/missing.lua"));
    ASSERT_EQ(-1, (int)sb_vfs_mtime("../x"));
    ASSERT_TRUE(sb_vfs_read("missing.txt", &len) == NULL);
    ASSERT_TRUE(sb_vfs_read("../x", &len) == NULL);
    char *p = sb_vfs_path("a/b");
    ASSERT_STREQ(SB_SOURCE_DATA "/a/b", p);
    SDL_free(p);
    sb_vfs_shutdown();
    ASSERT_TRUE(sb_vfs_root() == NULL);
    ASSERT_TRUE(sb_vfs_path("a") == NULL);
}

UTEST(vfs, missing_folders) {
    ASSERT_FALSE(sb_vfs_init(SB_SOURCE_DATA "/does-not-exist"));
    ASSERT_FALSE(sb_vfs_init(SB_SOURCE_DATA "/scripts/main.lua"));
    /* default: <exe dir>/data. The unit test binary has no data folder next to it. */
    ASSERT_FALSE(sb_vfs_init(NULL));
    sb_vfs_shutdown();
}
