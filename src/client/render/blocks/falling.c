#include "internal.h"

#include "../../../entity/player/tick_math_internal.h"
#include "../../render_engine/nw.h"

static bool falling_nw(mc_cv_context *c, bool ok, unsigned int pc) {
    mc_cv_pc(c, pc);
    if (ok)
        return true;
    c->failure.child = c->failure.graphics.site;
    return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_GRAPHICS_FAILED, c->failure.graphics.operation, pc,
                      c->failure.graphics.native_policy);
}

/* Actual CV.a(Block,World,III), through the point immediately before its
 * final NW.a429. The full body below always completes that same real draw. */
static bool falling_prepare(mc_cv_context *c, const mc_block *block, mc_world_runtime *world,
                            int32_t x, int32_t y, int32_t z) {
    if (!mc_cv_push(c, "a", "(Luu;Lfd;III)V") || !mc_cv_nw(c, 15))
        return false;
    mc_client_tessellator *const nw = c->tessellator;
    if (!falling_nw(c, mc_client_nw_begin_quads(nw, mc_cv_graphics_error_for_call(c)), 22))
        return false;
    float center;
    if (!mc_cv_brightness_bound(c, block, world, x, y, z, 32, &center))
        return false;
    static const int32_t offset[6][3] = {{0, -1, 0}, {0, 1, 0},  {0, 0, -1},
                                         {0, 0, 1},  {-1, 0, 0}, {1, 0, 0}};
    static const unsigned int brightness_pc[6] = {46, 111, 176, 241, 306, 371};
    static const unsigned int compare_pc[6] = {55, 120, 185, 250, 315, 380};
    static const unsigned int color_pc[6] = {80, 145, 210, 275, 340, 405};
    static const unsigned int texture_pc[6] = {96, 161, 226, 291, 356, 421};
    static const unsigned int face_pc[6] = {99, 164, 229, 294, 359, 424};
    static const float shade[6] = {.5f, 1, .8f, .8f, .6f, .6f};
    for (int32_t side = 0; side < 6; ++side) {
        float brightness;
        if (!mc_cv_brightness_bound(c, block, world, mc_java_i32_add(x, offset[side][0]),
                                    mc_java_i32_add(y, offset[side][1]),
                                    mc_java_i32_add(z, offset[side][2]), brightness_pc[side],
                                    &brightness) ||
            !mc_cv_fp(c, compare_pc[side]))
            return false;
        /* fcmpg/ifge: either NaN leaves the neighbor local unchanged. */
        if (brightness < center)
            brightness = center;
        c->tessellator = nw;
        if (!mc_cv_color(c, at_fmul(shade[side], brightness), at_fmul(shade[side], brightness),
                         at_fmul(shade[side], brightness), color_pc[side]))
            return false;
        int32_t texture;
        if (!mc_cv_side_texture(c, block, side, texture_pc[side], &texture) ||
            !mc_cv_face(c, side, block, -.5, -.5, -.5, texture, face_pc[side]))
            return false;
    }
    c->tessellator = nw;
    mc_cv_pc(c, 427);
    return true;
}

bool mc_cv_falling_draw(mc_cv_context *c, const mc_block *block, mc_world_runtime *world, int32_t x,
                        int32_t y, int32_t z) {
    if (!falling_prepare(c, block, world, x, y, z) ||
        !falling_nw(c,
                    mc_client_nw_draw(c->tessellator, c->display, mc_cv_graphics_error_for_call(c)),
                    429))
        return false;
    mc_cv_pc(c, 432);
    c->returned = true;
    mc_cv_pop(c);
    return true;
}
