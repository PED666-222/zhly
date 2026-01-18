/**
 * @file priority_queue.h
 * @brief Static memory priority queue implementation
 * @author Auto-generated
 * @date 2025-06-19
 */

#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Maximum capacity of the priority queue
 * This can be modified at compile time to suit your needs
 */
#ifndef PQ_MAX_CAPACITY
#define PQ_MAX_CAPACITY 100
#endif

/**
 * @brief Priority queue element structure
 * Stores the data and its priority
 */
typedef struct {
    void *data;
    int priority;
} pq_element_t;

/**
 * @brief Priority queue structure with static memory allocation
 */
typedef struct {
    pq_element_t elements[PQ_MAX_CAPACITY];
    size_t size;
    size_t capacity;
    bool is_min_heap;  // true for min-heap, false for max-heap
} priority_queue_t;

/**
 * @brief Comparison function type for custom data comparison
 * @param a First element
 * @param b Second element
 * @return Negative if a < b, 0 if a == b, positive if a > b
 */
typedef int (*pq_compare_fn_t)(const void *a, const void *b);

/**
 * @brief Initialize a priority queue
 * @param pq Pointer to the priority queue
 * @param is_min_heap true for min-heap (lowest priority first), false for max-heap
 * @return true on success, false on failure
 */
bool pq_init(priority_queue_t *pq, bool is_min_heap);

/**
 * @brief Insert an element into the priority queue
 * @param pq Pointer to the priority queue
 * @param data Pointer to the data to insert
 * @param priority Priority of the element
 * @return true on success, false if queue is full
 */
bool pq_insert(priority_queue_t *pq, void *data, int priority);

/**
 * @brief Extract the highest/lowest priority element
 * @param pq Pointer to the priority queue
 * @param data Pointer to store the extracted data
 * @param priority Pointer to store the extracted priority
 * @return true on success, false if queue is empty
 */
bool pq_extract(priority_queue_t *pq, void **data, int *priority);

/**
 * @brief Peek at the highest/lowest priority element without removing it
 * @param pq Pointer to the priority queue
 * @param data Pointer to store the peeked data
 * @param priority Pointer to store the peeked priority
 * @return true on success, false if queue is empty
 */
bool pq_peek(const priority_queue_t *pq, void **data, int *priority);

/**
 * @brief Check if the priority queue is empty
 * @param pq Pointer to the priority queue
 * @return true if empty, false otherwise
 */
bool pq_is_empty(const priority_queue_t *pq);

/**
 * @brief Check if the priority queue is full
 * @param pq Pointer to the priority queue
 * @return true if full, false otherwise
 */
bool pq_is_full(const priority_queue_t *pq);

/**
 * @brief Get the current size of the priority queue
 * @param pq Pointer to the priority queue
 * @return Current number of elements
 */
size_t pq_size(const priority_queue_t *pq);

/**
 * @brief Get the capacity of the priority queue
 * @param pq Pointer to the priority queue
 * @return Maximum number of elements
 */
size_t pq_capacity(const priority_queue_t *pq);

/**
 * @brief Clear all elements from the priority queue
 * @param pq Pointer to the priority queue
 */
void pq_clear(priority_queue_t *pq);

/**
 * @brief Update the priority of an element (if data pointer matches)
 * @param pq Pointer to the priority queue
 * @param data Pointer to the data whose priority to update
 * @param new_priority New priority value
 * @return true on success, false if element not found
 */
bool pq_update_priority(priority_queue_t *pq, void *data, int new_priority);

#ifdef __cplusplus
}
#endif

#endif /* PRIORITY_QUEUE_H */
