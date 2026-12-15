/* Genuine source World/Store ownership; no provider or validity flag is forged. */
#include "../../../support/java_random.h"
#include "mc/world/runtime/maintenance.h"
#include "mc/world/runtime/propagation.h"
#include "mc/world/runtime/queries.h"
#include "mc/world/runtime/world_access.h"
#include "mob_nbt_source_support.inc"
#include "world/cache/cache_internal.h"
#include "world/runtime/acquisition_internal.h"
#include "world/runtime/lighting_internal.h"
#include <inttypes.h>

static const int32_t oc_x[] = {0, 2, 4, 7};
static const int32_t oc_z[] = {0, 2, -3, 7};

static int oc_observe(mc_world_runtime *world, mc_chunk_provider_cache_observation *out) {
    VERIFY(world != NULL && mc_chunk_provider_cache_observe(world->fields.v, out));
    return 0;
}

static bool oc_same_observation(const mc_chunk_provider_cache_observation *a,
                                const mc_chunk_provider_cache_observation *b) {
    return a->owned == b->owned && a->map_count == b->map_count &&
           a->insertion_count == b->insertion_count && a->index_capacity == b->index_capacity &&
           a->index_bytes == b->index_bytes && a->mutation_depth == b->mutation_depth &&
           a->direct_bytes == b->direct_bytes && a->hits == b->hits && a->misses == b->misses &&
           a->generic_gets == b->generic_gets && a->raw_exports == b->raw_exports &&
           a->rebuilds == b->rebuilds;
}

static int oc_presence_read(mc_world_runtime *world, int32_t x, int32_t z, bool expected) {
    mc_chunk_provider_cache_observation before, after;
    mc_world_storage_error error = {MC_WORLD_STORAGE_LIMIT, "old presence error", 77};
    const mc_world_storage_error last = world->last_error;
    const size_t calls = world->active_calls, leases = world->local_leases;
    unsigned char random[sizeof(*world->fields.r)];
    memcpy(random, world->fields.r, sizeof(random));
    bool present = !expected;
    VERIFY(oc_observe(world, &before) == 0 &&
           mc_world_runtime_chunk_provider_contains(world, x, z, &present, &error) ==
               MC_WORLD_STORAGE_OK &&
           present == expected && error.status == MC_WORLD_STORAGE_OK && error.operation == NULL &&
           error.system_error == 0 && oc_observe(world, &after) == 0 &&
           oc_same_observation(&before, &after) && world->active_calls == calls &&
           world->local_leases == leases && world->last_error.status == last.status &&
           world->last_error.operation == last.operation &&
           world->last_error.system_error == last.system_error &&
           memcmp(random, world->fields.r, sizeof(random)) == 0);
    return 0;
}

/* Keep the existing source-save Registry/File/Handler setup, while constructing
 * this World without the old fixture helper's deliberate raw cache export. */
static int oc_open_with_limit(source_save_fixture *s, size_t budget, size_t chunks) {
    fixture *f = &s->game;
    mc_world_info_name *folder = ss_name("world");
    VERIFY(folder != NULL &&
           mc_world_store_source_allocate(s->handlers, &f->stores[0], &s->source) ==
               MC_WORLD_SOURCE_OK &&
           mc_world_store_source_construct(f->stores[0], s->directory, folder, false, &s->source) ==
               MC_WORLD_SOURCE_OK);
    mc_world_info_name_release(folder);
    mc_world_runtime_construction_limits limits = mc_world_runtime_default_construction_limits();
    limits.max_provider_chunks = chunks;
    limits.max_scheduled_entries = 0;
    if (budget != SIZE_MAX)
        limits.max_provider_allocation_bytes = budget;
    VERIFY(mc_world_provider_create(0, NULL, &f->dimensions[0], NULL) == MC_WORLD_PROVIDER_OK &&
           mc_world_runtime_allocate_world(MC_WORLD_RUNTIME_CLIENT_LOAD_OR_CREATE, f->classes[0],
                                           &limits, &f->worlds[0],
                                           &s->error) == MC_WORLD_STORAGE_OK);
    const mc_world_runtime_world_arguments arguments = {
        .store = f->stores[0], .name = f->name, .seed = -99, .dimension = f->dimensions[0]};
    VERIFY(mc_world_runtime_construct_world(f->worlds[0], &arguments, &s->error) ==
           MC_WORLD_STORAGE_OK);
    mc_world_runtime_construction state;
    mc_world_runtime_source_construction_state source;
    VERIFY(mc_world_runtime_construction_get(f->worlds[0], &state) == MC_WORLD_STORAGE_OK &&
           state.phase == MC_WORLD_RUNTIME_READY && state.contexts_bound &&
           state.cache_registered &&
           mc_world_runtime_source_construction_inspect(f->worlds[0], &source) &&
           source.metadata_called && source.metadata_returned && source.loader != NULL);
    mc_chunk_provider_cache_observation observed;
    VERIFY(oc_observe(f->worlds[0], &observed) == 0 && observed.map_count == 0 &&
           observed.insertion_count == 0 && observed.mutation_depth == 0 &&
           observed.raw_exports == 0);
    return 0;
}

static int oc_open(source_save_fixture *s, size_t budget) {
    return oc_open_with_limit(s, budget, 8);
}

static int oc_get(source_save_fixture *s, size_t coordinate, mc_chunk_state **out) {
    mc_world_runtime_acquisition_error error;
    VERIFY(coordinate < 4 &&
           mc_world_runtime_get_detailed(s->game.worlds[0], oc_x[coordinate], oc_z[coordinate], out,
                                         &error) == MC_CHUNK_ACQUIRE_OK &&
           error.status == MC_CHUNK_ACQUIRE_OK && *out != NULL && (*out)->active &&
           mc_world_store_owns_chunk(s->game.stores[0], *out));
    return 0;
}

static bool oc_registry_empty(const mc_registry_error *e) {
    return e->status == MC_REGISTRY_OK && e->message == NULL && e->initializer_pc == -1 &&
           e->block_id == -1 && e->constructor_class == NULL && e->constructor_pc == -1 &&
           e->profile_status == MC_JAVA_RANDOM_PROFILE_OK && e->active_initializer_class == NULL &&
           e->active_initializer_pc == -1 && e->item_argument == -1 &&
           e->format_error.status == MC_JAVA_FORMAT_OK && e->format_error.offset == 0 &&
           e->format_error.length == 0 && e->format_error.value == 0 &&
           e->format_error.flags == 0 && e->format_error.conversion == 0 &&
           !e->format_error.date_time;
}

static bool oc_load_empty(const mc_world_entity_load_error *e) {
    /* Existing initializer tests own the complete Entity-NBT active-arm schema.
     * Check its canonical selector and sentinel here without reading inactive
     * unions or requiring any compiler's padding representation. */
    return e->index == SIZE_MAX && e->factory.status == MC_ENTITY_NBT_OK &&
           e->factory.late_hook == MC_ENTITY_NBT_LATE_NONE && e->factory.index == SIZE_MAX &&
           e->factory.operation == NULL && e->factory.field == NULL &&
           e->provenance.status == MC_ENTITY_NBT_OK &&
           e->provenance.late_hook == MC_ENTITY_NBT_LATE_NONE && e->provenance.index == SIZE_MAX &&
           e->provenance.operation == NULL && e->provenance.field == NULL &&
           e->insertion.status == MC_WORLD_STORAGE_OK && e->insertion.operation == NULL &&
           e->native.status == MC_WORLD_STORAGE_OK && e->native.operation == NULL &&
           e->native.system_error == 0;
}

static bool oc_acquisition_empty_children(const mc_world_runtime_acquisition_error *e) {
    const mc_live_tile_entity_error *t = &e->tile_entity;
    return oc_registry_empty(&e->registry) && e->source_chunk == NULL &&
           e->activation_bytecode == 0 && e->activation_world_bytecode == 0 &&
           e->load_bytecode == 0 && e->load_builder_bytecode == 0 && e->batch.index == SIZE_MAX &&
           e->batch.publication.status == MC_WORLD_STORAGE_OK &&
           e->batch.publication.operation == NULL && oc_load_empty(&e->load_entity) &&
           !e->population.reached && t->status == MC_WORLD_STORAGE_OK && t->operation == NULL &&
           t->bytecode == 0 && t->chunk_bytecode == 0 && t->world_access_bytecode == 0 &&
           t->initializer_bytecode == 0 && t->cause.status == MC_WORLD_STORAGE_OK &&
           t->cause.operation == NULL && t->cause.system_error == 0 &&
           oc_registry_empty(&t->registry) && t->tile_entity.status == MC_TILE_ENTITY_OK &&
           t->tile_entity.field == NULL && t->tile_entity.item_index == SIZE_MAX &&
           oc_registry_empty(&t->tile_entity.registry) && t->entity.status == MC_ENTITY_OK &&
           t->entity.operation == NULL && t->publication.status == MC_WORLD_STORAGE_OK &&
           t->publication.operation == NULL && t->batch.index == SIZE_MAX &&
           t->batch.publication.status == MC_WORLD_STORAGE_OK &&
           t->batch.publication.operation == NULL && oc_load_empty(&t->load_entity);
}

static bool oc_diagnostics_equal(const mc_world_runtime_acquisition_error *a,
                                 const mc_world_runtime_acquisition_error *b) {
    return a->status == b->status && a->cause.status == b->cause.status &&
           a->cause.operation == b->cause.operation &&
           a->cause.system_error == b->cause.system_error && oc_acquisition_empty_children(a) &&
           oc_acquisition_empty_children(b);
}

static int oc_diagnostics(source_save_fixture *s, mc_chunk_state *expected) {
    mc_world_runtime *world = s->game.worlds[0];
    mc_chunk_provider_cache_observation before, after;
    const size_t active = world->active_calls;
    mc_world_runtime_acquisition_error *outer = world->acquisition_error;
    mc_world_runtime_lifecycle_error *lifecycle = world->lifecycle_error;
    const mc_world_storage_error last = world->last_error;
    mc_world_runtime_acquisition_error first, second;
    mc_chunk_state *got = NULL;
    memset(&first, 0xa5, sizeof(first));
    memset(&second, 0x5a, sizeof(second));
    VERIFY(oc_observe(world, &before) == 0);
    VERIFY(mc_world_runtime_get_detailed(world, 0, 0, &got, &first) == MC_CHUNK_ACQUIRE_OK &&
           got == expected);
    VERIFY(mc_world_runtime_get_detailed(world, 0, 0, &got, &second) == MC_CHUNK_ACQUIRE_OK &&
           got == expected);
    VERIFY(oc_diagnostics_equal(&first, &second));
    /* Every named canonical field must replace unrelated previous values,
     * including descendants which this cached read did not execute. C padding
     * and inactive union storage are outside this diagnostic value contract. */
    VERIFY(first.status == MC_CHUNK_ACQUIRE_OK && first.cause.status == MC_WORLD_STORAGE_OK &&
           first.cause.operation == NULL && first.source_chunk == NULL &&
           first.registry.initializer_pc == -1 && first.registry.constructor_pc == -1 &&
           first.registry.active_initializer_pc == -1 && first.registry.block_id == -1 &&
           first.registry.item_argument == -1 && first.batch.index == SIZE_MAX &&
           first.load_entity.index == SIZE_MAX && first.tile_entity.batch.index == SIZE_MAX &&
           first.tile_entity.load_entity.index == SIZE_MAX &&
           first.tile_entity.tile_entity.item_index == SIZE_MAX &&
           mc_world_runtime_get_detailed(world, 0, 0, &got, NULL) == MC_CHUNK_ACQUIRE_OK &&
           got == expected);
    unsigned char untouched[sizeof(second)];
    memset(&second, 0xa5, sizeof(second));
    memcpy(untouched, &second, sizeof(second));
    VERIFY(mc_world_runtime_get_failure(world, 0, 0, &got, &second) == MC_CHUNK_ACQUIRE_OK &&
           got == expected && memcmp(untouched, &second, sizeof(second)) == 0);
    const mc_world_storage_error sentinel = {MC_WORLD_STORAGE_LIMIT, "old scalar cause", 77};
    mc_world_storage_error cause = sentinel;
    VERIFY(mc_world_runtime_get_failure_cause(world, 0, 0, &got, &cause) == MC_CHUNK_ACQUIRE_OK &&
           got == expected && cause.status == sentinel.status &&
           cause.operation == sentinel.operation && cause.system_error == sentinel.system_error);
    mc_world_query_acquisition_failure query_failure;
    unsigned char untouched_query[sizeof(query_failure)];
    memset(&query_failure, 0x5a, sizeof(query_failure));
    memcpy(untouched_query, &query_failure, sizeof(query_failure));
    VERIFY(mc_world_runtime_get_query_failure(world, 0, 0, &got, &query_failure) ==
               MC_CHUNK_ACQUIRE_OK &&
           got == expected && memcmp(untouched_query, &query_failure, sizeof(query_failure)) == 0);
    memset(&second, 0x5a, sizeof(second));
    const mc_chunk_acquire_status invalid =
        mc_world_runtime_get_detailed(world, 0, 0, NULL, &second);
    first.status = MC_CHUNK_ACQUIRE_INVALID_ARGUMENT;
    VERIFY(invalid == first.status && oc_diagnostics_equal(&first, &second));
    memset(&second, 0xa5, sizeof(second));
    VERIFY(mc_world_runtime_get_failure(world, 0, 0, NULL, &second) == invalid &&
           oc_diagnostics_equal(&first, &second));
    VERIFY(mc_world_runtime_get_failure_cause(world, 0, 0, NULL, &cause) == invalid &&
           cause.status == second.cause.status && cause.operation == second.cause.operation &&
           cause.system_error == second.cause.system_error);
    VERIFY(mc_world_runtime_get_query_failure(world, 0, 0, NULL, &query_failure) == invalid &&
           query_failure.cause.status == second.cause.status &&
           query_failure.cause.operation == second.cause.operation &&
           query_failure.cause.system_error == second.cause.system_error &&
           query_failure.registry.initializer_pc == -1 && query_failure.registry.block_id == -1 &&
           !query_failure.population.reached && query_failure.source_chunk == NULL);
    got = &world->fallback;
    world->active_calls = SIZE_MAX; /* Native admission limit, not a Source field. */
    const mc_chunk_acquire_status limited =
        mc_world_runtime_get_detailed(world, 0, 0, &got, &second);
    world->active_calls = active;
    VERIFY(limited == MC_CHUNK_ACQUIRE_LIMIT && got == &world->fallback &&
           second.cause.status == MC_WORLD_STORAGE_LIMIT &&
           strcmp(second.cause.operation, "runtime acquisition call hold") == 0);
    first.status = limited;
    first.cause = second.cause;
    VERIFY(oc_diagnostics_equal(&first, &second));
    memset(&second, 0xa5, sizeof(second));
    world->active_calls = SIZE_MAX;
    const mc_chunk_acquire_status private_limited =
        mc_world_runtime_get_failure(world, 0, 0, &got, &second);
    world->active_calls = active;
    VERIFY(private_limited == limited && got == &world->fallback);
    world->active_calls = SIZE_MAX;
    const mc_chunk_acquire_status cause_limited =
        mc_world_runtime_get_failure_cause(world, 0, 0, &got, &cause);
    world->active_calls = active;
    VERIFY(cause_limited == limited && got == &world->fallback &&
           cause.status == second.cause.status && cause.operation == second.cause.operation &&
           cause.system_error == second.cause.system_error);
    VERIFY(oc_diagnostics_equal(&first, &second) && oc_observe(world, &after) == 0 &&
           after.owned == before.owned && after.hits == before.hits + (before.owned ? 6u : 0u) &&
           after.misses == before.misses &&
           after.generic_gets == before.generic_gets + (before.owned ? 0u : 10u) &&
           after.raw_exports == before.raw_exports && after.rebuilds == before.rebuilds &&
           after.map_count == before.map_count && after.insertion_count == before.insertion_count &&
           world->active_calls == active && world->acquisition_error == outer &&
           world->lifecycle_error == lifecycle && world->last_error.status == last.status &&
           world->last_error.operation == last.operation);
    if (before.owned)
        puts("OWNED_CACHE_DIAGNOSTICS poison-reset=1 descendant-sentinels=1 nullable-output=1 "
             "invalid-output=1 hold-limit=1 one-probe=1 scopes-restored=1 failure-only=1");
    return 0;
}

static int oc_stop(source_save_fixture *s) {
    fixture *f = &s->game;
    mc_chunk_provider_fields raw = {0};
    VERIFY(mc_chunk_provider_bind_fields(f->worlds[0]->fields.v, &raw, &s->error) ==
               MC_WORLD_STORAGE_OK &&
           mc_world_runtime_retire_entity_containers(f->worlds[0], &s->error) ==
               MC_WORLD_STORAGE_OK &&
           mc_chunk_pending_clear(raw.pending) == MC_CHUNK_ACQUIRE_OK &&
           mc_chunk_cache_init(raw.cache, raw.cache->entries, raw.cache->capacity,
                               raw.cache->insertions, raw.cache->insertion_capacity) &&
           mc_world_runtime_retire_world(f->worlds[0], &s->error) == MC_WORLD_STORAGE_OK);
    while (mc_world_store_chunk_count(f->stores[0]) != 0) {
        const size_t before = mc_world_store_chunk_count(f->stores[0]);
        mc_chunk_state *state = NULL;
        VERIFY(mc_world_store_chunk_at(f->stores[0], 0, &state, &s->error) == MC_WORLD_STORAGE_OK &&
               state != NULL &&
               mc_world_store_retire_chunk(f->stores[0], state, &s->error) == MC_WORLD_STORAGE_OK &&
               mc_world_store_chunk_count(f->stores[0]) == before - 1);
    }
    VERIFY(mc_world_runtime_free(f->worlds[0], &s->error) == MC_WORLD_STORAGE_OK);
    f->worlds[0] = NULL;
    mc_world_provider_release(f->dimensions[0]);
    f->dimensions[0] = NULL;
    VERIFY(mc_world_store_source_release(&f->stores[0], &s->source) == MC_WORLD_SOURCE_OK &&
           f->stores[0] == NULL &&
           mc_world_source_regions_flush(s->source_regions, &s->region) == MC_WORLD_SOURCE_OK);
    return 0;
}

static int oc_presence_contracts(mc_world_runtime *world, mc_chunk_state *normal) {
    mc_chunk_provider_fields fields;
    mc_chunk_provider_cache_observation before, after;
    VERIFY(mc_chunk_provider_internal_fields(world->fields.v, &fields, NULL) ==
               MC_WORLD_STORAGE_OK &&
           oc_observe(world, &before) == 0 && fields.cache->count >= 2 &&
           fields.cache->entries[0].key == mc_chunk_cache_key(0, 0));
    VERIFY(oc_presence_read(world, 0, 0, true) == 0 &&
           oc_presence_read(world, 32768, 0, true) == 0 &&
           oc_presence_read(world, 2, 2, true) == 0 && oc_presence_read(world, 7, 7, false) == 0 &&
           oc_presence_read(world, INT32_MIN, INT32_MAX, false) == 0);

    mc_chunk_state *value = fields.cache->entries[0].chunk;
    fields.cache->entries[0].chunk = NULL;
    const int null_value = oc_presence_read(world, 0, 0, true);
    fields.cache->entries[0].chunk = value;
    mc_chunk_data *data = normal->data;
    normal->data = NULL;
    const int malformed_value = oc_presence_read(world, 0, 0, true);
    normal->data = data;
    VERIFY(null_value == 0 && malformed_value == 0);

    /* Presence neither validates nor consumes the pending-set/acquisition
     * context. These distinct native descriptors are restored before VERIFY. */
    mc_chunk_pending *pending = world->acquisition.pending;
    world->acquisition.pending = NULL;
    const int no_pending = oc_presence_read(world, 0, 0, true);
    world->acquisition.pending = pending;
    VERIFY(no_pending == 0);

    mc_world_storage_error error;
    bool present = true;
    size_t count = fields.cache->count;
    fields.cache->count = fields.cache->capacity + 1;
    const mc_world_storage_status bad_count =
        mc_world_runtime_chunk_provider_contains(world, 0, 0, &present, &error);
    fields.cache->count = count;
    VERIFY(bad_count == MC_WORLD_STORAGE_UNSUPPORTED_STATE && present &&
           strcmp(error.operation, "World provider presence cache metadata") == 0);
    count = fields.cache->insertion_count;
    fields.cache->insertion_count = fields.cache->insertion_capacity + 1;
    const mc_world_storage_status bad_insertions =
        mc_world_runtime_chunk_provider_contains(world, 0, 0, &present, &error);
    fields.cache->insertion_count = count;
    VERIFY(bad_insertions == MC_WORLD_STORAGE_UNSUPPORTED_STATE && present &&
           strcmp(error.operation, "World provider presence cache metadata") == 0);
    mc_chunk_cache_entry *entries = fields.cache->entries;
    fields.cache->entries = NULL;
    const mc_world_storage_status no_entries =
        mc_world_runtime_chunk_provider_contains(world, 0, 0, &present, &error);
    fields.cache->entries = entries;
    VERIFY(no_entries == MC_WORLD_STORAGE_UNSUPPORTED_STATE && present &&
           strcmp(error.operation, "World provider presence cache metadata") == 0);
    mc_chunk_state **insertions = fields.cache->insertions;
    fields.cache->insertions = NULL;
    const mc_world_storage_status no_insertions =
        mc_world_runtime_chunk_provider_contains(world, 0, 0, &present, &error);
    fields.cache->insertions = insertions;
    VERIFY(no_insertions == MC_WORLD_STORAGE_UNSUPPORTED_STATE && present &&
           strcmp(error.operation, "World provider presence cache metadata") == 0);

    /* Valid changed metadata/backing must retain ordinary live lookup rather
     * than using the still-owned snapshot of different backing/counts. */
    count = fields.cache->count;
    fields.cache->count = 0;
    const int live_count = oc_presence_read(world, 0, 0, false);
    fields.cache->count = count;
    mc_chunk_cache_entry alternate[8] = {0};
    VERIFY(fields.cache->capacity == COUNT(alternate));
    memcpy(alternate, entries, count * sizeof(*entries));
    alternate[0].key = mc_chunk_cache_key(7, 7);
    fields.cache->entries = alternate;
    const int old_backing_key = oc_presence_read(world, 0, 0, false);
    const int live_backing_key = oc_presence_read(world, 7, 7, true);
    fields.cache->entries = entries;
    VERIFY(live_count == 0 && old_backing_key == 0 && live_backing_key == 0);

    mc_chunk_provider *provider = world->fields.v;
    world->fields.v = NULL;
    const mc_world_storage_status no_provider =
        mc_world_runtime_chunk_provider_contains(world, 0, 0, &present, &error);
    world->fields.v = provider;
    VERIFY(no_provider == MC_WORLD_STORAGE_UNSUPPORTED_STATE && present &&
           strcmp(error.operation, "World provider presence receiver") == 0);
    VERIFY(mc_world_runtime_chunk_provider_contains(NULL, 0, 0, &present, &error) ==
               MC_WORLD_STORAGE_INVALID_ARGUMENT &&
           present && strcmp(error.operation, "World provider presence arguments") == 0 &&
           mc_world_runtime_chunk_provider_contains(world, 0, 0, NULL, &error) ==
               MC_WORLD_STORAGE_INVALID_ARGUMENT &&
           strcmp(error.operation, "World provider presence arguments") == 0 &&
           oc_observe(world, &after) == 0 && oc_same_observation(&before, &after));
    puts("OWNED_CACHE_PRESENCE metadata-only=1 aliases=1 null-value=1 no-pending=1 "
         "refusals=1 changed-metadata-fallback=1 no-counters=1 no-random=1");
    return 0;
}

static int oc_presence_foreign(source_save_fixture *s) {
    fixture *f = &s->game;
    mc_world_runtime *world = f->worlds[0], *copy = NULL;
    mc_world_provider *dimension = NULL;
    mc_world_runtime_construction_limits limits = mc_world_runtime_default_construction_limits();
    limits.max_provider_chunks = 8;
    limits.max_scheduled_entries = 0;
    VERIFY(mc_world_provider_create(0, NULL, &dimension, NULL) == MC_WORLD_PROVIDER_OK &&
           mc_world_runtime_allocate_world(MC_WORLD_RUNTIME_CLIENT_COPY, f->classes[0], &limits,
                                           &copy, &s->error) == MC_WORLD_STORAGE_OK);
    const mc_world_runtime_world_arguments arguments = {
        .name = f->name, .parent = world, .dimension = dimension};
    VERIFY(mc_world_runtime_construct_world(copy, &arguments, &s->error) == MC_WORLD_STORAGE_OK &&
           copy->fields.w == world->fields.w && copy->fields.v != world->fields.v);
    mc_chunk_provider_fields fields;
    VERIFY(mc_chunk_provider_internal_fields(copy->fields.v, &fields, &s->error) ==
               MC_WORLD_STORAGE_OK &&
           fields.world == copy);
    mc_chunk_provider_cache_mutation_begin(copy->fields.v);
    const bool published = mc_chunk_cache_publish(fields.cache, 7, 7, fields.fallback);
    mc_chunk_provider_cache_mutation_end(copy->fields.v);
    VERIFY(published && oc_presence_read(copy, 7, 7, true) == 0 &&
           oc_presence_read(copy, 0, 0, false) == 0 && oc_presence_read(world, 7, 7, false) == 0);
    mc_chunk_provider *own = world->fields.v;
    world->fields.v = copy->fields.v;
    const int foreign_present = oc_presence_read(world, 7, 7, true);
    const int foreign_absent = oc_presence_read(world, 0, 0, false);
    world->fields.v = own;
    VERIFY(foreign_present == 0 && foreign_absent == 0 && oc_presence_read(world, 0, 0, true) == 0);
    mc_chunk_provider_cache_mutation_begin(copy->fields.v);
    const bool cleared =
        mc_chunk_cache_init(fields.cache, fields.cache->entries, fields.cache->capacity,
                            fields.cache->insertions, fields.cache->insertion_capacity);
    mc_chunk_provider_cache_mutation_end(copy->fields.v);
    VERIFY(cleared && mc_world_runtime_retire_world(copy, &s->error) == MC_WORLD_STORAGE_OK &&
           mc_world_runtime_free(copy, &s->error) == MC_WORLD_STORAGE_OK);
    mc_world_provider_release(dimension);
    puts("OWNED_CACHE_PRESENCE_FOREIGN actual-copy-provider=1 distinct-membership=1 "
         "actual-receiver=1 no-context-substitute=1 cleanup=1");
    return 0;
}

static int oc_index_build(void) {
    mc_chunk_state blank = {.blank = true};
    mc_chunk_state invalid = {0};
    mc_chunk_cache_entry entries[] = {{0, &blank}, {1, &blank}};
    mc_chunk_state *insertions[] = {&blank, &blank};
    mc_chunk_cache cache = {entries, 2, 2, insertions, 2, 2};
    uint32_t slots[8];

    /* Keys zero and one hash to the same home slot in this table. */
    VERIFY(mc_chunk_cache_build_index(&cache, slots, 8) && slots[0] == 1 && slots[1] == 2 &&
           cache.count == 2 && cache.insertion_count == 2);
    entries[1].key = 0;
    VERIFY(!mc_chunk_cache_build_index(&cache, slots, 8));
    entries[1].key = 1;
    entries[1].chunk = &invalid;
    VERIFY(!mc_chunk_cache_build_index(&cache, slots, 8));
    entries[1].chunk = &blank;
    insertions[1] = NULL;
    VERIFY(!mc_chunk_cache_build_index(&cache, slots, 8));
    insertions[1] = &blank;
    VERIFY(!mc_chunk_cache_build_index(&cache, slots, 2) &&
           mc_chunk_cache_build_index(&cache, slots, 8) && slots[0] == 1 && slots[1] == 2);
    return 0;
}

static int oc_saved_light_hit(mc_world_runtime *world, mc_chunk_state *expected) {
    const mc_world_light_type *sky = NULL;
    mc_chunk_state *chunk = NULL;
    mc_world_query_error error;
    mc_chunk_provider_cache_observation before, after;
    int32_t light = -1;
    VERIFY(mc_world_runtime_light_type_get(world->classes, MC_LIGHT_SKY, &sky, NULL) ==
               MC_WORLD_STORAGE_OK &&
           mc_world_runtime_get_detailed(world, 0, 0, &chunk, NULL) == MC_CHUNK_ACQUIRE_OK &&
           chunk == expected && chunk->data != NULL && chunk->data->skylight != NULL &&
           oc_observe(world, &before) == 0 && before.owned &&
           mc_world_runtime_saved_light(world, sky, 0, 0, 0, &light, &error) ==
               MC_WORLD_STORAGE_OK &&
           error.status == MC_WORLD_STORAGE_OK && light == (chunk->data->skylight[0] & 15) &&
           oc_observe(world, &after) == 0 && after.hits == before.hits + 1);

    /* The same positive hint cannot hide an invalid acquisition context. */
    mc_chunk_pending *pending = world->acquisition.pending;
    const size_t count = pending->count;
    pending->count = pending->capacity + 1u;
    light = -1;
    const mc_world_storage_status status =
        mc_world_runtime_saved_light(world, sky, 0, 0, 0, &light, &error);
    pending->count = count;
    VERIFY(status == MC_WORLD_STORAGE_UNSUPPORTED_STATE && light == -1 &&
           error.acquisition == MC_CHUNK_ACQUIRE_INVALID_ARGUMENT && error.bytecode == 87 &&
           error.provider_bytecode == 6 && oc_observe(world, &before) == 0 &&
           oc_same_observation(&before, &after) && world->active_calls == 0 &&
           world->local_leases == 0);
    return 0;
}

static int oc_propagation_pair(mc_world_runtime *world, mc_chunk_state *expected, bool owned) {
    const mc_world_light_type *block = NULL;
    VERIFY(mc_world_runtime_light_type_get(world->classes, MC_LIGHT_BLOCK, &block, NULL) ==
           MC_WORLD_STORAGE_OK);
    VERIFY(mc_world_runtime_light_list_clear(world, NULL) == MC_WORLD_STORAGE_OK);
    mc_chunk_state *chunk = NULL;
    VERIFY(mc_world_runtime_get_detailed(world, 0, 0, &chunk, NULL) == MC_CHUNK_ACQUIRE_OK &&
           chunk == expected && !chunk->blank && chunk->data != NULL);
    mc_world_chunk *object = mc_world_store_chunk_object(world->fields.w, chunk);
    VERIFY(object != NULL && object->g != NULL && chunk->data->blocks != NULL);
    uint8_t zero[MC_CHUNK_NIBBLE_BYTES] = {0};
    mc_world_chunk_nibble plane = {.a = zero, .length = sizeof(zero)};
    mc_world_chunk_nibble *const original_plane = object->g;
    const mc_light_bounds column = {8, 110, 8, 8, 112, 8};
    const size_t cell = (8u * 16u + 8u) * 128u + 110u;
    uint8_t original_ids[3];
    memcpy(original_ids, chunk->data->blocks + cell, sizeof(original_ids));
    const size_t capacity = chunk->data->blocks_capacity;
    const mc_world_storage_error original_error = world->last_error;
    mc_chunk_provider *const provider = world->fields.v;

    /* Three air cells span two packed bytes. With a shortened plane, use
     * opaque stone so no neighbor read precedes the missing third cell. */
    for (unsigned int scope = 0; scope <= (owned ? 1u : 0u); ++scope) {
        if (scope != 0)
            mc_chunk_provider_cache_mutation_begin(provider);
        for (unsigned int failure = 0; failure < 4; ++failure) {
            mc_light_submit_result submitted;
            VERIFY(mc_world_runtime_light_submit(world, block, &column, false, &submitted, NULL) ==
                       MC_WORLD_STORAGE_OK &&
                   submitted == MC_LIGHT_SUBMIT_APPENDED);
            mc_chunk_provider_cache_observation before, after;
            VERIFY(oc_observe(world, &before) == 0 && before.owned == owned &&
                   before.mutation_depth == scope);
            const mc_world_storage_error sentinel = {MC_WORLD_STORAGE_LIMIT,
                                                     "retained last World error", 19};
            world->last_error = sentinel;
            object->g = failure == 2 ? NULL : &plane;
            plane.length = failure == 3 ? (cell >> 1u) + 1u : sizeof(zero);
            memset(chunk->data->blocks + cell, failure == 3 ? 1 : 0, sizeof(original_ids));
            if (failure == 1 || failure == 2)
                chunk->data->blocks_capacity = MC_CHUNK_BLOCKS - 1u;
            bool more = true;
            mc_world_light_operation_error error;
            const mc_world_storage_status result =
                mc_world_runtime_light_drain(world, SIZE_MAX, &more, &error);
            chunk->data->blocks_capacity = capacity;
            memcpy(chunk->data->blocks + cell, original_ids, sizeof(original_ids));
            object->g = original_plane;

            static const uint64_t expected_gets[] = {25, 3, 2, 6};
            const uint64_t gets = expected_gets[failure];
            VERIFY(oc_observe(world, &after) == 0 && after.owned == owned &&
                   after.mutation_depth == before.mutation_depth &&
                   after.hits == before.hits + (owned && scope == 0 ? gets : 0u) &&
                   after.generic_gets == before.generic_gets + (owned && scope == 0 ? 0u : gets) &&
                   after.misses == before.misses && after.rebuilds == before.rebuilds &&
                   after.map_count == before.map_count && world->active_calls == 0 &&
                   world->local_leases == 0 && world->fields.M == 0);
            mc_world_light_list_view queue;
            VERIFY(mc_world_runtime_light_list_get(world, &queue, NULL) == MC_WORLD_STORAGE_OK &&
                   queue.count == 0);
            if (failure == 0)
                VERIFY(result == MC_WORLD_STORAGE_OK && !more &&
                       error.status == MC_WORLD_STORAGE_OK &&
                       world->last_error.status == sentinel.status &&
                       world->last_error.operation == sentinel.operation &&
                       world->last_error.system_error == sentinel.system_error);
            else if (failure == 1)
                VERIFY(result == MC_WORLD_STORAGE_UNSUPPORTED_STATE && more &&
                       error.drain_bytecode == 82 && error.region_bytecode == 272 &&
                       error.query.bytecode == 0 && error.query.chunk_bytecode == 0 &&
                       error.acquisition.status == MC_CHUNK_ACQUIRE_OK &&
                       error.acquisition.batch.index == SIZE_MAX &&
                       error.acquisition.registry.initializer_pc == -1 &&
                       error.acquisition.tile_entity.registry.initializer_pc == -1 &&
                       strcmp(error.cause.operation, "World block chunk payload") == 0);
            else
                VERIFY(result == MC_WORLD_STORAGE_UNSUPPORTED_STATE && more &&
                       error.drain_bytecode == 82 && error.region_bytecode == 257 &&
                       error.query.bytecode == 105 && error.query.chunk_bytecode == 34 &&
                       strcmp(error.cause.operation, failure == 2
                                                         ? "Chunk query Nibble backing"
                                                         : "Chunk query Nibble index") == 0);
        }
        if (scope != 0)
            mc_chunk_provider_cache_mutation_end(provider);
    }
    world->last_error = original_error;
    return 0;
}

static mc_chunk_callback_result
oc_maintenance_callback(void *owner, const mc_chunk_lifecycle_context *context, bool *result) {
    (void)context;
    unsigned int *calls = owner;
    ++*calls;
    *result = true;
    return MC_CHUNK_CALLBACK_OK;
}

static int oc_idle_maintenance(mc_world_runtime *world) {
    mc_chunk_provider_cache_observation before, after;
    VERIFY(oc_observe(world, &before) == 0 && before.owned && before.map_count > 1 &&
           world->lifecycle.pending->count == 0);
    mc_world_runtime_lifecycle_error error;
    const mc_world_storage_error original = world->last_error;
    const mc_world_storage_error poison = {MC_WORLD_STORAGE_LIMIT, "before maintenance", 2};
    for (unsigned int pass = 0; pass < 2; ++pass) {
        world->last_error = poison;
        const mc_chunk_lifecycle_status result =
            pass == 0 ? mc_world_runtime_maintain_tick(world, &error)
                      : mc_world_runtime_finish_maintenance(world, &error);
        VERIFY(result == MC_CHUNK_LIFECYCLE_OK && error.status == MC_CHUNK_LIFECYCLE_OK &&
               error.cause.status == MC_WORLD_STORAGE_OK &&
               world->last_error.status == MC_WORLD_STORAGE_OK &&
               world->last_error.operation == NULL && world->active_calls == 0 &&
               world->local_leases == 0 && oc_observe(world, &after) == 0 &&
               oc_same_observation(&before, &after));
    }

    /* A replacement callback still runs exactly one tick pass and the owned
     * cache follows the ordinary scope completion path. */
    unsigned int callbacks = 0;
    mc_chunk_lifecycle_context *context = &world->lifecycle;
    const mc_chunk_maintenance_callback callback = context->provider_maintenance;
    void *const owner = context->provider;
    context->provider_maintenance = oc_maintenance_callback;
    context->provider = &callbacks;
    const mc_chunk_lifecycle_status replaced = mc_world_runtime_maintain_tick(world, &error);
    context->provider_maintenance = callback;
    context->provider = owner;
    VERIFY(replaced == MC_CHUNK_LIFECYCLE_OK && callbacks == 1 && oc_observe(world, &after) == 0 &&
           after.owned && after.rebuilds == before.rebuilds + 1 &&
           after.map_count == before.map_count);

    /* A zero count with an invalid ordered history must fail before either
     * native maintenance call, with the same diagnostic and scope cleanup. */
    mc_java_int_set *bad = NULL;
    bool changed = false;
    VERIFY(mc_java_int_set_create(NULL, &bad) == MC_JAVA_INT_SET_OK &&
           mc_java_int_set_add(bad, 12, &changed) == MC_JAVA_INT_SET_OK && changed);
    mc_java_int_set *const history = context->pending->history;
    context->pending->history = bad;
    world->last_error = poison;
    const mc_chunk_lifecycle_status malformed = mc_world_runtime_maintain_tick(world, &error);
    context->pending->history = history;
    mc_java_int_set_free(bad);
    VERIFY(malformed == MC_CHUNK_LIFECYCLE_INVALID_ARGUMENT &&
           error.status == MC_CHUNK_LIFECYCLE_INVALID_ARGUMENT &&
           world->last_error.status == poison.status &&
           world->last_error.operation == poison.operation && oc_observe(world, &before) == 0 &&
           before.owned && before.rebuilds == after.rebuilds + 1 && world->active_calls == 0 &&
           world->local_leases == 0);
    world->last_error = original;
    return 0;
}

static int oc_owned(source_save_fixture *s) {
    VERIFY(oc_index_build() == 0);
    mc_world_runtime *world = s->game.worlds[0];
    mc_chunk_provider_cache_observation initial, loaded, hit, after;
    mc_chunk_state *states[4] = {0}, *got = NULL;
    const uint64_t initial_loads = world->chunk_load_attempts;
    const uint64_t initial_generations = world->chunk_generation_attempts;
    VERIFY(oc_observe(world, &initial) == 0 && initial.owned && initial.index_capacity >= 16 &&
           initial.index_bytes > 0 && initial.rebuilds == 1 && oc_get(s, 0, &states[0]) == 0 &&
           oc_observe(world, &loaded) == 0 && loaded.owned && loaded.map_count == 1 &&
           loaded.insertion_count == 1 && loaded.generic_gets > initial.generic_gets &&
           loaded.misses > initial.misses && loaded.rebuilds > initial.rebuilds &&
           loaded.mutation_depth == 0 && oc_get(s, 0, &got) == 0 && got == states[0] &&
           oc_observe(world, &hit) == 0 && hit.hits == loaded.hits + 1 &&
           hit.generic_gets == loaded.generic_gets && hit.rebuilds == loaded.rebuilds);
    VERIFY(world->chunk_load_attempts == initial_loads + 1 &&
           world->chunk_generation_attempts == initial_generations);
    mc_world_runtime_acquisition_error error;
    VERIFY(mc_chunk_cache_key(0, 0) == mc_chunk_cache_key(32768, 0) &&
           mc_world_runtime_get_detailed(world, 32768, 0, &got, &error) == MC_CHUNK_ACQUIRE_OK &&
           got == states[0] && oc_get(s, 1, &states[1]) == 0 && oc_get(s, 2, &states[2]) == 0 &&
           states[0] != states[1] && states[1] != states[2] && states[0] != states[2]);
    VERIFY(oc_observe(world, &after) == 0 && after.owned && after.map_count == 3 &&
           after.insertion_count == 3 && after.hits >= hit.hits + 1 && after.mutation_depth == 0);
    VERIFY(oc_diagnostics(s, states[0]) == 0 && oc_saved_light_hit(world, states[0]) == 0);
    VERIFY(oc_propagation_pair(world, states[0], true) == 0);
    VERIFY(oc_idle_maintenance(world) == 0);
    VERIFY(oc_presence_contracts(world, states[0]) == 0 && oc_presence_foreign(s) == 0);
    mc_chunk_provider_fields raw = {0};
    VERIFY(mc_chunk_provider_bind_fields(world->fields.v, &raw, &s->error) == MC_WORLD_STORAGE_OK &&
           mc_chunk_cache_validate(raw.cache) && oc_observe(world, &after) == 0 && !after.owned &&
           raw.direct_allocation_bytes == after.direct_bytes);
    VERIFY(oc_presence_contracts(world, states[0]) == 0);
    VERIFY(oc_propagation_pair(world, states[0], false) == 0);
    for (size_t i = 0; i < 3; ++i) {
        VERIFY(raw.cache->entries[i].key == mc_chunk_cache_key(oc_x[i], oc_z[i]) &&
               raw.cache->entries[i].chunk == states[i] && raw.cache->insertions[i] == states[i] &&
               mc_chunk_acquire_get(mc_world_runtime_acquisition(world), oc_x[i], oc_z[i], &got) ==
                   MC_CHUNK_ACQUIRE_OK &&
               got == states[i]);
    }
    VERIFY(mc_chunk_cache_publish(raw.cache, 32768, 0, states[1]) && raw.cache->count == 3 &&
           raw.cache->insertion_count == 4 && raw.cache->insertions[3] == states[1] &&
           oc_get(s, 0, &got) == 0 && got == states[1] &&
           mc_chunk_cache_publish(raw.cache, 0, 0, states[0]) && raw.cache->insertion_count == 5 &&
           raw.cache->insertions[4] == states[0] && oc_get(s, 0, &got) == 0 && got == states[0] &&
           oc_get(s, 3, &states[3]) == 0 && oc_observe(world, &after) == 0 && !after.owned &&
           after.index_capacity == 0 && after.index_bytes == 0 && after.map_count == 4 &&
           after.insertion_count == 6);
    puts("OWNED_CACHE_CASE mode=owned hit=1 miss=1 packed-alias=1 exact-identities=1 "
         "insertion-order=1 generic-equal=1 raw-publish-visible=1");
    return 0;
}

typedef struct oc_progress {
    mc_chunk_cache *cache;
    size_t calls;
    mc_world_save_stage stage;
} oc_progress;

static mc_chunk_callback_result
oc_capture_progress(void *owner, const mc_world_save_context *context, mc_world_save_stage stage) {
    oc_progress *capture = owner;
    ++capture->calls;
    capture->stage = stage;
    capture->cache = context->chunks->cache;
    return MC_CHUNK_CALLBACK_FATAL; /* Before session/metadata/auxiliary/Chunk writes. */
}

static int oc_generic_validation(source_save_fixture *s, mc_chunk_cache *cache,
                                 mc_chunk_state *selected, mc_chunk_state *nonselected) {
    mc_world_runtime *world = s->game.worlds[0];
    mc_chunk_pending *pending = world->acquisition.pending;
    const int32_t key = mc_chunk_cache_key(0, 0);
    bool changed;
    VERIFY(mc_chunk_pending_add(pending, key, &changed) == MC_CHUNK_ACQUIRE_OK && changed);
    const size_t pending_count = pending->count;
    const mc_java_random random = *world->fields.r;
    VERIFY(oc_diagnostics(s, selected) == 0 && pending->count == pending_count &&
           mc_chunk_pending_contains(pending, key) &&
           mc_test_java_random_equal(world->fields.r, &random));

    mc_chunk_state *out = &world->fallback;
    mc_world_runtime_acquisition_error error;
    memset(&error, 0xa5, sizeof(error));
    mc_chunk_data *data = nonselected->data;
    nonselected->data = NULL;
    const mc_chunk_acquire_status invalid_payload =
        mc_world_runtime_get_failure(world, 0, 0, &out, &error);
    nonselected->data = data;
    VERIFY(invalid_payload == MC_CHUNK_ACQUIRE_INVALID_ARGUMENT && out == &world->fallback &&
           error.status == invalid_payload && error.cause.status == MC_WORLD_STORAGE_OK &&
           oc_acquisition_empty_children(&error));

    mc_chunk_state *insertion = cache->insertions[1];
    cache->insertions[1] = NULL;
    const mc_chunk_acquire_status invalid_insertion =
        mc_world_runtime_get_detailed(world, 0, 0, &out, &error);
    cache->insertions[1] = insertion;
    VERIFY(invalid_insertion == invalid_payload && out == &world->fallback &&
           error.status == invalid_insertion && oc_acquisition_empty_children(&error));

    pending->count = pending->capacity + 1u;
    const mc_chunk_acquire_status invalid_pending =
        mc_world_runtime_get_detailed(world, 0, 0, &out, &error);
    pending->count = pending_count;
    VERIFY(invalid_pending == invalid_payload && out == &world->fallback &&
           error.status == invalid_pending && oc_acquisition_empty_children(&error) &&
           mc_chunk_pending_contains(pending, key) &&
           mc_chunk_pending_remove(pending, key, &changed) == MC_CHUNK_ACQUIRE_OK && changed);
    return 0;
}

static int oc_export(source_save_fixture *s, const char *mode) {
    mc_world_runtime *world = s->game.worlds[0];
    mc_chunk_state *states[2] = {0}, *got = NULL;
    mc_chunk_provider_cache_observation before, exported, after;
    VERIFY(oc_get(s, 0, &states[0]) == 0 && oc_get(s, 1, &states[1]) == 0 &&
           oc_observe(world, &before) == 0 && before.owned);
    mc_chunk_cache *escaped = NULL;
    mc_chunk_provider_fields raw = {0};
    if (strcmp(mode, "provider") == 0) {
        VERIFY(mc_chunk_provider_bind_fields(world->fields.v, &raw, &s->error) ==
               MC_WORLD_STORAGE_OK);
        escaped = raw.cache;
    } else if (strcmp(mode, "acquisition") == 0)
        escaped = mc_world_runtime_acquisition(world)->cache;
    else if (strcmp(mode, "lifecycle") == 0)
        escaped = mc_world_runtime_lifecycle(world)->cache;
    else if (strcmp(mode, "saving") == 0)
        escaped = mc_world_runtime_saving(world)->chunks->cache;
    else if (strcmp(mode, "get") == 0 || strcmp(mode, "acquire") == 0) {
        VERIFY((strcmp(mode, "get") == 0
                    ? mc_world_runtime_get(world, 0, 0, &got)
                    : mc_world_runtime_acquire(world, 0, 0, &got)) == MC_CHUNK_ACQUIRE_OK &&
               got == states[0]);
    } else if (strcmp(mode, "progress") == 0) {
        oc_progress progress = {0};
        VERIFY(mc_world_runtime_save_with_progress_detailed(world, false, &progress,
                                                            oc_capture_progress, &s->lifecycle) ==
                   MC_CHUNK_LIFECYCLE_CALLBACK_FAILED &&
               progress.calls == 1 && progress.stage == MC_WORLD_SAVE_LEVEL &&
               progress.cache != NULL);
        escaped = progress.cache;
    } else
        VERIFY(false);
    VERIFY(oc_observe(world, &exported) == 0 && !exported.owned && exported.index_capacity == 0 &&
           exported.index_bytes == 0 && exported.raw_exports > before.raw_exports);
    if (strcmp(mode, "provider") == 0)
        VERIFY(raw.direct_allocation_bytes == exported.direct_bytes);
    if (escaped == NULL) {
        VERIFY(mc_chunk_provider_bind_fields(world->fields.v, &raw, &s->error) ==
               MC_WORLD_STORAGE_OK);
        escaped = raw.cache;
    }
    VERIFY(oc_presence_contracts(world, states[0]) == 0);
    VERIFY(oc_generic_validation(s, escaped, states[0], states[1]) == 0);
    VERIFY(escaped->count == 2 && escaped->insertion_count == 2 &&
           mc_chunk_cache_publish(escaped, 32768, 0, states[1]) && escaped->insertion_count == 3 &&
           escaped->insertions[2] == states[1] && oc_get(s, 0, &got) == 0 && got == states[1]);
    /* The exported descriptor is genuinely caller-mutable. Verify the original
     * defensive generic rejection and restore this one authored edit at once. */
    const int32_t key = escaped->entries[1].key;
    escaped->entries[1].key = escaped->entries[0].key;
    got = states[0];
    mc_world_runtime_acquisition_error detail;
    const mc_chunk_acquire_status invalid =
        mc_world_runtime_get_detailed(world, 0, 0, &got, &detail);
    escaped->entries[1].key = key;
    VERIFY(invalid == MC_CHUNK_ACQUIRE_INVALID_ARGUMENT && got == states[0] &&
           detail.status == invalid && mc_chunk_cache_validate(escaped) &&
           mc_chunk_cache_publish(escaped, 0, 0, states[0]) && oc_get(s, 0, &got) == 0 &&
           got == states[0] && oc_observe(world, &after) == 0 && !after.owned &&
           after.index_capacity == 0 && after.hits == exported.hits &&
           after.rebuilds == exported.rebuilds && after.generic_gets >= exported.generic_gets + 3);
    printf("OWNED_CACHE_CASE mode=%s irreversible-export=1 retained-alias=1 mutation-visible=1 "
           "invalid-generic=1 output-preserved=1 no-rebuild=1\n",
           mode);
    return 0;
}

typedef struct oc_callback_state {
    source_save_fixture *source;
    mc_world_access *access;
    mc_chunk_state *outer, *nested;
    size_t calls;
    bool export_inside, failed;
} oc_callback_state;

static bool oc_callback_check(bool value, const char *expression, int line) {
    ++checks;
    if (!value)
        fprintf(stderr, "owned cache callback line%d check%u: %s\n", line, checks, expression);
    return value;
}

#define OC_CALLBACK(x) oc_callback_check((x), #x, __LINE__)

static bool oc_callback_live_reads(oc_callback_state *state, mc_world_runtime *world) {
    mc_chunk_provider_fields fields = {0};
    mc_chunk_provider_cache_observation before = {0}, after = {0};
    mc_world_runtime_acquisition_error detail;
    unsigned char untouched[sizeof(detail)];
    mc_chunk_state *got = NULL;
    bool ok = OC_CALLBACK(
        mc_chunk_provider_internal_fields(world->fields.v, &fields, NULL) == MC_WORLD_STORAGE_OK &&
        mc_chunk_provider_cache_observe(world->fields.v, &before) && before.map_count == 2 &&
        before.insertion_count == 2 &&
        (state->export_inside ? !before.owned : before.owned && before.mutation_depth > 0));
    if (!ok)
        return false;
    ok = OC_CALLBACK(oc_presence_read(world, 0, 0, true) == 0 &&
                     oc_presence_read(world, 2, 2, true) == 0 &&
                     oc_presence_read(world, 7, 7, false) == 0);
    memset(&detail, 0xa5, sizeof(detail));
    memcpy(untouched, &detail, sizeof(detail));
    ok = OC_CALLBACK(mc_world_runtime_get_failure(world, 2, 2, &got, &detail) ==
                         MC_CHUNK_ACQUIRE_OK &&
                     got == state->nested && memcmp(untouched, &detail, sizeof(detail)) == 0) &&
         ok;

    /* A cause-only GET under the real acquisition can reuse the selected
     * Chunk's packed key and the enclosing World call. */
    const size_t held = world->active_calls;
    const mc_world_storage_error sentinel = {MC_WORLD_STORAGE_LIMIT, "prior callback cause", 37};
    mc_world_storage_error cause = sentinel;
    got = NULL;
    ok = OC_CALLBACK(mc_world_runtime_get_failure_cause(world, 32770, 2, &got, &cause) ==
                         MC_CHUNK_ACQUIRE_OK &&
                     got == state->nested && world->active_calls == held &&
                     cause.status == sentinel.status && cause.operation == sentinel.operation &&
                     cause.system_error == sentinel.system_error) &&
         ok;

    /* A completed same-key publication changes the live map while the outer
     * provider scope's index and count snapshot still precede both loads. */
    const bool replaced = mc_chunk_cache_publish(fields.cache, 0, 0, state->nested);
    const mc_chunk_acquire_status replacement =
        mc_world_runtime_get_failure(world, 0, 0, &got, &detail);
    const bool saw_replacement = replacement == MC_CHUNK_ACQUIRE_OK && got == state->nested &&
                                 memcmp(untouched, &detail, sizeof(detail)) == 0;
    const int replacement_presence = oc_presence_read(world, 0, 0, true);
    const bool restored = mc_chunk_cache_publish(fields.cache, 0, 0, state->outer);
    const mc_chunk_acquire_status original =
        mc_world_runtime_get_failure(world, 0, 0, &got, &detail);
    ok = OC_CALLBACK(replaced && saw_replacement && replacement_presence == 0 && restored &&
                     original == MC_CHUNK_ACQUIRE_OK && got == state->outer &&
                     memcmp(untouched, &detail, sizeof(detail)) == 0) &&
         ok;

    mc_chunk_data *data = state->outer->data;
    state->outer->data = NULL;
    got = state->nested;
    const mc_chunk_acquire_status invalid =
        mc_world_runtime_get_failure(world, 0, 0, &got, &detail);
    const int malformed_presence = oc_presence_read(world, 0, 0, true);
    state->outer->data = data;
    ok = OC_CALLBACK(invalid == MC_CHUNK_ACQUIRE_INVALID_ARGUMENT && malformed_presence == 0 &&
                     got == state->nested && detail.status == invalid &&
                     oc_acquisition_empty_children(&detail)) &&
         ok;
    const mc_chunk_acquire_status missing_output =
        mc_world_runtime_get_failure(world, 0, 0, NULL, &detail);
    ok = OC_CALLBACK(missing_output == MC_CHUNK_ACQUIRE_INVALID_ARGUMENT &&
                     detail.status == missing_output && oc_acquisition_empty_children(&detail) &&
                     mc_chunk_provider_cache_observe(world->fields.v, &after) &&
                     after.map_count == before.map_count &&
                     after.insertion_count == before.insertion_count + 2 &&
                     after.generic_gets == before.generic_gets + 6 && after.hits == before.hits &&
                     after.misses == before.misses && after.rebuilds == before.rebuilds &&
                     after.raw_exports == before.raw_exports && after.owned == before.owned &&
                     after.mutation_depth == before.mutation_depth) &&
         ok;
    if (ok)
        printf("OWNED_CACHE_MUTATION live-count=1 replacement=1 restored=1 invalid-request=1 "
               "missing-output=1 live-key-payload=1 no-rebuild=1 generic-accounting=1 export=%d\n",
               state->export_inside);
    return ok;
}

static mc_world_storage_status oc_added(void *owner, mc_world_runtime *world, mc_entity *entity,
                                        mc_world_storage_error *error) {
    oc_callback_state *state = owner;
    mc_chunk_provider_cache_observation before = {0}, after = {0};
    mc_world_runtime_acquisition_error detail;
    mc_world_storage_error blocked;
    ++state->calls;
    bool ok = OC_CALLBACK(
        state->calls == 1 && entity != NULL && world == state->source->game.worlds[0] &&
        mc_chunk_provider_cache_observe(world->fields.v, &before) && before.owned &&
        before.mutation_depth > 0 &&
        mc_world_runtime_free(world, &blocked) == MC_WORLD_STORAGE_BUSY &&
        mc_world_access_free(state->access, &blocked) == MC_WORLD_STORAGE_BUSY &&
        mc_world_runtime_get_detailed(world, 0, 0, &state->outer, &detail) == MC_CHUNK_ACQUIRE_OK &&
        state->outer != NULL);
    if (ok && state->export_inside) {
        const mc_chunk_acquire_context *escaped = mc_world_runtime_acquisition(world);
        ok = OC_CALLBACK(escaped != NULL && escaped->cache != NULL);
    }
    if (ok)
        ok = OC_CALLBACK(oc_presence_read(world, 2, 2, false) == 0);
    if (ok)
        ok = OC_CALLBACK(
            mc_world_runtime_get_detailed(world, 2, 2, &state->nested, &detail) ==
                MC_CHUNK_ACQUIRE_OK &&
            state->nested != NULL && state->nested != state->outer &&
            mc_chunk_provider_cache_observe(world->fields.v, &after) && after.hits == before.hits &&
            after.generic_gets >= before.generic_gets + 2 && after.rebuilds == before.rebuilds &&
            (state->export_inside ? !after.owned && after.index_capacity == 0
                                  : after.owned && after.mutation_depth == before.mutation_depth));
    if (ok)
        ok = oc_callback_live_reads(state, world);
    if (!ok) {
        state->failed = true;
        *error = (mc_world_storage_error){MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                          "owned cache real entity callback control", 0};
        return error->status;
    }
    *error = (mc_world_storage_error){0};
    return MC_WORLD_STORAGE_OK;
}

static int oc_callback(source_save_fixture *s, bool export_inside) {
    mc_world_runtime *world = s->game.worlds[0];
    oc_callback_state state = {.source = s, .export_inside = export_inside};
    const mc_world_access_callbacks callbacks = {.entity_added = oc_added};
    VERIFY(mc_world_access_create(&callbacks, &state, &state.access, &s->error) ==
               MC_WORLD_STORAGE_OK &&
           mc_world_runtime_add_world_access(world, state.access, &s->error) ==
               MC_WORLD_STORAGE_OK);
    mc_chunk_provider_cache_observation before, after, hit;
    mc_chunk_state *got = NULL;
    VERIFY(oc_observe(world, &before) == 0 && before.owned && oc_get(s, 0, &got) == 0 &&
           !state.failed && state.calls == 1 && got == state.outer &&
           oc_observe(world, &after) == 0 && after.map_count == 2 && after.insertion_count == 4 &&
           after.mutation_depth == 0 &&
           (export_inside
                ? !after.owned && after.index_capacity == 0 && after.rebuilds == before.rebuilds
                : after.owned && after.rebuilds == before.rebuilds + 1));
    VERIFY(
        oc_get(s, 1, &got) == 0 && got == state.nested && oc_observe(world, &hit) == 0 &&
        (export_inside
             ? !hit.owned && hit.hits == after.hits && hit.generic_gets == after.generic_gets + 1
             : hit.owned && hit.hits == after.hits + 1 && hit.generic_gets == after.generic_gets));
    bool removed = false;
    VERIFY(mc_world_runtime_remove_world_access(world, state.access, &removed, &s->error) ==
               MC_WORLD_STORAGE_OK &&
           removed && mc_world_access_free(state.access, &s->error) == MC_WORLD_STORAGE_OK);
    printf("OWNED_CACHE_CASE mode=%s real-entity-callback=1 nested-generic=1 outer-rebuild=%d "
           "callback-export-permanent=%d busy-lifetime=1\n",
           export_inside ? "callback-export" : "callback", !export_inside, export_inside);
    return 0;
}

static int oc_budget(source_save_fixture *s) {
    mc_chunk_provider_cache_observation initial, absent, after;
    VERIFY(oc_observe(s->game.worlds[0], &initial) == 0 && initial.owned &&
           initial.index_bytes > 0 && initial.direct_bytes > initial.index_bytes);
    const size_t base = initial.direct_bytes - initial.index_bytes;
    VERIFY(oc_stop(s) == 0 && oc_open(s, base) == 0 &&
           oc_observe(s->game.worlds[0], &absent) == 0 && !absent.owned &&
           absent.index_capacity == 0 && absent.index_bytes == 0 && absent.direct_bytes == base &&
           absent.raw_exports == 0);
    mc_chunk_state *first = NULL, *again = NULL;
    VERIFY(oc_get(s, 0, &first) == 0 && oc_get(s, 0, &again) == 0 && again == first &&
           oc_observe(s->game.worlds[0], &after) == 0 && !after.owned && after.hits == 0 &&
           after.generic_gets >= absent.generic_gets + 2 && after.direct_bytes == base);
    VERIFY(oc_presence_read(s->game.worlds[0], 0, 0, true) == 0 &&
           oc_presence_read(s->game.worlds[0], 32768, 0, true) == 0 &&
           oc_presence_read(s->game.worlds[0], 7, 7, false) == 0);
    printf("OWNED_CACHE_CASE mode=budget dynamic-base=%zu optional-bytes=%zu exact-base-success=1 "
           "generic-fallback=1 exact-identity=1\n",
           base, initial.index_bytes);
    return 0;
}

static int oc_owner_null(source_save_fixture *s) {
    mc_world_runtime *world = s->game.worlds[0];
    mc_chunk_provider *const owner = world->fields.v;
    mc_chunk_state *resident = NULL, *got = NULL;
    mc_chunk_provider_fields fields;
    mc_chunk_provider_cache_observation before, after;
    VERIFY(oc_get(s, 0, &resident) == 0 &&
           mc_chunk_provider_internal_fields(owner, &fields, NULL) == MC_WORLD_STORAGE_OK &&
           mc_chunk_provider_cache_observe(owner, &before) && before.owned);
    /* The actual Source field may be NULL while the native constructor-bound
     * acquisition descriptor still refers to this live provider's cache. */
    world->fields.v = NULL;
    const mc_chunk_acquire_context *escaped = mc_world_runtime_acquisition(world);
    VERIFY(escaped != NULL && escaped->cache == fields.cache && escaped->world == world &&
           mc_chunk_provider_cache_observe(owner, &after) && !after.owned &&
           after.index_bytes == 0 && after.index_capacity == 0 &&
           after.raw_exports == before.raw_exports + 1 && after.map_count == before.map_count &&
           after.insertion_count == before.insertion_count);
    VERIFY(mc_chunk_cache_publish(escaped->cache, 7, 7, resident));
    mc_world_runtime_acquisition_error *detail = malloc(sizeof(*detail));
    unsigned char *poison = malloc(sizeof(*detail));
    VERIFY(detail != NULL && poison != NULL);
    memset(detail, 0xa5, sizeof(*detail));
    memcpy(poison, detail, sizeof(*detail));
    VERIFY(mc_world_runtime_get_failure(world, 7, 7, &got, detail) == MC_CHUNK_ACQUIRE_OK &&
           got == resident && memcmp(poison, detail, sizeof(*detail)) == 0 &&
           mc_chunk_provider_cache_observe(owner, &after) && !after.owned && after.map_count == 2 &&
           after.insertion_count == 2 && world->active_calls == 0 && world->local_leases == 0);
    world->fields.v = owner;
    VERIFY(oc_presence_read(world, 7, 7, true) == 0);
    free(poison);
    free(detail);
    puts("OWNED_CACHE_CASE mode=owner-null actual-owner=1 null-source-field=1 "
         "descriptor-identity=1 irreversible-export=1 raw-alias=1 sentinels=1 scopes-restored=1");
    return 0;
}

static int oc_copy_open(source_save_fixture *s, mc_world_runtime **out,
                        mc_world_provider **dimension) {
    fixture *f = &s->game;
    mc_world_runtime_construction_limits limits = mc_world_runtime_default_construction_limits();
    limits.max_provider_chunks = 8;
    limits.max_scheduled_entries = 0;
    VERIFY(mc_world_provider_create(0, NULL, dimension, NULL) == MC_WORLD_PROVIDER_OK &&
           mc_world_runtime_allocate_world(MC_WORLD_RUNTIME_CLIENT_COPY, f->classes[0], &limits,
                                           out, &s->error) == MC_WORLD_STORAGE_OK);
    const mc_world_runtime_world_arguments arguments = {
        .name = f->name, .parent = f->worlds[0], .dimension = *dimension};
    VERIFY(mc_world_runtime_construct_world(*out, &arguments, &s->error) == MC_WORLD_STORAGE_OK &&
           (*out)->fields.w == f->worlds[0]->fields.w &&
           (*out)->fields.v != f->worlds[0]->fields.v);
    return 0;
}

static int oc_copy_stop(source_save_fixture *s, mc_world_runtime *world,
                        mc_world_provider *dimension, mc_chunk_state *chunk) {
    mc_chunk_provider_fields fields;
    VERIFY(mc_chunk_provider_internal_fields(world->fields.v, &fields, NULL) ==
               MC_WORLD_STORAGE_OK &&
           mc_world_runtime_retire_entity_containers(world, &s->error) == MC_WORLD_STORAGE_OK);
    mc_chunk_provider_cache_mutation_begin(world->fields.v);
    const bool cleared =
        mc_chunk_cache_init(fields.cache, fields.cache->entries, fields.cache->capacity,
                            fields.cache->insertions, fields.cache->insertion_capacity);
    mc_chunk_provider_cache_mutation_end(world->fields.v);
    VERIFY(cleared && mc_chunk_pending_clear(fields.pending) == MC_CHUNK_ACQUIRE_OK &&
           mc_world_runtime_retire_world(world, &s->error) == MC_WORLD_STORAGE_OK &&
           mc_world_store_retire_chunk(s->game.stores[0], chunk, &s->error) ==
               MC_WORLD_STORAGE_OK &&
           mc_world_runtime_free(world, &s->error) == MC_WORLD_STORAGE_OK);
    mc_world_provider_release(dimension);
    return 0;
}

static int oc_owner_rebind(source_save_fixture *s) {
    mc_world_runtime *world = s->game.worlds[0], *copy = NULL;
    mc_world_provider *dimension = NULL;
    mc_chunk_provider *const owner = world->fields.v;
    mc_chunk_state *resident = NULL, *other = NULL, *loaded = NULL, *got = NULL;
    mc_chunk_provider_fields fields;
    mc_chunk_provider_cache_observation a, b, after_a, after_b;
    mc_world_runtime_acquisition_error *detail = malloc(sizeof(*detail));
    unsigned char *poison = malloc(sizeof(*detail));
    VERIFY(detail != NULL && poison != NULL && oc_get(s, 0, &resident) == 0 &&
           oc_copy_open(s, &copy, &dimension) == 0 &&
           mc_world_runtime_get_detailed(copy, 2, 2, &other, detail) == MC_CHUNK_ACQUIRE_OK &&
           other != NULL && other != resident &&
           mc_chunk_provider_internal_fields(owner, &fields, NULL) == MC_WORLD_STORAGE_OK &&
           mc_chunk_provider_cache_observe(owner, &a) && a.owned &&
           mc_chunk_provider_cache_observe(copy->fields.v, &b) && b.owned);
    world->fields.v = copy->fields.v;
    VERIFY(oc_presence_read(world, 2, 2, true) == 0 && oc_presence_read(world, 0, 0, false) == 0);
    memset(detail, 0xa5, sizeof(*detail));
    memcpy(poison, detail, sizeof(*detail));
    VERIFY(mc_world_runtime_get_failure(world, 0, 0, &got, detail) == MC_CHUNK_ACQUIRE_OK &&
           got == resident && memcmp(poison, detail, sizeof(*detail)) == 0 &&
           mc_chunk_provider_cache_observe(owner, &after_a) && after_a.owned &&
           after_a.hits == a.hits && after_a.generic_gets == a.generic_gets &&
           after_a.rebuilds == a.rebuilds + 1 && after_a.mutation_depth == 0 &&
           mc_chunk_provider_cache_observe(copy->fields.v, &after_b) && !after_b.owned &&
           after_b.generic_gets == b.generic_gets + 1 && after_b.raw_exports == b.raw_exports);
    VERIFY(mc_world_runtime_get_detailed(world, 4, -3, &loaded, detail) == MC_CHUNK_ACQUIRE_OK &&
           loaded != NULL && loaded != resident && loaded != other &&
           mc_chunk_provider_cache_observe(owner, &after_a) && after_a.owned &&
           after_a.map_count == 2 && after_a.mutation_depth == 0 &&
           after_a.rebuilds == a.rebuilds + 2 &&
           mc_chunk_provider_cache_observe(copy->fields.v, &after_b) && !after_b.owned &&
           after_b.generic_gets == b.generic_gets + 2 && after_b.raw_exports == b.raw_exports);
    const mc_chunk_provider_cache_observation dispatched_b = after_b;
    const uint64_t rebuilds = after_a.rebuilds;
    bool result = true;
    VERIFY(mc_world_runtime_maintain_detailed(world, &result, &s->lifecycle) ==
               MC_CHUNK_LIFECYCLE_OK &&
           !result && mc_chunk_provider_cache_observe(owner, &after_a) && after_a.owned &&
           after_a.mutation_depth == 0 && after_a.rebuilds == rebuilds + 1 &&
           mc_chunk_provider_cache_observe(copy->fields.v, &after_b) &&
           oc_same_observation(&dispatched_b, &after_b));
    const mc_chunk_acquire_context *escaped = mc_world_runtime_acquisition(world);
    VERIFY(escaped != NULL && escaped->cache == fields.cache &&
           mc_chunk_provider_cache_observe(owner, &after_a) && !after_a.owned &&
           after_a.raw_exports == a.raw_exports + 1 &&
           mc_chunk_provider_cache_observe(copy->fields.v, &after_b) && !after_b.owned &&
           after_b.raw_exports == b.raw_exports + 1);
    VERIFY(mc_chunk_cache_publish(escaped->cache, 0, 0, loaded));
    memset(detail, 0xa5, sizeof(*detail));
    memcpy(poison, detail, sizeof(*detail));
    VERIFY(mc_world_runtime_get_failure(world, 0, 0, &got, detail) == MC_CHUNK_ACQUIRE_OK &&
           got == loaded && memcmp(poison, detail, sizeof(*detail)) == 0 &&
           world->active_calls == 0 && world->local_leases == 0);
    world->fields.v = owner;
    VERIFY(oc_copy_stop(s, copy, dimension, other) == 0);
    free(poison);
    free(detail);
    puts("OWNED_CACHE_CASE mode=owner-rebind actual-owner=1 current-receiver=1 resident=1 miss=1 "
         "mismatch-discard=1 "
         "lifecycle=1 descriptor-identity=1 conservative-export=1 sentinels=1 scopes-restored=1");
    return 0;
}

typedef struct oc_rebind_progress {
    mc_world_runtime *world;
    mc_chunk_provider *rebound;
    mc_chunk_cache *cache;
    size_t calls;
    bool valid;
} oc_rebind_progress;

static mc_chunk_callback_result oc_rebind_during_progress(void *owner,
                                                          const mc_world_save_context *context,
                                                          mc_world_save_stage stage) {
    oc_rebind_progress *p = owner;
    ++p->calls;
    p->valid = p->calls == 1 && stage == MC_WORLD_SAVE_LEVEL && context->world == p->world &&
               context->chunks->cache == p->cache;
    p->world->fields.v = p->rebound;
    return MC_CHUNK_CALLBACK_FATAL;
}

static int oc_owner_callback(source_save_fixture *s) {
    mc_world_runtime *world = s->game.worlds[0], *copy = NULL;
    mc_world_provider *dimension = NULL;
    mc_chunk_provider *const owner = world->fields.v;
    mc_chunk_state *resident = NULL, *other = NULL, *got = NULL;
    mc_chunk_provider_fields fields;
    mc_chunk_provider_cache_observation before, after, exported;
    mc_world_runtime_acquisition_error *detail = malloc(sizeof(*detail));
    unsigned char *poison = malloc(sizeof(*detail));
    VERIFY(detail != NULL && poison != NULL && oc_get(s, 0, &resident) == 0 &&
           oc_copy_open(s, &copy, &dimension) == 0 &&
           mc_world_runtime_get_detailed(copy, 2, 2, &other, detail) == MC_CHUNK_ACQUIRE_OK &&
           other != NULL &&
           mc_chunk_provider_internal_fields(owner, &fields, NULL) == MC_WORLD_STORAGE_OK &&
           mc_chunk_provider_cache_observe(copy->fields.v, &before) && before.owned);
    oc_rebind_progress progress = {
        .world = world, .rebound = copy->fields.v, .cache = fields.cache};
    VERIFY(mc_world_runtime_save_with_progress_detailed(world, false, &progress,
                                                        oc_rebind_during_progress, &s->lifecycle) ==
               MC_CHUNK_LIFECYCLE_CALLBACK_FAILED &&
           progress.valid && progress.calls == 1 && world->fields.v == copy->fields.v &&
           mc_chunk_provider_cache_observe(owner, &exported) && !exported.owned &&
           mc_chunk_provider_cache_observe(copy->fields.v, &after) &&
           oc_same_observation(&before, &after) && after.owned && after.mutation_depth == 0);
    VERIFY(mc_chunk_cache_publish(progress.cache, 7, 7, resident));
    memset(detail, 0xa5, sizeof(*detail));
    memcpy(poison, detail, sizeof(*detail));
    VERIFY(mc_world_runtime_get_failure(world, 7, 7, &got, detail) == MC_CHUNK_ACQUIRE_OK &&
           got == resident && memcmp(poison, detail, sizeof(*detail)) == 0 &&
           mc_chunk_provider_cache_observe(copy->fields.v, &after) && !after.owned &&
           after.generic_gets == before.generic_gets + 1 &&
           after.raw_exports == before.raw_exports && world->active_calls == 0 &&
           world->local_leases == 0);
    world->fields.v = owner;
    VERIFY(oc_copy_stop(s, copy, dimension, other) == 0);
    free(poison);
    free(detail);
    puts("OWNED_CACHE_CASE mode=owner-callback actual-progress=1 captured-scope=1 "
         "changed-receiver=1 "
         "actual-descriptor=1 no-source-write=1 raw-alias=1 sentinels=1 scopes-restored=1");
    return 0;
}

static int oc_scoped_read(mc_world_runtime *world, int32_t x, int32_t z, mc_chunk_state *expected) {
    mc_world_runtime_acquisition_error *detail = malloc(sizeof(*detail));
    unsigned char *poison = malloc(sizeof(*detail));
    mc_chunk_state *got = NULL;
    VERIFY(detail != NULL && poison != NULL);
    memset(detail, 0xa5, sizeof(*detail));
    memcpy(poison, detail, sizeof(*detail));
    VERIFY(mc_world_runtime_get_failure(world, x, z, &got, detail) == MC_CHUNK_ACQUIRE_OK &&
           got == expected && memcmp(poison, detail, sizeof(*detail)) == 0);
    free(poison);
    free(detail);
    return 0;
}

static int oc_scope_live(source_save_fixture *s) {
    mc_world_runtime *world = s->game.worlds[0];
    mc_chunk_provider *provider = world->fields.v;
    mc_chunk_state *states[4] = {0};
    mc_chunk_provider_fields fields;
    mc_chunk_provider_cache_observation before, scoped, after;
    for (size_t i = 0; i < 3; ++i)
        VERIFY(oc_get(s, i, &states[i]) == 0);
    VERIFY(mc_chunk_provider_internal_fields(provider, &fields, NULL) == MC_WORLD_STORAGE_OK &&
           oc_observe(world, &before) == 0 && before.owned && before.map_count == 3 &&
           before.insertion_count == 3);
    mc_chunk_provider_cache_mutation_begin(provider);
    mc_chunk_provider_cache_mutation_begin(provider);
    VERIFY(oc_scoped_read(world, 32768, 0, states[0]) == 0 && oc_get(s, 3, &states[3]) == 0 &&
           oc_scoped_read(world, 7, 7, states[3]) == 0 &&
           oc_scoped_read(world, 7, 7, states[3]) == 0 && oc_observe(world, &scoped) == 0 &&
           scoped.owned && scoped.mutation_depth == 2 && scoped.map_count == 4 &&
           scoped.insertion_count == 4 && scoped.rebuilds == before.rebuilds &&
           scoped.hits == before.hits && scoped.generic_gets == before.generic_gets + 4);

    /* Authored live-map inputs retain all insertion history. Removing the first
     * entry compacts every remaining ordinal; reinsertion restores the same map
     * count with a different order. No index words or hash policy are exposed. */
    mc_chunk_cache *cache = fields.cache;
    memmove(cache->entries, cache->entries + 1, 3 * sizeof(*cache->entries));
    --cache->count;
    VERIFY(mc_chunk_cache_validate(cache) && oc_presence_read(world, 0, 0, false) == 0 &&
           oc_scoped_read(world, 2, 2, states[1]) == 0 &&
           mc_chunk_cache_publish(cache, 0, 0, states[0]) && cache->count == 4 &&
           cache->insertion_count == 5 && oc_scoped_read(world, 0, 0, states[0]) == 0 &&
           oc_scoped_read(world, 7, 7, states[3]) == 0 &&
           mc_chunk_cache_publish(cache, 4, -3, states[0]) &&
           oc_scoped_read(world, 4, -3, states[0]) == 0 &&
           mc_chunk_cache_publish(cache, 4, -3, states[2]) &&
           oc_scoped_read(world, 4, -3, states[2]) == 0 &&
           mc_chunk_cache_publish(cache, 2, 2, states[1]) && cache->insertion_count == 8 &&
           cache->insertion_count == cache->insertion_capacity);
    unsigned char descriptor[sizeof(*cache)];
    mc_chunk_cache_entry entries[8];
    mc_chunk_state *insertions[8];
    memcpy(descriptor, cache, sizeof(descriptor));
    memcpy(entries, cache->entries, sizeof(entries));
    memcpy(insertions, cache->insertions, sizeof(insertions));
    VERIFY(!mc_chunk_cache_publish(cache, 0, 0, states[1]) &&
           memcmp(descriptor, cache, sizeof(descriptor)) == 0 &&
           memcmp(entries, cache->entries, sizeof(entries)) == 0 &&
           memcmp(insertions, cache->insertions, sizeof(insertions)) == 0 &&
           mc_chunk_cache_validate(cache) && cache->entries[0].chunk == states[1] &&
           cache->entries[1].chunk == states[2] && cache->entries[2].chunk == states[3] &&
           cache->entries[3].chunk == states[0] && cache->insertions[0] == states[0] &&
           cache->insertions[4] == states[0] && cache->insertions[5] == states[0] &&
           cache->insertions[6] == states[2] && cache->insertions[7] == states[1]);
    mc_chunk_provider_cache_mutation_end(provider);
    VERIFY(oc_observe(world, &after) == 0 && after.owned && after.mutation_depth == 1 &&
           after.rebuilds == before.rebuilds && after.hits == before.hits &&
           after.generic_gets == before.generic_gets + 9 &&
           after.raw_exports == before.raw_exports);
    mc_chunk_provider_cache_mutation_end(provider);
    VERIFY(oc_observe(world, &after) == 0 && after.owned && after.mutation_depth == 0 &&
           after.rebuilds == before.rebuilds + 1 && after.map_count == 4 &&
           after.insertion_count == 8 && after.misses == before.misses);
    for (size_t i = 0; i < 4; ++i)
        VERIFY(oc_scoped_read(world, oc_x[i], oc_z[i], states[i]) == 0);
    VERIFY(oc_observe(world, &after) == 0 && after.hits == before.hits + 4 &&
           after.generic_gets == before.generic_gets + 9 && after.rebuilds == before.rebuilds + 1 &&
           world->active_calls == 0 && world->local_leases == 0);
    puts("OWNED_CACHE_CASE mode=scope-live append=1 repeated-new-key=1 packed-alias=1 "
         "compaction=1 same-count-reinsert=1 live-replacement=1 capacity-atomic=1 "
         "insertion-history=1 nested-scope=1 one-final-rebuild=1 sentinels=1");
    return 0;
}

static int oc_scope_presence(source_save_fixture *s) {
    mc_world_runtime *world = s->game.worlds[0];
    mc_chunk_provider *provider = world->fields.v;
    mc_chunk_state *resident = NULL;
    mc_chunk_provider_fields fields;
    mc_chunk_provider_cache_observation before, after;
    VERIFY(oc_get(s, 0, &resident) == 0 &&
           mc_chunk_provider_internal_fields(provider, &fields, NULL) == MC_WORLD_STORAGE_OK);
    mc_chunk_cache *cache = fields.cache;
    mc_chunk_provider_cache_mutation_begin(provider);
    for (int32_t x = 1; x <= 9; ++x)
        VERIFY(mc_chunk_cache_publish(cache, x, 0, resident));
    mc_chunk_provider_cache_mutation_end(provider);
    VERIFY(oc_observe(world, &before) == 0 && before.owned && before.map_count == 10);

    /* A packed alias of a different resident key must count exactly one hit.
     * Neither an absent key nor an invalid live payload may publish a result. */
    VERIFY(mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
    mc_chunk_state *probe = &world->fallback;
    VERIFY(mc_chunk_provider_cache_resident_get(world, 32777, 0, &probe) && probe == resident &&
           oc_observe(world, &after) == 0 && after.hits == before.hits + 1 &&
           after.generic_gets == before.generic_gets && after.misses == before.misses);
    probe = &world->fallback;
    cache->entries[0].chunk = NULL;
    const bool invalid = mc_chunk_provider_cache_resident_get(world, 0, 0, &probe);
    cache->entries[0].chunk = resident;
    VERIFY(!invalid && probe == &world->fallback &&
           !mc_chunk_provider_cache_resident_get(world, 10, 0, &probe) &&
           probe == &world->fallback && oc_observe(world, &before) == 0 &&
           oc_same_observation(&before, &after));
    mc_world_runtime_call_leave(world);

    mc_chunk_provider_cache_mutation_begin(provider);
    mc_chunk_provider_cache_mutation_begin(provider);
    VERIFY(oc_presence_read(world, 32768, 0, true) == 0 &&
           oc_presence_read(world, 10, 0, false) == 0);
    /* A combined presence and GET can use the current recent ordinal
     * during reentry. An invalid pending descriptor still takes the full path. */
    VERIFY(oc_scoped_read(world, 0, 0, resident) == 0 &&
           mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
    mc_chunk_provider_cache_observation warm, hit, refused;
    VERIFY(oc_observe(world, &warm) == 0);
    mc_chunk_state *selected = NULL;
    VERIFY(mc_chunk_provider_cache_resident_get(world, 32768, 0, &selected) &&
           selected == resident && oc_observe(world, &hit) == 0 &&
           hit.generic_gets == warm.generic_gets + 1 && hit.hits == warm.hits &&
           hit.rebuilds == warm.rebuilds);
    const size_t held = world->active_calls;
    const mc_world_storage_error sentinel = {MC_WORLD_STORAGE_LIMIT, "prior scoped cause", 37};
    mc_world_storage_error cause = sentinel;
    selected = NULL;
    VERIFY(mc_world_runtime_get_failure_cause(world, 32768, 0, &selected, &cause) ==
               MC_CHUNK_ACQUIRE_OK &&
           selected == resident && cause.status == sentinel.status &&
           cause.operation == sentinel.operation && cause.system_error == sentinel.system_error &&
           world->active_calls == held && oc_observe(world, &after) == 0 &&
           after.generic_gets == hit.generic_gets + 1 && after.hits == hit.hits &&
           after.mutation_depth == hit.mutation_depth && after.rebuilds == hit.rebuilds);
    const size_t pending_count = fields.pending->count;
    fields.pending->count = fields.pending->capacity + 1;
    const bool invalid_get = mc_chunk_provider_cache_resident_get(world, 0, 0, &selected);
    const bool refused_unchanged = selected == resident && oc_observe(world, &refused) == 0 &&
                                   oc_same_observation(&after, &refused);
    selected = &world->fallback;
    const mc_chunk_acquire_status invalid_scalar =
        mc_world_runtime_get_failure_cause(world, 0, 0, &selected, &cause);
    fields.pending->count = pending_count;
    mc_world_runtime_call_leave(world);
    VERIFY(!invalid_get && refused_unchanged &&
           invalid_scalar == MC_CHUNK_ACQUIRE_INVALID_ARGUMENT && selected == &world->fallback &&
           world->active_calls == held - 1 && cause.status == MC_WORLD_STORAGE_OK &&
           cause.operation == NULL && cause.system_error == 0 && oc_observe(world, &refused) == 0 &&
           refused.generic_gets == after.generic_gets + 1 && refused.hits == after.hits &&
           refused.mutation_depth == after.mutation_depth && refused.rebuilds == after.rebuilds);

    /* Presence is key membership even when an entry has a malformed value. */
    cache->entries[0].chunk = NULL;
    const int null_value = oc_presence_read(world, 0, 0, true);
    cache->entries[0].chunk = resident;
    VERIFY(null_value == 0);

    memmove(cache->entries, cache->entries + 1, 9 * sizeof(*cache->entries));
    --cache->count;
    /* The old slot for x=2 now names x=3. A stale positive hint cannot
     * return that entry or certify absence. The ordinary GET finds x=2. */
    VERIFY(mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
    probe = &world->fallback;
    VERIFY(oc_observe(world, &warm) == 0 &&
           !mc_chunk_provider_cache_resident_get(world, 2, 0, &probe) &&
           probe == &world->fallback && oc_observe(world, &refused) == 0 &&
           oc_same_observation(&warm, &refused) && oc_scoped_read(world, 2, 0, resident) == 0 &&
           mc_chunk_provider_cache_resident_get(world, 2, 0, &probe) && probe == resident &&
           oc_observe(world, &hit) == 0 && hit.generic_gets == warm.generic_gets + 2 &&
           hit.hits == warm.hits);
    mc_world_runtime_call_leave(world);
    VERIFY(oc_presence_read(world, 0, 0, false) == 0 && oc_presence_read(world, 1, 0, true) == 0 &&
           mc_chunk_cache_publish(cache, 10, 0, resident) &&
           oc_presence_read(world, 10, 0, true) == 0 && oc_presence_read(world, 0, 0, false) == 0);
    mc_chunk_provider_cache_mutation_end(provider);
    mc_chunk_provider_cache_mutation_end(provider);
    VERIFY(oc_observe(world, &after) == 0 && after.owned && after.mutation_depth == 0 &&
           after.rebuilds == before.rebuilds + 1 && after.map_count == before.map_count);
    puts("OWNED_CACHE_CASE mode=scope-presence packed-alias=1 key-only=1 live-compaction=1 "
         "new-key=1 miss=1 nested-scope=1 sentinels=1");
    return 0;
}

typedef struct oc_invalid_callback_state {
    source_save_fixture *source;
    mc_chunk_state *outer, *nested;
    mc_chunk_data *saved_data;
    size_t calls;
    bool valid;
} oc_invalid_callback_state;

static mc_world_storage_status oc_invalidate_nonselected(void *owner, mc_world_runtime *world,
                                                         mc_entity *entity,
                                                         mc_world_storage_error *error) {
    oc_invalid_callback_state *p = owner;
    ++p->calls;
    mc_world_runtime_acquisition_error *detail = malloc(sizeof(*detail));
    if (detail == NULL) {
        *error = (mc_world_storage_error){MC_WORLD_STORAGE_LIMIT, "callback test allocation", 0};
        return error->status;
    }
    p->valid = OC_CALLBACK(
        p->calls == 1 && entity != NULL && world == p->source->game.worlds[0] &&
        mc_world_runtime_get_detailed(world, 0, 0, &p->outer, detail) == MC_CHUNK_ACQUIRE_OK &&
        mc_world_runtime_get_detailed(world, 2, 2, &p->nested, detail) == MC_CHUNK_ACQUIRE_OK &&
        p->nested != NULL && p->nested != p->outer && p->nested->data != NULL);
    if (p->valid) {
        p->saved_data = p->nested->data;
        p->nested->data = NULL;
        /* Scoped resident access validates its selected value, not every other
         * entry. The outer generic postcallback validator must still reject. */
        p->valid = OC_CALLBACK(oc_scoped_read(world, 0, 0, p->outer) == 0);
    }
    free(detail);
    *error = (mc_world_storage_error){0};
    return MC_WORLD_STORAGE_OK;
}

static int oc_callback_invalid(source_save_fixture *s) {
    mc_world_runtime *world = s->game.worlds[0];
    oc_invalid_callback_state state = {.source = s};
    mc_world_access *access = NULL;
    const mc_world_access_callbacks callbacks = {.entity_added = oc_invalidate_nonselected};
    mc_world_runtime_acquisition_error *detail = malloc(sizeof(*detail));
    mc_chunk_provider_fields fields;
    mc_chunk_provider_cache_observation before, failed, after;
    mc_chunk_state *got = NULL;
    VERIFY(detail != NULL &&
           mc_world_access_create(&callbacks, &state, &access, &s->error) == MC_WORLD_STORAGE_OK &&
           mc_world_runtime_add_world_access(world, access, &s->error) == MC_WORLD_STORAGE_OK &&
           oc_observe(world, &before) == 0 && before.owned);
    const mc_chunk_acquire_status status = mc_world_runtime_get_detailed(world, 0, 0, &got, detail);
    VERIFY(status == MC_CHUNK_ACQUIRE_STATE_ERROR && detail->status == status && got == NULL &&
           state.calls == 1 && state.valid && state.saved_data != NULL &&
           state.nested->data == NULL && state.outer->active && state.nested->active &&
           oc_observe(world, &failed) == 0 && !failed.owned && failed.index_bytes == 0 &&
           failed.index_capacity == 0 && failed.map_count == 2 && failed.insertion_count == 2 &&
           failed.rebuilds == before.rebuilds && failed.raw_exports == before.raw_exports &&
           world->active_calls == 0 && world->local_leases == 0);
    state.nested->data = state.saved_data;
    VERIFY(mc_chunk_provider_internal_fields(world->fields.v, &fields, NULL) ==
               MC_WORLD_STORAGE_OK &&
           mc_chunk_cache_validate(fields.cache) && fields.cache->entries[0].chunk == state.outer &&
           fields.cache->entries[1].chunk == state.nested &&
           oc_scoped_read(world, 0, 0, state.outer) == 0 && state.calls == 1 &&
           oc_observe(world, &after) == 0 && !after.owned &&
           after.generic_gets == failed.generic_gets + 1 && after.rebuilds == failed.rebuilds &&
           after.map_count == 2 && after.insertion_count == 2);
    bool removed = false;
    VERIFY(mc_world_runtime_remove_world_access(world, access, &removed, &s->error) ==
               MC_WORLD_STORAGE_OK &&
           removed && mc_world_access_free(access, &s->error) == MC_WORLD_STORAGE_OK);
    free(detail);
    puts("OWNED_CACHE_CASE mode=callback-invalid real-entity-callback=1 nested-read=1 "
         "nonselected-invalid=1 outer-full-validation=1 output-preserved=1 partial-publication=1 "
         "discard=1 no-callback-replay=1 sentinels=1 scopes-restored=1");
    return 0;
}

#ifndef MC_OWNED_CACHE_FIXTURE_MAIN
#define MC_OWNED_CACHE_FIXTURE_MAIN main
#endif

int MC_OWNED_CACHE_FIXTURE_MAIN(int argc, char **argv) {
    VERIFY(argc == 3);
    const char *mode = argv[2];
    const bool owned = strcmp(mode, "owned") == 0, budget = strcmp(mode, "budget") == 0;
    const bool callback = strcmp(mode, "callback") == 0,
               callback_export = strcmp(mode, "callback-export") == 0;
    const bool owner_null = strcmp(mode, "owner-null") == 0;
    const bool owner_rebind = strcmp(mode, "owner-rebind") == 0,
               owner_callback = strcmp(mode, "owner-callback") == 0;
    const bool scope_live = strcmp(mode, "scope-live") == 0,
               scope_presence = strcmp(mode, "scope-presence") == 0,
               callback_invalid = strcmp(mode, "callback-invalid") == 0;
    const bool escape = strcmp(mode, "provider") == 0 || strcmp(mode, "acquisition") == 0 ||
                        strcmp(mode, "lifecycle") == 0 || strcmp(mode, "saving") == 0 ||
                        strcmp(mode, "get") == 0 || strcmp(mode, "acquire") == 0 ||
                        strcmp(mode, "progress") == 0;
    VERIFY(owned || budget || callback || callback_export || owner_null || owner_rebind ||
           owner_callback || scope_live || scope_presence || callback_invalid || escape);
    source_save_fixture *source = calloc(1, sizeof(*source));
    VERIFY(source != NULL && ss_setup(source, argv[1]) == 0 &&
           (scope_presence ? oc_open_with_limit(source, SIZE_MAX, 16)
                           : oc_open(source, SIZE_MAX)) == 0);
    const int result = owner_rebind                  ? oc_owner_rebind(source)
                       : owner_callback              ? oc_owner_callback(source)
                       : scope_live                  ? oc_scope_live(source)
                       : scope_presence              ? oc_scope_presence(source)
                       : callback_invalid            ? oc_callback_invalid(source)
                       : owner_null                  ? oc_owner_null(source)
                       : owned                       ? oc_owned(source)
                       : budget                      ? oc_budget(source)
                       : callback || callback_export ? oc_callback(source, callback_export)
                                                     : oc_export(source, mode);
    VERIFY(result == 0 && oc_stop(source) == 0 && ss_finish(source) == 0);
    printf("OWNED_CACHE_FINISH mode=%s checks=%u cleanup=1 genuine-source-world=1\n", mode, checks);
    VERIFY(fflush(stdout) == 0);
    free(source);
    return 0;
}
