/**
 * @file priority_queue.c
 * @brief Static memory priority queue implementation
 * @author Auto-generated
 * @date 2025-06-19
 */

#include "priority_queue.h"
#include <string.h>

/**
 * @brief Get the parent index in the heap
 */
static inline size_t get_parent(size_t index) {
    return (index - 1) / 2;
}

/**
 * @brief Get the left child index in the heap
 */
static inline size_t get_left_child(size_t index) {
    return 2 * index + 1;
}

/**
 * @brief Get the right child index in the heap
 */
static inline size_t get_right_child(size_t index) {
    return 2 * index + 2;
}

/**
 * @brief Swap two elements in the priority queue
 */
static void swap_elements(priority_queue_t *pq, size_t i, size_t j) {
    pq_element_t temp = pq->elements[i];
    pq->elements[i] = pq->elements[j];
    pq->elements[j] = temp;
}

/**
 * @brief Compare two elements based on priority and heap type
 */
static bool should_swap(const priority_queue_t *pq, size_t parent, size_t child) {
    if (pq->is_min_heap) {
        return pq->elements[parent].priority > pq->elements[child].priority;
    } else {
        return pq->elements[parent].priority < pq->elements[child].priority;
    }
}

/**
 * @brief Bubble up an element to maintain heap property
 */
static void bubble_up(priority_queue_t *pq, size_t index) {
    while (index > 0) {
        size_t parent = get_parent(index);
        if (!should_swap(pq, parent, index)) {
            break;
        }
        swap_elements(pq, parent, index);
        index = parent;
    }
}

/**
 * @brief Bubble down an element to maintain heap property
 */
static void bubble_down(priority_queue_t *pq, size_t index) {
    while (true) {
        size_t left = get_left_child(index);
        size_t right = get_right_child(index);
        size_t target = index;

        // Find the element that should be at the current position
        if (left < pq->size && should_swap(pq, target, left)) {
            target = left;
        }
        if (right < pq->size && should_swap(pq, target, right)) {
            target = right;
        }

        if (target == index) {
            break;  // Heap property satisfied
        }

        swap_elements(pq, index, target);
        index = target;
    }
}

bool pq_init(priority_queue_t *pq, bool is_min_heap) {
    if (pq == NULL) {
        return false;
    }

    pq->size = 0;
    pq->capacity = PQ_MAX_CAPACITY;
    pq->is_min_heap = is_min_heap;

    // Initialize all elements to NULL/0
    memset(pq->elements, 0, sizeof(pq->elements));

    return true;
}

bool pq_insert(priority_queue_t *pq, void *data, int priority) {
    if (pq == NULL || data == NULL || pq->size >= pq->capacity) {
        return false;
    }

    // Add the new element at the end
    pq->elements[pq->size].data = data;
    pq->elements[pq->size].priority = priority;
    
    // Bubble up to maintain heap property
    bubble_up(pq, pq->size);
    
    pq->size++;
    return true;
}

bool pq_extract(priority_queue_t *pq, void **data, int *priority) {
    if (pq == NULL || data == NULL || priority == NULL || pq->size == 0) {
        return false;
    }

    // Get the root element (highest/lowest priority)
    *data = pq->elements[0].data;
    *priority = pq->elements[0].priority;

    // Move the last element to the root
    pq->size--;
    if (pq->size > 0) {
        pq->elements[0] = pq->elements[pq->size];
        bubble_down(pq, 0);
    }

    return true;
}

bool pq_peek(const priority_queue_t *pq, void **data, int *priority) {
    if (pq == NULL || data == NULL || priority == NULL || pq->size == 0) {
        return false;
    }

    *data = pq->elements[0].data;
    *priority = pq->elements[0].priority;
    return true;
}

bool pq_is_empty(const priority_queue_t *pq) {
    return (pq == NULL) ? true : (pq->size == 0);
}

bool pq_is_full(const priority_queue_t *pq) {
    return (pq == NULL) ? true : (pq->size >= pq->capacity);
}

size_t pq_size(const priority_queue_t *pq) {
    return (pq == NULL) ? 0 : pq->size;
}

size_t pq_capacity(const priority_queue_t *pq) {
    return (pq == NULL) ? 0 : pq->capacity;
}

void pq_clear(priority_queue_t *pq) {
    if (pq != NULL) {
        pq->size = 0;
        memset(pq->elements, 0, sizeof(pq->elements));
    }
}

bool pq_update_priority(priority_queue_t *pq, void *data, int new_priority) {
    if (pq == NULL || data == NULL || pq->size == 0) {
        return false;
    }

    // Find the element with matching data pointer
    for (size_t i = 0; i < pq->size; i++) {
        if (pq->elements[i].data == data) {
            int old_priority = pq->elements[i].priority;
            pq->elements[i].priority = new_priority;

            // Restore heap property
            if ((pq->is_min_heap && new_priority < old_priority) ||
                (!pq->is_min_heap && new_priority > old_priority)) {
                bubble_up(pq, i);
            } else if ((pq->is_min_heap && new_priority > old_priority) ||
                       (!pq->is_min_heap && new_priority < old_priority)) {
                bubble_down(pq, i);
            }
            return true;
        }
    }
    return false;  // Element not found
}
