/* Reuse genuine GAME/Registry/Chunk setup and checked terminal cleanup. */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
int mc_falling_reference_world_main(int, char **);
#define main mc_falling_reference_world_main
#include "../../world/runtime/test_world_random_tick.c"
#undef main
#include "entity/falling_sand/tick_internal.h"
#include "mc/world/schedule/membership.h"
#include "mc/world/schedule/ordered.h"
#include "world/runtime/world_access_internal.h"
#include "world/storage/generated_internal.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>

typedef struct ft_json {
    char bytes[262144];
    size_t size;
    bool good;
} ft_json;

typedef struct ft_fixture {
    random_fixture base;
    mc_entity *actor, *items[8];
    mc_chunk_state *chunk;
    size_t item_count, event_count;
    int32_t fault;
    mc_world_access_receipt *receipt;
    mc_falling_entity_tick_error error;
    ft_json events;
} ft_fixture;

static const char *ft_bool(bool v) {
    return v ? "true" : "false";
}

static void ft_put(ft_json *j, const char *format, ...) {
    if (!j->good)
        return;
    va_list args;
    va_start(args, format);
    const int n = vsnprintf(j->bytes + j->size, sizeof(j->bytes) - j->size, format, args);
    va_end(args);
    if (n < 0 || (size_t)n >= sizeof(j->bytes) - j->size)
        j->good = false;
    else
        j->size += (size_t)n;
}

static size_t ft_index(int32_t x, int32_t y, int32_t z) {
    return ((size_t)x << 11u) | ((size_t)z << 7u) | (size_t)y;
}

static uint64_t ft_hash(const uint8_t *bytes, size_t size) {
    uint64_t hash = UINT64_C(0xcbf29ce484222325);
    for (size_t i = 0; i < size; ++i)
        hash = (hash ^ bytes[i]) * UINT64_C(0x100000001b3);
    return hash;
}

static void ft_random(ft_json *j, const mc_java_random *r) {
    ft_put(j, "[\"%016" PRIx64 "\",%s,\"%016" PRIx64 "\"]", r->state,
           ft_bool(r->have_next_next_gaussian), double_bits(r->next_next_gaussian));
}

enum ft_type { FT_BOOL, FT_INT, FT_FLOAT, FT_DOUBLE };

typedef struct ft_field {
    const char *name;
    size_t offset;
    enum ft_type type;
} ft_field;

#define FT_FIELD(n, m, t)                                                                          \
    { n, offsetof(mc_entity_base_fields, m), t }
static const ft_field ft_fields[] = {FT_FIELD("aE", aE, FT_DOUBLE),
                                     FT_FIELD("aF", aF, FT_BOOL),
                                     FT_FIELD("aJ", aJ, FT_DOUBLE),
                                     FT_FIELD("aK", aK, FT_DOUBLE),
                                     FT_FIELD("aL", aL, FT_DOUBLE),
                                     FT_FIELD("aM", x, FT_DOUBLE),
                                     FT_FIELD("aN", y, FT_DOUBLE),
                                     FT_FIELD("aO", z, FT_DOUBLE),
                                     FT_FIELD("aP", velocity_x, FT_DOUBLE),
                                     FT_FIELD("aQ", velocity_y, FT_DOUBLE),
                                     FT_FIELD("aR", velocity_z, FT_DOUBLE),
                                     FT_FIELD("aS", yaw, FT_FLOAT),
                                     FT_FIELD("aT", aT, FT_FLOAT),
                                     FT_FIELD("aU", aU, FT_FLOAT),
                                     FT_FIELD("aV", aV, FT_FLOAT),
                                     FT_FIELD("aX", aX, FT_BOOL),
                                     FT_FIELD("aY", aY, FT_BOOL),
                                     FT_FIELD("aZ", aZ, FT_BOOL),
                                     FT_FIELD("ba", ba, FT_BOOL),
                                     FT_FIELD("bb", bb, FT_BOOL),
                                     FT_FIELD("bc", bc, FT_BOOL),
                                     FT_FIELD("bd", bd, FT_BOOL),
                                     FT_FIELD("be", be, FT_BOOL),
                                     FT_FIELD("bf", offset, FT_FLOAT),
                                     FT_FIELD("bg", width, FT_FLOAT),
                                     FT_FIELD("bh", height, FT_FLOAT),
                                     FT_FIELD("bi", bi, FT_FLOAT),
                                     FT_FIELD("bj", bj, FT_FLOAT),
                                     FT_FIELD("bk", bk, FT_FLOAT),
                                     FT_FIELD("b", private_b, FT_INT),
                                     FT_FIELD("bl", bl, FT_DOUBLE),
                                     FT_FIELD("bm", bm, FT_DOUBLE),
                                     FT_FIELD("bn", bn, FT_DOUBLE),
                                     FT_FIELD("bo", y_size, FT_FLOAT),
                                     FT_FIELD("bp", bp, FT_FLOAT),
                                     FT_FIELD("bq", bq, FT_BOOL),
                                     FT_FIELD("br", br, FT_FLOAT),
                                     FT_FIELD("bt", bt, FT_INT),
                                     FT_FIELD("bu", bu, FT_INT),
                                     FT_FIELD("bv", bv, FT_INT),
                                     FT_FIELD("bw", bw, FT_INT),
                                     FT_FIELD("bx", bx, FT_BOOL),
                                     FT_FIELD("by", by, FT_INT),
                                     FT_FIELD("bz", bz, FT_INT),
                                     FT_FIELD("c", private_c, FT_BOOL),
                                     FT_FIELD("bC", bC, FT_BOOL),
                                     FT_FIELD("bE", bE, FT_FLOAT),
                                     FT_FIELD("d", private_d, FT_DOUBLE),
                                     FT_FIELD("e", private_e, FT_DOUBLE),
                                     FT_FIELD("bF", bF, FT_BOOL),
                                     FT_FIELD("bG", bG, FT_INT),
                                     FT_FIELD("bH", bH, FT_INT),
                                     FT_FIELD("bI", bI, FT_INT),
                                     FT_FIELD("bJ", client_only.bJ, FT_INT),
                                     FT_FIELD("bK", client_only.bK, FT_INT),
                                     FT_FIELD("bL", client_only.bL, FT_INT),
                                     FT_FIELD("bM", bM, FT_BOOL)};
#undef FT_FIELD

static void ft_entity(ft_json *j, const ft_fixture *f, const mc_entity *e) {
    ft_put(j, "{\"base\":{");
    for (size_t i = 0; i < COUNT(ft_fields); ++i) {
        const ft_field *field = &ft_fields[i];
        const unsigned char *p = (const unsigned char *)&e->base + field->offset;
        ft_put(j, "%s\"%s\":", i == 0 ? "" : ",", field->name);
        if (field->type == FT_BOOL) {
            bool v;
            memcpy(&v, p, sizeof(v));
            ft_put(j, "%s", ft_bool(v));
        } else if (field->type == FT_INT) {
            int32_t v;
            memcpy(&v, p, sizeof(v));
            ft_put(j, "%" PRId32, v);
        } else if (field->type == FT_FLOAT) {
            float v;
            memcpy(&v, p, sizeof(v));
            ft_put(j, "\"%08" PRIx32 "\"", float_bits(v));
        } else {
            double v;
            memcpy(&v, p, sizeof(v));
            ft_put(j, "\"%016" PRIx64 "\"", double_bits(v));
        }
    }
    const mc_entity_bounds *b = e->bounds;
    ft_put(j,
           "},\"bounds\":[\"%016" PRIx64 "\",\"%016" PRIx64 "\",\"%016" PRIx64 "\",\"%016" PRIx64
           "\",\"%016" PRIx64 "\",\"%016" PRIx64 "\"],\"world\":%s}",
           double_bits(b->min_x), double_bits(b->min_y), double_bits(b->min_z),
           double_bits(b->max_x), double_bits(b->max_y), double_bits(b->max_z),
           e->base.world == f->base.world ? "\"PRIMARY\""
           : e->base.world == NULL        ? "null"
                                          : "\"FOREIGN\"");
}

static size_t ft_membership(const ft_fixture *f, const mc_entity *e) {
    size_t found = 0;
    const mc_world_chunk *chunk = mc_world_store_chunk_object(f->base.store, f->chunk);
    mc_world_chunk_fields fields;
    if (mc_world_chunk_fields_get(chunk, &fields) != MC_WORLD_STORAGE_OK)
        return SIZE_MAX;
    for (size_t i = 0; i < 8; ++i) {
        const mc_world_chunk_entity_list *slice = NULL;
        size_t size = 0;
        if (mc_world_chunk_slice_at(fields.m, i, &slice) != MC_WORLD_STORAGE_OK ||
            mc_world_chunk_entity_count(slice, &size) != MC_WORLD_STORAGE_OK)
            return SIZE_MAX;
        for (size_t k = 0; k < size; ++k) {
            mc_entity *member = NULL;
            if (mc_world_chunk_entity_at(slice, k, &member) != MC_WORLD_STORAGE_OK)
                return SIZE_MAX;
            if (member == e)
                ++found;
        }
    }
    return found;
}

static bool ft_world_member(const ft_fixture *f, const mc_entity *e) {
    for (size_t i = 0; i < f->base.world->fields.b->count; ++i)
        if (f->base.world->fields.b->items[i] == e)
            return true;
    return false;
}

static bool ft_state(ft_fixture *f, ft_json *j) {
    *j = (ft_json){.good = true};
    const mc_chunk_data *data = f->chunk->data;
    ft_put(j, "{\"actor\":");
    ft_entity(j, f, f->actor);
    ft_put(j, ",\"falling\":{\"a\":%d,\"b\":%d},\"actor_random\":", f->actor->falling.a,
           f->actor->falling.b);
    ft_random(j, f->actor->random);
    ft_put(j, ",\"world_random\":");
    ft_random(j, f->base.world->fields.r);
    const mc_java_math_random_owner *math = f->base.profile->math;
    ft_put(j, ",\"math_random\":[\"%016" PRIx64 "\",%s,\"%016" PRIx64 "\"],\"cells\":[",
           atomic_load(&math->state), ft_bool(math->have_next_next_gaussian),
           double_bits(math->next_next_gaussian));
    size_t n = 0;
    for (int32_t x = 7; x <= 9; ++x)
        for (int32_t z = 7; z <= 9; ++z)
            for (int32_t y = 6; y <= 9; ++y) {
                const size_t at = ft_index(x, y, z);
                ft_put(j, "%s[%d,%d,%d,%u,%u]", n++ == 0 ? "" : ",", x, y, z,
                       (unsigned)data->blocks[at],
                       (unsigned)(data->metadata[at >> 1] >> ((at & 1) * 4)) & 15u);
            }
    ft_put(j,
           "],\"planes\":[\"%016" PRIx64 "\",\"%016" PRIx64 "\",\"%016" PRIx64 "\",\"%016" PRIx64
           "\",\"%016" PRIx64 "\"],\"items\":[",
           ft_hash(data->blocks, MC_CHUNK_BLOCKS), ft_hash(data->metadata, MC_CHUNK_NIBBLE_BYTES),
           ft_hash(data->skylight, MC_CHUNK_NIBBLE_BYTES),
           ft_hash(data->block_light, MC_CHUNK_NIBBLE_BYTES),
           ft_hash(data->heightmap, MC_CHUNK_HEIGHTMAP_BYTES));
    for (size_t i = 0; i < f->item_count; ++i) {
        const mc_entity *e = f->items[i];
        mc_item_stack_fields stack;
        CHECK(mc_item_stack_fields_get(e->stack, &stack) == MC_ITEM_STACK_OK);
        ft_put(j, "%s{\"entity\":", i == 0 ? "" : ",");
        ft_entity(j, f, e);
        ft_put(j,
               ",\"item\":{\"b\":%d,\"c\":%d,\"d\":\"%08" PRIx32
               "\",\"e\":%d,\"f\":%d},\"stack\":[%d,%d,%d,%d],\"world_member\":%s,\"chunk_"
               "members\":%zu}",
               e->item.b, e->item.c, float_bits(e->item.d), e->item.e, e->item.f, stack.id,
               stack.count, stack.damage, stack.animation, ft_bool(ft_world_member(f, e)),
               ft_membership(f, e));
    }
    const mc_scheduled_tick *entries[16];
    size_t count = 0;
    int32_t members = 0;
    CHECK(mc_scheduled_ordered_snapshot(f->base.world->fields.E, entries, COUNT(entries), &count) ==
              MC_SCHEDULED_ORDERED_OK &&
          mc_scheduled_membership_size(f->base.world->fields.F, &members) ==
              MC_SCHEDULED_MEMBERSHIP_OK);
    ft_put(j, "],\"world_entities\":%zu,\"scheduled\":[", f->base.world->fields.b->count);
    for (size_t i = 0; i < count; ++i) {
        mc_scheduled_tick_fields fields;
        CHECK(mc_scheduled_tick_fields_get(entries[i], &fields) == MC_SCHEDULED_TICK_OK);
        ft_put(j, "%s[%d,%d,%d,%d,%" PRId64 "]", i == 0 ? "" : ",", fields.x, fields.y, fields.z,
               fields.block, fields.due_time);
    }
    ft_put(j, "],\"membership\":%d,\"remote\":%s,\"editing\":%s,\"events\":[%s]}", members,
           ft_bool(f->base.world->fields.B), ft_bool(f->base.world->fields.o), f->events.bytes);
    CHECK(j->good && f->events.good);
    return true;
}

static void ft_tail(ft_fixture *f) {
    ft_put(&f->events, ",%d,%s,%u]", f->actor->falling.b, ft_bool(f->actor->base.be),
           (unsigned)f->chunk->data->blocks[ft_index(8, 8, 8)]);
}

static mc_world_storage_status ft_throw(ft_fixture *f, mc_world_storage_error *cause,
                                        mc_world_access_failure *failure) {
    const mc_world_storage_status status =
        mc_world_access_receipt_create(f->base.access, NULL, &f->receipt, failure, cause);
    if (status != MC_WORLD_STORAGE_OK)
        return status;
    f->receipt->exception_class = "java/lang/IllegalStateException";
    *cause = (mc_world_storage_error){MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                      "authored Falling Sand observer exception", 0};
    return cause->status;
}

static mc_world_storage_status ft_cell(void *ctx, mc_world_runtime *w, int32_t x, int32_t y,
                                       int32_t z, mc_world_storage_error *cause,
                                       mc_world_access_failure *failure) {
    ft_fixture *f = ctx;
    if (w != f->base.world)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    ft_put(&f->events, "%s[\"cell\",%d,%d,%d", f->event_count++ == 0 ? "" : ",", x, y, z);
    ft_tail(f);
    return f->fault == 1 && x == 8 && y == 8 && z == 8 ? ft_throw(f, cause, failure)
                                                       : MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status ft_range(void *ctx, mc_world_runtime *w, int32_t x, int32_t y,
                                        int32_t z, int32_t a, int32_t b, int32_t c,
                                        mc_world_storage_error *cause,
                                        mc_world_access_failure *failure) {
    (void)cause;
    (void)failure;
    ft_fixture *f = ctx;
    if (w != f->base.world)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    ft_put(&f->events, "%s[\"range\",%d,%d,%d,%d,%d,%d", f->event_count++ == 0 ? "" : ",", x, y, z,
           a, b, c);
    ft_tail(f);
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status ft_added(void *ctx, mc_world_runtime *w, mc_entity *e,
                                        mc_world_storage_error *cause,
                                        mc_world_access_failure *failure) {
    ft_fixture *f = ctx;
    if (w != f->base.world || f->item_count == COUNT(f->items))
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    const size_t i = f->item_count++;
    f->items[i] = e;
    ft_put(&f->events, "%s[\"add\",%zu,%s,%zu", f->event_count++ == 0 ? "" : ",", i,
           ft_bool(ft_world_member(f, e)), ft_membership(f, e));
    ft_tail(f);
    return f->fault == 2 ? ft_throw(f, cause, failure) : MC_WORLD_STORAGE_OK;
}

static bool ft_prepare(ft_fixture *f, const char *resources, const char *directory,
                       const int32_t p[10]) {
    CHECK(setup(&f->base, resources, directory));
    for (int32_t x = 0; x <= 1; ++x)
        for (int32_t z = 0; z <= 1; ++z) {
            uint8_t *blocks = calloc(MC_CHUNK_BLOCKS, 1);
            mc_world_chunk *object = NULL;
            CHECK(blocks != NULL &&
                  mc_world_store_create_generated(f->base.store, f->base.world, 0, x, z, &blocks,
                                                  MC_CHUNK_BLOCKS, &object,
                                                  NULL) == MC_WORLD_STORAGE_OK &&
                  blocks == NULL);
            mc_chunk_state *c = mc_world_chunk_state(object);
            CHECK(c != NULL && mc_chunk_cache_publish(f->base.provider.cache, x, z, c));
            f->base.owned[f->base.owned_count++] = c;
            memset(c->data->skylight, 255, MC_CHUNK_NIBBLE_BYTES);
            if (x == 0 && z == 0)
                f->chunk = c;
        }
    mc_chunk_data *d = f->chunk->data;
    if (p[3] == 1)
        d->blocks[ft_index(8, 8, 8)] = (uint8_t)p[1];
    if (p[3] == 2)
        d->blocks[ft_index(8, 8, 8)] = 13;
    if (p[3] >= 3)
        for (int32_t x = 0; x < 16; ++x)
            for (int32_t z = 0; z < 16; ++z)
                d->blocks[ft_index(x, 7, z)] = 1;
    if (p[3] == 4)
        d->blocks[ft_index(8, 8, 8)] = 50;
    d->minimum_height = 128;
    for (int32_t x = 0; x < 16; ++x)
        for (int32_t z = 0; z < 16; ++z) {
            int32_t height = 0;
            for (int32_t y = 127; y >= 0; --y) {
                const uint8_t id = d->blocks[ft_index(x, y, z)];
                if (id != 0 && id != 50) {
                    height = y + 1;
                    break;
                }
            }
            d->heightmap[(size_t)z * 16u + (size_t)x] = (uint8_t)height;
            if (height < d->minimum_height)
                d->minimum_height = height;
            for (int32_t y = 0; y < height; ++y) {
                const size_t at = ft_index(x, y, z);
                d->skylight[at >> 1] &= (uint8_t) ~(15u << ((at & 1) * 4));
            }
        }
    CHECK(mc_falling_entity_allocate(f->base.entities, &f->actor, NULL) == MC_ENTITY_OK &&
          mc_falling_entity_construct(f->actor, f->base.world, 8.5, 8.5, 8.5, p[1], NULL) ==
              MC_ENTITY_OK);
    f->actor->falling.b = p[2];
    f->actor->base.velocity_x = p[4] == 0 ? .25 : 0;
    f->actor->base.velocity_y = p[4] == 1 ? -.25 : 0;
    f->actor->base.velocity_z = p[4] == 0 ? -.125 : 0;
    f->actor->base.bq = p[5] != 0;
    f->actor->base.aX = p[6] != 0;
    f->base.world->fields.B = p[7] != 0;
    f->fault = p[8];
    if (f->fault == 3)
        f->actor->base.world = NULL;
    double discarded;
    CHECK(mc_java_math_random(f->base.profile, &discarded) == MC_JAVA_RANDOM_PROFILE_OK);
    mc_java_random seed;
    mc_java_random_seed(&seed, 0);
    atomic_store(&f->base.profile->math->state, seed.state);
    mc_java_random_reseed(f->actor->random, 38);
    mc_java_random_reseed(f->base.world->fields.r, 2468);
    f->events.good = true;
    const mc_world_access_source_callbacks callbacks = {
        .cell = ft_cell, .range = ft_range, .entity_added = ft_added};
    CHECK(mc_world_access_source_create(&callbacks, f, &f->base.access, NULL) ==
              MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(f->base.world, f->base.access, NULL) ==
              MC_WORLD_STORAGE_OK);
    return true;
}

static bool ft_run(const char *resources, const char *directory, const int32_t p[10]) {
    ft_fixture *f = calloc(1, sizeof(*f));
    ft_json *before = malloc(sizeof(*before)), *after = malloc(sizeof(*after));
    CHECK(f != NULL && before != NULL && after != NULL && ft_prepare(f, resources, directory, p));
    for (int32_t step = 0; step < p[9]; ++step) {
        CHECK(ft_state(f, before));
        const mc_entity_status status =
            mc_falling_entity_tick_in_context(f->actor, f->base.registry, NULL, &f->error);
        CHECK(ft_state(f, after));
        const char *exception = "NONE";
        if (status != MC_ENTITY_OK) {
            if (f->receipt != NULL)
                exception = f->receipt->exception_class;
            else if (status == MC_ENTITY_STATE_ERROR && f->error.bytecode == 141 &&
                     f->actor->base.world == NULL)
                exception = "java/lang/NullPointerException";
            else
                exception = "NATIVE";
        }
        printf("FALLING_TICK_NATIVE "
               "{\"case\":%d,\"step\":%d,\"returned\":%s,\"exception\":\"%s\",\"pc\":%u,\"before\":"
               "%s,\"after\":%s,\"item_random_unpaired\":[",
               p[0], step, ft_bool(status == MC_ENTITY_OK), exception, f->error.bytecode,
               before->bytes, after->bytes);
        before->size = 0;
        before->good = true;
        before->bytes[0] = 0;
        for (size_t i = 0; i < f->item_count; ++i) {
            ft_put(before, "%s", i == 0 ? "" : ",");
            ft_random(before, f->items[i]->random);
        }
        CHECK(before->good);
        printf("%s]}\n", before->bytes);
        CHECK(fflush(stdout) == 0);
        if (f->receipt != NULL)
            CHECK(mc_world_access_receipt_retire(&f->receipt, NULL) == MC_WORLD_STORAGE_BUSY);
        CHECK(mc_falling_entity_tick_error_retire(&f->error) &&
              mc_falling_entity_tick_error_retire(&f->error) &&
              mc_world_access_receipt_retire(&f->receipt, NULL) == MC_WORLD_STORAGE_OK);
    }
    /* The nullable source projection was an authored operand. Restore its
     * constructor's native World binding only after the interrupted state was
     * captured and every retained tick child was actually retired. */
    if (f->actor->base.world == NULL)
        f->actor->base.world = f->base.world;
    mc_entity_release(f->actor);
    f->actor = NULL;
    CHECK(teardown(&f->base));
    free(f);
    free(before);
    free(after);
    return true;
}

static bool ft_profile(const char *line, int32_t values[10]) {
    for (size_t i = 0; i < 10; ++i) {
        while (isspace((unsigned char)*line))
            ++line;
        char *end = NULL;
        errno = 0;
        const long long value = strtoll(line, &end, 10);
        if (errno != 0 || end == line || value < INT32_MIN || value > INT32_MAX)
            return false;
        if (i < 9 && !isspace((unsigned char)*end))
            return false;
        values[i] = (int32_t)value;
        line = end;
    }
    while (isspace((unsigned char)*line))
        ++line;
    return *line == 0 && values[0] >= 0 && values[0] < 23 && values[1] >= 0 && values[1] <= 255 &&
           values[3] >= 0 && values[3] <= 4 && values[4] >= 0 && values[4] <= 2 && values[5] >= 0 &&
           values[5] <= 1 && values[6] >= 0 && values[6] <= 1 && values[7] >= 0 && values[7] <= 1 &&
           values[8] >= 0 && values[8] <= 3 && values[9] >= 1 && values[9] <= 5;
}

int main(int argc, char **argv) {
    if (argc != 4)
        return 2;
    FILE *input = open_file(argv[3], "rb");
    if (input == NULL)
        return 2;
    char line[1024], directory[8192];
    int32_t count = 0;
    while (fgets(line, sizeof(line), input) != NULL) {
        int32_t p[10];
        if (!ft_profile(line, p) || p[0] != count)
            return 2;
        const int n = snprintf(directory, sizeof(directory), "%s/case%d", argv[2], count);
        if (n < 0 || (size_t)n >= sizeof(directory) || !ft_run(argv[1], directory, p))
            return 1;
        ++count;
    }
    if (ferror(input) != 0 || fclose(input) != 0 || count != 23)
        return 2;
    printf("Falling Sand original replay: %d profiles; %u native checks\n", count, checks);
    return 0;
}
