#ifndef SB_MESH_H
#define SB_MESH_H
#include <stdint.h>
#include <stdbool.h>

/* 24-byte vertex: position, normal, color (alpha = ambient occlusion), material (emissive, roughness). */
typedef struct {
    float pos[3];
    int8_t nrm[4];
    uint8_t col[4];
    uint8_t mat[4];
} sb_vertex;

/* CPU-side mesh under construction. */
typedef struct {
    sb_vertex *v;
    uint32_t *idx;
    int vcount, vcap, icount, icap;
    float bmin[3], bmax[3];
} sb_meshbuf;

/* Palette entry for voxels and simple shapes. */
typedef struct { uint8_t r, g, b, emissive, roughness; } sb_material;

void sb_meshbuf_free(sb_meshbuf *b);
/* Adds a quad (4 corners in counter-clockwise order seen from outside) with per-corner AO 0..255. */
void sb_meshbuf_quad(sb_meshbuf *b, const float p[4][3], const float n[3], sb_material m, const uint8_t ao[4]);
void sb_meshbuf_box(sb_meshbuf *b, const float lo[3], const float hi[3], sb_material m);

/* Dense voxel grid; cell value 0 is empty, otherwise a palette index. */
typedef struct { int sx, sy, sz; uint8_t *cells; } sb_voxels;

sb_voxels *sb_voxels_new(int sx, int sy, int sz);
void sb_voxels_free(sb_voxels *v);
uint8_t sb_voxels_get(const sb_voxels *v, int x, int y, int z); /* 0 outside the grid */
void sb_voxels_set(sb_voxels *v, int x, int y, int z, uint8_t c);
void sb_voxels_fill(sb_voxels *v, int x0, int y0, int z0, int x1, int y1, int z1, uint8_t c);
/* Greedy-meshes the visible faces with per-vertex ambient occlusion. size = edge length of one voxel. */
void sb_voxels_mesh(const sb_voxels *v, const sb_material palette[256], float size, sb_meshbuf *out);

#endif
