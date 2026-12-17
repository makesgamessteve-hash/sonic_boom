#include "render/mesh.h"
#include <SDL3/SDL.h>

void sb_meshbuf_free(sb_meshbuf *b) {
    SDL_free(b->v);
    SDL_free(b->idx);
    SDL_zerop(b);
}

static void grow(void **p, int *cap, int need, size_t elem) {
    if (need <= *cap) return;
    int c = *cap ? *cap : 256;
    while (c < need) c *= 2;
    *p = SDL_realloc(*p, (size_t)c * elem);
    *cap = c;
}

void sb_meshbuf_quad(sb_meshbuf *b, const float p[4][3], const float n[3], sb_material m, const uint8_t ao[4]) {
    grow((void **)&b->v, &b->vcap, b->vcount + 4, sizeof(sb_vertex));
    grow((void **)&b->idx, &b->icap, b->icount + 6, sizeof(uint32_t));
    if (b->vcount == 0)
        for (int k = 0; k < 3; k++) { b->bmin[k] = p[0][k]; b->bmax[k] = p[0][k]; }
    uint32_t base = (uint32_t)b->vcount;
    for (int i = 0; i < 4; i++) {
        sb_vertex *v = &b->v[b->vcount++];
        for (int k = 0; k < 3; k++) {
            v->pos[k] = p[i][k];
            v->nrm[k] = (int8_t)(n[k] * 127.0f);
            if (p[i][k] < b->bmin[k]) b->bmin[k] = p[i][k];
            if (p[i][k] > b->bmax[k]) b->bmax[k] = p[i][k];
        }
        v->nrm[3] = 0;
        v->col[0] = m.r; v->col[1] = m.g; v->col[2] = m.b; v->col[3] = ao[i];
        v->mat[0] = m.emissive; v->mat[1] = m.roughness; v->mat[2] = 0; v->mat[3] = 0;
    }
    /* split along the diagonal with the brighter AO pair so occlusion interpolates without seams */
    bool flip = ao[0] + ao[2] < ao[1] + ao[3];
    static const uint32_t a[6] = { 0, 1, 2, 0, 2, 3 }, f[6] = { 0, 1, 3, 1, 2, 3 };
    for (int i = 0; i < 6; i++) b->idx[b->icount++] = base + (flip ? f[i] : a[i]);
}

void sb_meshbuf_box(sb_meshbuf *b, const float lo[3], const float hi[3], sb_material m) {
    static const uint8_t full[4] = { 255, 255, 255, 255 };
    /* for each axis and side: the 4 corners in CCW order seen from outside */
    for (int axis = 0; axis < 3; axis++) {
        int u = (axis + 1) % 3, w = (axis + 2) % 3;
        for (int side = 0; side < 2; side++) {
            float p[4][3], n[3] = { 0, 0, 0 };
            n[axis] = side ? 1.0f : -1.0f;
            float d = side ? hi[axis] : lo[axis];
            float us[4] = { lo[u], hi[u], hi[u], lo[u] }, ws[4] = { lo[w], lo[w], hi[w], hi[w] };
            for (int i = 0; i < 4; i++) {
                int j = side ? i : 3 - i;
                p[i][axis] = d; p[i][u] = us[j]; p[i][w] = ws[j];
            }
            sb_meshbuf_quad(b, (const float(*)[3])p, n, m, full);
        }
    }
}

sb_voxels *sb_voxels_new(int sx, int sy, int sz) {
    if (sx <= 0 || sy <= 0 || sz <= 0 || (long long)sx * sy * sz > 16 * 1024 * 1024) return NULL;
    sb_voxels *v = SDL_malloc(sizeof *v);
    v->sx = sx; v->sy = sy; v->sz = sz;
    v->cells = SDL_calloc((size_t)sx * sy * sz, 1);
    return v;
}

void sb_voxels_free(sb_voxels *v) {
    if (!v) return;
    SDL_free(v->cells);
    SDL_free(v);
}

static bool inside(const sb_voxels *v, int x, int y, int z) {
    return x >= 0 && y >= 0 && z >= 0 && x < v->sx && y < v->sy && z < v->sz;
}

uint8_t sb_voxels_get(const sb_voxels *v, int x, int y, int z) {
    return inside(v, x, y, z) ? v->cells[((size_t)z * v->sy + y) * v->sx + x] : 0;
}

void sb_voxels_set(sb_voxels *v, int x, int y, int z, uint8_t c) {
    if (inside(v, x, y, z)) v->cells[((size_t)z * v->sy + y) * v->sx + x] = c;
}

void sb_voxels_fill(sb_voxels *v, int x0, int y0, int z0, int x1, int y1, int z1, uint8_t c) {
    for (int z = SDL_max(z0, 0); z <= SDL_min(z1, v->sz - 1); z++)
        for (int y = SDL_max(y0, 0); y <= SDL_min(y1, v->sy - 1); y++)
            for (int x = SDL_max(x0, 0); x <= SDL_min(x1, v->sx - 1); x++)
                v->cells[((size_t)z * v->sy + y) * v->sx + x] = c;
}

/* Cell lookup in (axis, u, w) coordinates. */
static uint8_t at(const sb_voxels *v, int axis, int d, int u, int w) {
    int c[3];
    c[axis] = d; c[(axis + 1) % 3] = u; c[(axis + 2) % 3] = w;
    return sb_voxels_get(v, c[0], c[1], c[2]);
}

/* Classic voxel AO: number of occluding neighbours (0..3) -> brightness. */
static const uint8_t AO_LEVEL[4] = { 255, 185, 130, 90 };

void sb_voxels_mesh(const sb_voxels *v, const sb_material pal[256], float size, sb_meshbuf *out) {
    int dims[3] = { v->sx, v->sy, v->sz };
    for (int axis = 0; axis < 3; axis++) {
        int u = (axis + 1) % 3, w = (axis + 2) % 3, du = dims[u], dw = dims[w];
        uint32_t *mask = SDL_malloc(sizeof(uint32_t) * (size_t)du * dw);
        for (int side = 0; side < 2; side++) {
            int step = side ? 1 : -1;
            for (int d = 0; d < dims[axis]; d++) {
                /* mask key: palette index | four 2-bit corner AO codes | visible bit */
                for (int b = 0; b < dw; b++)
                    for (int a = 0; a < du; a++) {
                        uint8_t c = at(v, axis, d, a, b);
                        uint32_t key = 0;
                        if (c && !at(v, axis, d + step, a, b)) {
                            int n = d + step, ao[4];
                            static const int cu[4] = { -1, 1, 1, -1 }, cw[4] = { -1, -1, 1, 1 };
                            for (int k = 0; k < 4; k++) {
                                bool s1 = at(v, axis, n, a + cu[k], b) != 0;
                                bool s2 = at(v, axis, n, a, b + cw[k]) != 0;
                                bool cc = at(v, axis, n, a + cu[k], b + cw[k]) != 0;
                                ao[k] = s1 && s2 ? 3 : (int)s1 + (int)s2 + (int)cc;
                            }
                            key = c | (uint32_t)ao[0] << 8 | (uint32_t)ao[1] << 10 | (uint32_t)ao[2] << 12 |
                                  (uint32_t)ao[3] << 14 | 1u << 16;
                        }
                        mask[b * du + a] = key;
                    }
                /* greedy merge of equal keys into rectangles */
                for (int b = 0; b < dw; b++)
                    for (int a = 0; a < du;) {
                        uint32_t key = mask[b * du + a];
                        if (!key) { a++; continue; }
                        int wa = 1, hb = 1;
                        while (a + wa < du && mask[b * du + a + wa] == key) wa++;
                        for (bool ok = true; ok && b + hb < dw; hb += ok) {
                            for (int k = 0; k < wa; k++)
                                if (mask[(b + hb) * du + a + k] != key) { ok = false; break; }
                        }
                        for (int y = 0; y < hb; y++)
                            for (int x = 0; x < wa; x++) mask[(b + y) * du + a + x] = 0;
                        float p[4][3], n[3] = { 0, 0, 0 };
                        n[axis] = (float)step;
                        float plane = (float)(d + side) * size;
                        float us[4] = { (float)a, (float)(a + wa), (float)(a + wa), (float)a };
                        float ws[4] = { (float)b, (float)b, (float)(b + hb), (float)(b + hb) };
                        uint8_t ao[4];
                        for (int i = 0; i < 4; i++) {
                            int j = side ? i : 3 - i;
                            p[i][axis] = plane; p[i][u] = us[j] * size; p[i][w] = ws[j] * size;
                            ao[i] = AO_LEVEL[(key >> (8 + 2 * j)) & 3];
                        }
                        sb_meshbuf_quad(out, (const float(*)[3])p, n, pal[key & 0xff], ao);
                        a += wa;
                    }
            }
        }
        SDL_free(mask);
    }
}
