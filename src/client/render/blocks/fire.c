
#include "internal.h"

#include "../../../block/registry/registry_internal.h"
#include "../../../entity/player/tick_math_internal.h"

typedef struct fire_uv {
    double left, right, top, bottom;
} fire_uv;

/* A strip slopes between two positions on one axis and spans an interval on
 * the other. Start and end follow the source winding, including its U order. */
typedef struct fire_strip {
    double upper, lower, start, end;
    bool runs_x;
} fire_strip;

static bool fire_vertex(mc_cv_context *c, const fire_strip *strip, const fire_uv *uv, double top,
                        double bottom, bool first_u_right, unsigned int vertex, unsigned int pc) {
    const bool upper = vertex == 0 || vertex == 3;
    const bool first = vertex < 2;
    const double along = first ? strip->start : strip->end;
    const double across = upper ? strip->upper : strip->lower;
    return mc_cv_vertex(
        c, strip->runs_x ? along : across, upper ? top : bottom, strip->runs_x ? across : along,
        first == first_u_right ? uv->right : uv->left, upper ? uv->top : uv->bottom, pc);
}

static bool fire_strip_face(mc_cv_context *c, const fire_strip *strip, const fire_uv *uv,
                            double top, double bottom, bool first_u_right,
                            const unsigned int sites[4]) {
    for (unsigned int i = 0; i < 4; ++i)
        if (!fire_vertex(c, strip, uv, top, bottom, first_u_right, i, sites[i]))
            return false;
    return true;
}

static fire_uv fire_tile(int32_t texture, bool next_row) {
    const float x = (float)((texture & 15) << 4);
    const int32_t y = texture & 240;
    const float bottom = at_fadd((float)y, 15.99f);
    return (fire_uv){at_widen(at_fdiv(x, 256.f)), at_widen(at_fdiv(at_fadd(x, 15.99f), 256.f)),
                     at_widen(at_fdiv((float)(y + (next_row ? 16 : 0)), 256.f)),
                     at_widen(at_fdiv(next_row ? at_fadd(bottom, 16.f) : bottom, 256.f))};
}

/* Each actual UU.as access precedes the XP read. YQ.c captures the
 * encouragement array, calls XP.a, then dereferences that captured array. */
static bool fire_neighbor(mc_cv_context *c, int32_t x, int32_t y, int32_t z, unsigned int load_pc,
                          unsigned int call_pc, bool *out) {
    mc_cv_pc(c, load_pc);
    const mc_block *fire;
    if (mc_registry_block_static_get(c->registry, "as", &fire, &c->failure.registry) !=
        MC_REGISTRY_OK)
        return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_GRAPHICS_FAILED, c->failure.registry.message,
                          load_pc, true);
    mc_cv_pc(c, call_pc);
    if (fire == NULL)
        return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
                          "actual Fire encouragement receiver", call_pc, false);
    if (fire->kind != MC_BLOCK_FIRE)
        return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT,
                          "actual Fire encouragement storage", call_pc, true);
    if (!mc_cv_push_source(c, "yq", "c", "(Lxp;III)Z"))
        return false;
    const int32_t *const encouragement = fire->subtype.yq.a;
    int32_t id;
    if (!mc_cv_block(c, x, y, z, 9, &id))
        return false;
    if (encouragement == NULL)
        return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
                          "actual Fire encouragement array", 14, false);
    if ((uint32_t)id >= MC_REGISTRY_BLOCK_SLOTS) {
        c->failure.registry =
            (mc_registry_error){.status = MC_REGISTRY_INDEX_OUT_OF_RANGE, .block_id = id};
        return mc_cv_fail(c, MC_CLIENT_RENDER_GLOBAL_GRAPHICS_FAILED,
                          "actual Fire encouragement array index", 14, false);
    }
    *out = encouragement[id] > 0;
    mc_cv_pc(c, 23);
    mc_cv_pop(c);
    return true;
}

static bool fire_supported(mc_cv_context *c, int32_t x, int32_t y, int32_t z, int32_t texture,
                           const fire_uv *first) {
    const double center_x = at_add(x, .5), center_z = at_add(z, .5);
    const double x1 = (double)mc_java_i32_add(x, 1), z1 = (double)mc_java_i32_add(z, 1);
    const double top = at_widen(at_fadd((float)y, 1.4f));
    const fire_strip strips[] = {
        {at_sub(center_x, .3), at_add(center_x, .2), z1, z, false},
        {at_add(center_x, .3), at_sub(center_x, .2), z, z1, false},
        {at_add(center_z, .3), at_sub(center_z, .2), x1, x, true},
        {at_sub(center_z, .3), at_add(center_z, .2), x, x1, true},
        {at_sub(center_x, .4), at_sub(center_x, .5), z, z1, false},
        {at_add(center_x, .4), at_add(center_x, .5), z1, z, false},
        {at_add(center_z, .4), at_add(center_z, .5), x, x1, true},
        {at_sub(center_z, .4), at_sub(center_z, .5), x1, x, true},
    };
    static const unsigned int sites[][4] = {
        {269, 289, 309, 331}, {353, 373, 393, 415}, {484, 503, 522, 543},  {564, 583, 602, 623},
        {745, 765, 785, 807}, {829, 849, 869, 891}, {954, 973, 992, 1013}, {1034, 1053, 1072, 1093},
    };
    const fire_uv next = fire_tile(texture, true);
    for (size_t i = 0; i < sizeof(strips) / sizeof(*strips); ++i) {
        const fire_uv *uv = i >= 2 && i < 6 ? &next : first;
        if (!fire_strip_face(c, &strips[i], uv, top, y, i < 4, sites[i]))
            return false;
    }
    return true;
}

static bool fire_attached_sides(mc_cv_context *c, int32_t x, int32_t y, int32_t z, int32_t texture,
                                const fire_uv *first) {
    const int32_t x1 = mc_java_i32_add(x, 1), z1 = mc_java_i32_add(z, 1);
    const int32_t parity = mc_java_i32_add(mc_java_i32_add(x, y), z);
    const int32_t reverse = mc_java_i32_add(mc_java_i32_add(x / 2, y / 2), z / 2);
    fire_uv uv = (parity & 1) != 0 ? fire_tile(texture, true) : *first;
    if ((reverse & 1) != 0) {
        const double old_left = uv.left;
        uv.left = uv.right;
        uv.right = old_left;
    }
    const double top = at_widen(at_fadd(at_fadd((float)y, 1.4f), .0625f));
    const double bottom = at_widen(at_fadd((float)y, .0625f));
    const fire_strip strips[] = {
        {at_widen(at_fadd((float)x, .2f)), x, z1, z, false},
        {at_widen(at_fsub((float)x1, .2f)), x1, z, z1, false},
        {at_widen(at_fadd((float)z, .2f)), z, x, x1, true},
        {at_widen(at_fsub((float)z1, .2f)), z1, x1, x, true},
    };

    static const struct {
        int32_t dx, dz;
        unsigned int load, call, vertex[8];
    } sites[] = {
        {-1, 0, 1197, 1210, {1242, 1268, 1294, 1323, 1352, 1378, 1404, 1433}},
        {1, 0, 1436, 1449, {1483, 1511, 1539, 1570, 1601, 1629, 1657, 1688}},
        {0, -1, 1691, 1704, {1736, 1762, 1788, 1817, 1846, 1872, 1898, 1927}},
        {0, 1, 1930, 1943, {1977, 2005, 2033, 2064, 2095, 2123, 2151, 2182}},
    };

    for (size_t i = 0; i < sizeof(sites) / sizeof(*sites); ++i) {
        bool burns;
        if (!fire_neighbor(c, mc_java_i32_add(x, sites[i].dx), y, mc_java_i32_add(z, sites[i].dz),
                           sites[i].load, sites[i].call, &burns))
            return false;
        if (!burns)
            continue;
        const bool first_u_right = (i & 1u) == 0;
        if (!fire_strip_face(c, &strips[i], &uv, top, bottom, first_u_right, sites[i].vertex))
            return false;
        for (unsigned int j = 0; j < 4; ++j)
            if (!fire_vertex(c, &strips[i], &uv, top, bottom, first_u_right, 3u - j,
                             sites[i].vertex[4u + j]))
                return false;
    }
    return true;
}

static bool fire_attached_above(mc_cv_context *c, int32_t x, int32_t y, int32_t z, int32_t texture,
                                const fire_uv *first) {
    const int32_t y1 = mc_java_i32_add(y, 1);
    bool burns;
    if (!fire_neighbor(c, x, y1, z, 2185, 2198, &burns))
        return false;
    if (!burns)
        return true;
    const double center_x = at_add(x, .5), center_z = at_add(z, .5);
    const double xmin = at_sub(center_x, .5), xmax = at_add(center_x, .5);
    const double zmin = at_sub(center_z, .5), zmax = at_add(center_z, .5);
    const double x1 = (double)mc_java_i32_add(x, 1), z1 = (double)mc_java_i32_add(z, 1);
    const double top = at_widen(at_fadd((float)y1, -.2f));
    const int32_t parity = mc_java_i32_add(mc_java_i32_add(x, y1), z);
    const bool runs_x = (parity & 1) != 0;
    const fire_strip strips[] = {
        runs_x ? (fire_strip){zmax, zmin, x, x1, true} : (fire_strip){xmin, xmax, z, z1, false},
        runs_x ? (fire_strip){zmin, zmax, x1, x, true} : (fire_strip){xmax, xmin, z1, z, false},
    };
    static const unsigned int sites[2][2][4] = {
        {{2383, 2403, 2423, 2445}, {2515, 2535, 2555, 2577}},
        {{2601, 2620, 2639, 2660}, {2729, 2748, 2767, 2788}},
    };
    const fire_uv next = fire_tile(texture, true);
    return fire_strip_face(c, &strips[0], first, top, y1, true, sites[runs_x][0]) &&
           fire_strip_face(c, &strips[1], &next, top, y1, true, sites[runs_x][1]);
}

/* Actual cv.f(Luu;III)Z. The Chunk compiler owns the open NW batch. */
bool mc_cv_fire(mc_cv_context *c, const mc_block *block, int32_t x, int32_t y, int32_t z,
                bool *out) {
    int32_t texture;
    if (!mc_cv_nw(c, 0) || !mc_cv_side_texture(c, block, 0, 7, &texture))
        return false;
    if (c->fields->d >= 0)
        texture = c->fields->d;
    float brightness;
    if (!mc_cv_brightness(c, block, x, y, z, 34, &brightness) ||
        !mc_cv_color(c, brightness, brightness, brightness, 47) || !mc_cv_fp(c, 72))
        return false;
    const fire_uv first = fire_tile(texture, false);

    const int32_t below = mc_java_i32_sub(y, 1);
    bool supported;
    if (!mc_cv_solid(c, x, below, z, 123, &supported) ||
        (!supported && !fire_neighbor(c, x, below, z, 131, 144, &supported)))
        return false;
    if (supported) {
        if (!fire_supported(c, x, y, z, texture, &first))
            return false;
    } else if (!fire_attached_sides(c, x, y, z, texture, &first) ||
               !fire_attached_above(c, x, y, z, texture, &first)) {
        return false;
    }
    mc_cv_pc(c, 2792);
    *out = true;
    return true;
}
