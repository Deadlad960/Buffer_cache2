#ifndef BUFFER_CACHE_INTERNALS_H
#define BUFFER_CACHE_INTERNALS_H

#include "buffer_cache_types.h"

/* --- Hash Queue Operations --- */

/**
 * @file buffer_cache_internals.h
 * @brief Declares internal buffer cache management functions.
 */

/**
 * @brief Computes the hash bucket index for a file and block.
 *
 * @param file_id Identifier of the file.
 * @param block_id Identifier of the block.
 * @param num_buckets Total number of hash buckets.
 * @return Computed hash bucket index, or zero if num_buckets is zero.
 */
size_t hash_func(file_id_t file_id, block_id_t block_id, size_t num_buckets);

/**
 * @brief Searches for a buffer in the appropriate hash queue.
 *
 * @param cache Pointer to the buffer cache.
 * @param file_id Identifier of the requested file.
 * @param block_id Identifier of the requested block.
 * @return Matching buffer header, or NULL if not found.
 */
buffer_header_t* hash_queue_find(buffer_cache_t *cache, file_id_t file_id, block_id_t block_id);

/**
 * @brief Inserts a buffer into its corresponding hash queue.
 *
 * @param cache Pointer to the buffer cache.
 * @param buf Pointer to the buffer header to insert.
 */
void hash_queue_insert(buffer_cache_t *cache, buffer_header_t *buf);

/**
 * @brief Removes a buffer from its hash queue.
 *
 * @param cache Pointer to the buffer cache.
 * @param buf Pointer to the buffer header to remove.
 */
void hash_queue_remove(buffer_cache_t *cache, buffer_header_t *buf);


/* --- Free List Operations --- */

/**
 * @brief Removes the least recently used available buffer.
 *
 * The buffer is removed from the front of the free list.
 *
 * @param cache Pointer to the buffer cache.
 * @return Removed buffer header, or NULL if the free list is empty.
 */
buffer_header_t* free_list_pop(buffer_cache_t *cache);

/**
 * @brief Adds an available buffer to the back of the free list.
 *
 * @param cache Pointer to the buffer cache.
 * @param buf Pointer to the buffer header to insert.
 */
void free_list_push(buffer_cache_t *cache, buffer_header_t *buf);

/**
 * @brief Removes a specific buffer from the free list.
 *
 * @param cache Pointer to the buffer cache.
 * @param buf Pointer to the buffer header to remove.
 */
void free_list_remove(buffer_cache_t *cache, buffer_header_t *buf);

#endif /* BUFFER_CACHE_INTERNALS_H */
