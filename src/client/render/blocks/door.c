#include "internal.h"

#include "../../../block/registry/registry_internal.h"
#include "../../../entity/player/tick_math_internal.h"

/* Actual LE.e(I)I. This is the old packed open/direction scheme, shared by
 * both halves; there is no separately interpreted upper-half hinge field. */
static bool direction(mc_cv_context *c, int32_t metadata, unsigned int pc, int32_t *out) {
    mc_cv_pc(c, pc);
    if (!mc_cv_push_source(c, "le", "e", "(I)I"))
        return false;
    *out = (metadata & 4) == 0 ? mc_java_i32_sub(metadata, 1) & 3 : metadata & 3;
    mc_cv_pc(c, (metadata & 4) == 0 ? 11 : 15);
    mc_cv_pop(c);
    return true;
}

static bool bounds(mc_cv_context *c, mc_block *block, float x0, float y0, float z0, float x1,
                   float y1, float z1, unsigned int pc) {
    mc_cv_pc(c, pc);
    if (mc_block_render_bounds(block, x0, y0, z0, x1, y1, z1) != MC_REGISTRY_OK)
        return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_INVALID_PHASE, "actual Door bounds storage",
                          pc, true);
    return true;
}

/* Entered LE.a(XP,III)V. Read the actual captured XP argument once before
 * entering LE.e and LE.d. LE.d first resets all six bounds, then narrows one
 * axis. Keep that first source store if a later reached operation fails. */
bool mc_cv_door_bounds(mc_cv_context *c, mc_block *block, const void *xp, int32_t x, int32_t y,
                       int32_t z) {
    int32_t metadata, d;
    if (!mc_cv_metadata_bound(c, xp, x, y, z, 7, &metadata) || !direction(c, metadata, 12, &d))
        return false;
    mc_cv_pc(c, 15);
    if (!mc_cv_push_source(c, "le", "d", "(I)V") || !bounds(c, block, 0, 0, 0, 1, 2, 1, 10))
        return false;
    const float thickness = .1875f;
    if (d == 0 && !bounds(c, block, 0, 0, 0, 1, 1, thickness, 24))
        return false;
    if (d == 1) {
        if (!mc_cv_fp(c, 35) || !bounds(c, block, at_fsub(1, thickness), 0, 0, 1, 1, 1, 41))
            return false;
    }
    if (d == 2) {
        if (!mc_cv_fp(c, 54) || !bounds(c, block, 0, 0, at_fsub(1, thickness), 1, 1, 1, 58))
            return false;
    }
    if (d == 3 && !bounds(c, block, 0, 0, 0, thickness, 1, 1, 73))
        return false;
    mc_cv_pc(c, 76);
    mc_cv_pop(c);
    mc_cv_pc(c, 18);
    return true;
}

/* Entered LE.a(II)I, reached through the inherited UU.a(XP,IIII)I. The sign
 * is observable: CV.p converts it to the side-face mirror store. */
bool mc_cv_door_texture_metadata(mc_cv_context *c, const mc_block *block, int32_t side,
                                 int32_t metadata, int32_t *out) {
    const mc_block_fields *fields;
    if (side == 0 || side == 1) {
        if (!mc_cv_fields(c, block, 10, &fields))
            return false;
        *out = fields->bm;
        mc_cv_pc(c, 13);
        return true;
    }
    int32_t d;
    if (!direction(c, metadata, 16, &d))
        return false;
    if ((d == 0 || d == 2) != (side <= 3)) {
        if (!mc_cv_fields(c, block, 49, &fields))
            return false;
        *out = fields->bm;
        mc_cv_pc(c, 52);
        return true;
    }
    int32_t flip = mc_java_i32_add(d / 2, (side & 1) ^ d);
    flip = mc_java_i32_add(flip, (metadata & 4) / 4);
    if (!mc_cv_fields(c, block, 75, &fields))
        return false;
    int32_t texture = mc_java_i32_sub(fields->bm, (metadata & 8) * 2);
    if ((flip & 1) != 0)
        texture = mc_java_i32_sub(0, texture);
    *out = texture;
    mc_cv_pc(c, 101);
    return true;
}

/* Actual CV.p(Block,III). All six faces are emitted, regardless of adjacent
 * opacity. Each face still samples its neighbor before an inset bound or
 * emission replaces that brightness. The caller owns the NW batch. */
bool mc_cv_door(mc_cv_context *c, const mc_block *block, int32_t x, int32_t y, int32_t z,
                bool *out) {
    if (!mc_cv_nw(c, 0))
        return false;
    mc_client_tessellator *const nw = c->tessellator;
    if (block != NULL && block->kind != MC_BLOCK_DOOR) {
        c->exception_class = "java/lang/ClassCastException";
        return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_GRAPHICS_FAILED,
                          "actual Door render checkcast", 6, false);
    }
    float own;
    if (!mc_cv_brightness(c, block, x, y, z, 38, &own))
        return false;
    static const int32_t offset[6][3] = {{0, -1, 0}, {0, 1, 0},  {0, 0, -1},
                                         {0, 0, 1},  {-1, 0, 0}, {1, 0, 0}};
    static const unsigned int brightness_pc[6] = {54, 146, 238, 354, 470, 586};
    static const unsigned int bounds_pc[6] = {61, 153, 245, 361, 477, 593};
    static const unsigned int static_pc[6] = {73, 165, 257, 373, 489, 605};
    static const unsigned int id_pc[6] = {77, 169, 261, 377, 493, 609};
    static const unsigned int array_pc[6] = {80, 172, 264, 380, 496, 612};
    static const unsigned int multiply_pc[6] = {93, 185, 277, 393, 509, 625};
    static const unsigned int color_pc[6] = {104, 196, 288, 404, 520, 636};
    static const unsigned int texture_pc[6] = {126, 218, 301, 417, 533, 649};
    static const unsigned int face_pc[6] = {129, 221, 332, 448, 564, 680};
    static const unsigned int mirror_pc[6] = {0, 0, 313, 429, 545, 661};
    static const unsigned int reset_pc[6] = {0, 0, 340, 456, 572, 688};
    static const float shade[6] = {.5f, 1, .8f, .8f, .6f, .6f};
    for (int32_t side = 0; side < 6; ++side) {
        float light;
        const mc_block_fields *fields;
        if (!mc_cv_brightness(c, block, mc_java_i32_add(x, offset[side][0]),
                              mc_java_i32_add(y, offset[side][1]),
                              mc_java_i32_add(z, offset[side][2]), brightness_pc[side], &light) ||
            !mc_cv_fields(c, block, bounds_pc[side], &fields))
            return false;
        const double edge = side == 0   ? fields->bt
                            : side == 1 ? fields->bw
                            : side == 2 ? fields->bu
                            : side == 3 ? fields->bx
                            : side == 4 ? fields->bs
                                        : fields->bv;
        if ((side & 1) == 0 ? edge > 0 : edge < 1)
            light = own;
        if (!mc_cv_block_statics(c, static_pc[side]))
            return false;
        const int32_t *const emission = c->registry->blocks.s;
        if (!mc_cv_fields(c, block, id_pc[side], &fields))
            return false;
        if (emission == NULL)
            return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
                              "actual Door uu.s emission array", array_pc[side], false);
        if (fields->bn < 0 || fields->bn >= 256) {
            c->failure.registry = (mc_registry_error){.status = MC_REGISTRY_INDEX_OUT_OF_RANGE,
                                                      .block_id = fields->bn};
            return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_GRAPHICS_FAILED,
                              "actual Door uu.s emission index", array_pc[side], false);
        }
        if (emission[fields->bn] > 0)
            light = 1;
        if (!mc_cv_fp(c, multiply_pc[side]))
            return false;
        c->tessellator = nw;
        if (!mc_cv_color(c, at_fmul(shade[side], light), at_fmul(shade[side], light),
                         at_fmul(shade[side], light), color_pc[side]))
            return false;
        int32_t texture;
        if (!mc_cv_texture(c, block, x, y, z, side, texture_pc[side], &texture))
            return false;
        if (side >= 2 && texture < 0) {
            c->fields->e = true;
            mc_cv_store(c, mirror_pc[side]);
            texture = mc_java_i32_sub(0, texture);
        }
        if (!mc_cv_face(c, side, block, x, y, z, texture, face_pc[side]))
            return false;
        if (side >= 2) {
            c->fields->e = false;
            mc_cv_store(c, reset_pc[side]);
        }
    }
    mc_cv_pc(c, 693);
    *out = true;
    return true;
}
