/**
 * @mainpage Buffer Cache Management System
 *
 * @section intro Introduction
 * The Buffer Cache Management System manages buffers that store
 * blocks of file data in memory. It provides an interface for
 * reading, releasing, and flushing cached buffers.
 *
 * @section features Main Features
 * - Buffer cache initialization and destruction.
 * - Reading file blocks into memory.
 * - Hash table for locating cached buffers.
 * - Free list for managing available buffers.
 * - Dirty buffer tracking.
 * - Buffer pinning to prevent active buffers from being reused.
 * - Flushing individual buffers or the entire cache.
 *
 * @section architecture System Architecture
 *
 * The system consists of the following components:
 *
 * - **Buffer Cache:** Maintains the overall cache configuration.
 * - **Buffer Headers:** Store metadata about cached blocks.
 * - **Hash Table:** Allows buffers to be located using file and block IDs.
 * - **Free List:** Tracks buffers available for reuse.
 *
 * @section workflow Typical Workflow
 * 1. Initialize the buffer cache using buffer_cache_init().
 * 2. Request a block using buffer_read().
 * 3. Access or modify the buffer data.
 * 4. Release the buffer using buffer_release().
 * 5. Flush modified data using buffer_flush() or buffer_flush_all().
 * 6. Destroy the cache using buffer_cache_destroy().
 *
 * @section api Public API
 * - buffer_cache_init()
 * - buffer_cache_destroy()
 * - buffer_read()
 * - buffer_release()
 * - buffer_flush()
 * - buffer_flush_all()
 *
 * @section limitations Current Limitations
 * The disk_read() and disk_write() functions are currently placeholders.
 * Actual disk I/O operations have not yet been implemented.
 *
 * @section generation Generating Documentation
 * Run the following command from the project directory:
 *
 * @code
 * doxygen Doxyfile
 * @endcode
 *
 * Open docs/html/index.html in a web browser to view the generated
 * documentation.
 */
#ifndef BUFFER_CACHE_H
#define BUFFER_CACHE_H

#include "buffer_cache_types.h"

/**
 * Initializes the buffer cache memory pool, hash table, free list, and LRU list.
 *
 * @param num_buffers Total number of buffer slots to allocate.
 * @param num_buckets Number of hash buckets (ideally a prime or power of 2 > num_buffers).
 * @param block_size  Size of individual data blocks in bytes.
 * @return Pointer to initialized buffer cache control structure, or NULL on failure.
 */
buffer_cache_t* buffer_cache_init(size_t num_buffers, size_t num_buckets, size_t block_size);

/**
 * Destroys the buffer cache, freeing all allocated heap memory.
 *
 * @param cache Pointer to the buffer cache.
 */
void buffer_cache_destroy(buffer_cache_t *cache);

/**
 * @brief Acquires a buffer for a specified file and block.
 *
 * Searches the hash table for an existing cached block.
 * On a cache hit, pins the existing buffer.
 * On a cache miss, selects an available buffer using the LRU
 * free-list policy, writes back dirty data if necessary,
 * and loads the requested block.
 *
 * @param cache Pointer to the buffer cache.
 * @param file_id Identifier of the requested file.
 * @param block_id Identifier of the requested block.
 *
 * @return Pointer to the pinned buffer on success.
 * @return NULL if the cache is invalid, no available buffer
 *         exists, or a disk operation fails.
 */
buffer_header_t* buffer_read(buffer_cache_t *cache, file_id_t file_id, block_id_t block_id);

/**
 * @brief Releases a previously pinned buffer.
 *
 * Marks the buffer as dirty if its data has been modified, then
 * decreases its pin count. When the pin count reaches zero, the
 * buffer is unpinned and added to the back (MRU position) of the
 * free list. The buffer remains in the hash queue.
 *
 * @param cache Pointer to the buffer cache.
 * @param buf Pointer to the buffer header to release.
 * @param dirty Set to true if the buffer's data has been modified.
 *
 * @note If cache or buf is NULL, the function returns without
 * performing any operation.
 */
void buffer_release(buffer_cache_t *cache, buffer_header_t *buf, bool dirty);

/**
 * Forces a writeback of a dirty buffer to disk without evicting it.
 *
 * @param cache Pointer to the buffer cache.
 * @param buf   Pointer to the buffer header to flush.
 * @return true on success, false on I/O error.
 */
bool buffer_flush(buffer_cache_t *cache, buffer_header_t *buf);

/**
 * Flushes all dirty buffers in the cache to disk.
 *
 * @param cache Pointer to the buffer cache.
 * @return Number of buffers successfully written.
 */
size_t buffer_flush_all(buffer_cache_t *cache);

#endif /* BUFFER_CACHE_H */
