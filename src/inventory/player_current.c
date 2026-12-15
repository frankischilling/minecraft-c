#include "mc/inventory/player_current.h"
#include "../item/stack/source_internal.h"
#include "internal.h"
#include "player/source_internal.h"

#include <string.h>

static mc_inventory_status current_result(mc_inventory_current_error *error,
                                          mc_inventory_status status, const char *operation,
                                          bool native_policy) {
    if (error != NULL) {
        error->status = status;
        error->operation = operation;
        error->native_policy = native_policy;
    }
    return status;
}

mc_inventory_status mc_inventory_player_current(mc_inventory_player *inventory,
                                                const mc_item_stack **out,
                                                mc_inventory_current_error *error) {
    if (error != NULL)
        memset(error, 0, sizeof(*error));
    if (inventory == NULL || out == NULL || !inv_side_valid(inventory->side))
        return current_result(error, MC_INVENTORY_INVALID_ARGUMENT,
                              "Player current Stack native owner/output", true);
    if (inventory->active || inventory->terminal_sealed)
        return current_result(error, MC_INVENTORY_BUSY, "Player current Stack active inventory",
                              true);
    if (inventory->side != MC_REGISTRY_CLIENT)
        return current_result(error, MC_INVENTORY_UNIMPLEMENTED_DEPENDENCY,
                              "Player current Stack client source scope", true);
    inventory->active = true;
    const int32_t selected = inventory->selected;
    if (error != NULL) {
        error->source_entered = true;
        error->selected = selected;
        error->site = (mc_inventory_site){"ix", "b", "()Liz;", 1};
    }
    mc_inventory_status status = MC_INVENTORY_OK;
    if (selected >= 9 || selected < 0) {
        *out = NULL;
        if (error != NULL)
            error->site.pc = 27;
    } else {
        if (error != NULL) {
            error->array_read = true;
            error->site.pc = 24;
        }
        if (inventory->main_slots == NULL)
            status = current_result(error, MC_INVENTORY_NULL_REFERENCE,
                                    "actual ix.b null main array", false);
        else {
            *out = inventory->main_slots[(size_t)selected];
            if (error != NULL)
                error->site.pc = 25;
        }
    }
    if (status == MC_INVENTORY_OK) {
        current_result(error, MC_INVENTORY_OK, NULL, false);
        if (error != NULL)
            error->source_returned = true;
    }
    inventory->active = false;
    return status;
}

mc_inventory_status mc_inventory_player_consume(mc_inventory_player *inventory, int32_t item_id,
                                                bool *out, mc_inventory_consume_error *error) {
    mc_inventory_consume_error frame = {.slot = -1, .native_policy = true};
    bool entered = false;
    if (inventory == NULL || out == NULL || !inv_side_valid(inventory->side)) {
        frame.cause =
            inv_error(MC_INVENTORY_INVALID_ARGUMENT, "Player consume actual native owner/output",
                      MC_REGISTRY_CLIENT, NULL, NULL, NULL, NULL, 0);
    } else if (inventory->active || inventory->terminal_sealed) {
        frame.cause.status = MC_INVENTORY_BUSY;
        frame.cause.operation = "Player consume active inventory";
    } else if (inventory->side != MC_REGISTRY_CLIENT) {
        frame.cause.status = MC_INVENTORY_UNIMPLEMENTED_DEPENDENCY;
        frame.cause.operation = "Player consume client source scope";
    } else {
        entered = true;
        inventory->active = true;
        frame.source_entered = true;
        for (int32_t slot = 0; slot < 36; ++slot) {
            frame.site = (mc_inventory_site){"ix", "f", "(I)I", 7};
            if (inventory->main_slots == NULL) {
                frame.native_policy = false;
                frame.cause =
                    inv_error(MC_INVENTORY_NULL_REFERENCE, "Player consume search null main array",
                              inventory->side, "ix", "fx", "f", "(I)I", 7);
                inv_frame(&frame.cause, inventory->side, "ix", "fx", "c", "(I)Z", 2);
                frame.cause.source_exception = true;
                frame.cause.exception_class = "java/lang/NullPointerException";
                goto done;
            }
            ++frame.searched;
            mc_item_stack *stack = inventory->main_slots[(size_t)slot];
            if (stack == NULL)
                continue;
            frame.site.pc = 26;
            int32_t id;
            const mc_item_stack_status read = mc_item_stack_source_id_get(stack, &id);
            if (read != MC_ITEM_STACK_OK) {
                (void)inv_stack(&frame.cause, read, "Player consume actual Stack ID read");
                goto done;
            }
            if (id == item_id) {
                frame.slot = slot;
                frame.found = true;
                break;
            }
        }
        frame.site = (mc_inventory_site){"ix", "c", "(I)Z", frame.found ? 19 : 11};
        if (!frame.found) {
            *out = false;
        } else {
            mc_item_stack *stack = inventory->main_slots[(size_t)frame.slot];
            mc_item_stack_status status =
                mc_item_stack_source_count_get(stack, &frame.count_before);
            if (status != MC_ITEM_STACK_OK) {
                (void)inv_stack(&frame.cause, status, "Player consume actual Stack count read");
                goto done;
            }
            frame.count_after = mc_java_i32_sub(frame.count_before, 1);
            frame.site.pc = 25;
            status = mc_item_stack_source_count_set(stack, frame.count_after);
            if (status != MC_ITEM_STACK_OK) {
                (void)inv_stack(&frame.cause, status, "Player consume actual Stack count store");
                goto done;
            }
            frame.count_stored = frame.cause.mutation_reached = true;
            if (frame.count_after <= 0) {
                frame.site.pc = 37;
                inventory->main_slots[(size_t)frame.slot] = NULL;
                mc_item_stack_release(stack);
                frame.slot_cleared = true;
            }
            *out = true;
            frame.site.pc = 39;
        }
        frame.source_returned = true;
        frame.native_policy = false;
    }
done:
    if (entered)
        inventory->active = false;
    if (error != NULL)
        *error = frame;
    return frame.cause.status;
}
