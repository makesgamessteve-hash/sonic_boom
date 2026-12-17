#include "utest.h"
#include "render/math3d.h"
#include "render/mesh.h"

static void expect_point(int *utest_result, sb_vec3 p, float x, float y, float z) {
    ASSERT_NEAR(x, p.x, 1e-4f);
    ASSERT_NEAR(y, p.y, 1e-4f);
    ASSERT_NEAR(z, p.z, 1e-4f);
}
#define EXPECT_POINT(p, x, y, z) expect_point(utest_result, p, x, y, z)

UTEST(math3d, transforms_and_inverse) {
    sb_mat4 t = sb_mat4_trs(sb_v3(1, 2, 3), 3.14159265f / 2, sb_v3(2, 2, 2));
    /* yaw 90 degrees turns -Z (forward) into +X (right) */
    EXPECT_POINT(sb_mat4_mul_point(t, sb_v3(0, 0, -1)), 3, 2, 3);
    sb_mat4 back = sb_mat4_mul(sb_mat4_inverse(t), t);
    sb_mat4 id = sb_mat4_identity();
    for (int i = 0; i < 16; i++) ASSERT_NEAR(id.m[i], back.m[i], 1e-5f);
    sb_vec3 f = sb_forward(0, 0);
    EXPECT_POINT(f, 0, 0, -1);
    EXPECT_POINT(sb_forward(0, 3.14159265f / 2), 0, 1, 0);
    EXPECT_POINT(sb_v3_norm(sb_v3(0, 0, 0)), 0, 0, 0);
    EXPECT_POINT(sb_v3_cross(sb_v3(1, 0, 0), sb_v3(0, 1, 0)), 0, 0, 1);
    /* singular matrix: inverse returns something without crashing */
    sb_mat4 zero = { { 0 } };
    (void)sb_mat4_inverse(zero);
}

UTEST(math3d, projections) {
    sb_mat4 view = sb_mat4_look_at(sb_v3(0, 0, 5), sb_v3(0, 0, 0), sb_v3(0, 1, 0));
    EXPECT_POINT(sb_mat4_mul_point(view, sb_v3(0, 0, 0)), 0, 0, -5);
    sb_mat4 proj = sb_mat4_perspective(1.5707963f, 1, 1, 100);
    EXPECT_POINT(sb_mat4_mul_point(proj, sb_v3(0, 0, -1)), 0, 0, -1); /* near plane -> -1 */
    ASSERT_NEAR(1.0f, sb_mat4_mul_point(proj, sb_v3(0, 0, -100)).z, 1e-4f);
    sb_mat4 o = sb_mat4_ortho(-2, 2, -1, 1, 0, 10);
    EXPECT_POINT(sb_mat4_mul_point(o, sb_v3(2, 1, -10)), 1, 1, 1);
}

UTEST(voxels, grid_bounds) {
    ASSERT_TRUE(sb_voxels_new(0, 4, 4) == NULL);
    sb_voxels *v = sb_voxels_new(4, 4, 4);
    sb_voxels_set(v, 9, 0, 0, 3); /* outside: ignored */
    ASSERT_EQ(0, sb_voxels_get(v, 9, 0, 0));
    ASSERT_EQ(0, sb_voxels_get(v, -1, 0, 0));
    sb_voxels_fill(v, -5, -5, -5, 10, 0, 10, 2);
    ASSERT_EQ(2, sb_voxels_get(v, 3, 0, 3));
    ASSERT_EQ(0, sb_voxels_get(v, 3, 1, 3));
    sb_voxels_free(v);
    sb_voxels_free(NULL);
}

UTEST(voxels, greedy_mesh_merges_faces) {
    sb_material pal[256] = { { 0 } };
    pal[1] = (sb_material){ 200, 100, 50, 0, 200 };
    pal[2] = (sb_material){ 10, 20, 30, 255, 10 };
    sb_voxels *v = sb_voxels_new(8, 8, 8);
    sb_meshbuf b = { 0 };
    sb_voxels_mesh(v, pal, 1, &b);
    ASSERT_EQ(0, b.vcount); /* empty grid: nothing */

    sb_voxels_fill(v, 0, 0, 0, 7, 0, 7, 1); /* one flat 8x1x8 slab: 6 merged quads */
    sb_voxels_mesh(v, pal, 0.5f, &b);
    ASSERT_EQ(24, b.vcount);
    ASSERT_EQ(36, b.icount);
    ASSERT_NEAR(4.0f, b.bmax[0], 1e-5f);
    ASSERT_NEAR(0.5f, b.bmax[1], 1e-5f);
    ASSERT_EQ(200, b.v[0].col[0]);
    sb_meshbuf_free(&b);

    /* a different color on top splits the top face; the block occludes the slab's corners (AO < 255) */
    sb_voxels_set(v, 3, 1, 3, 2);
    sb_voxels_mesh(v, pal, 1, &b);
    ASSERT_GT(b.vcount, 24);
    int dark = 0, glow = 0;
    for (int i = 0; i < b.vcount; i++) {
        if (b.v[i].col[3] < 255) dark++;
        if (b.v[i].mat[0] == 255) glow++;
    }
    ASSERT_GT(dark, 0);
    ASSERT_EQ(20, glow); /* 5 visible faces of the glowing cube */
    sb_meshbuf_free(&b);
    sb_voxels_free(v);
}

UTEST(mesh, box) {
    sb_meshbuf b = { 0 };
    float lo[3] = { -1, 0, -1 }, hi[3] = { 1, 2, 1 };
    sb_meshbuf_box(&b, lo, hi, (sb_material){ 1, 2, 3, 0, 128 });
    sb_meshbuf_box(&b, lo, hi, (sb_material){ 1, 2, 3, 0, 128 }); /* forces a buffer grow */
    ASSERT_EQ(48, b.vcount);
    ASSERT_EQ(72, b.icount);
    ASSERT_NEAR(2.0f, b.bmax[1], 1e-6f);
    ASSERT_NEAR(-1.0f, b.bmin[0], 1e-6f);
    sb_meshbuf_free(&b);
}
