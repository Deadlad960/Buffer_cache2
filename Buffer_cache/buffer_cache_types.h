#ifndef BUFFER_CACHE_TYPES_H
#define BUFFER_CACHE_TYPES_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * @file buffer_cache_types.h
 * @brief Defines the data types and structures used by the buffer cache.
 */

/**
 * @brief Identifies a file managed by the buffer cache.
 */
typedef uint32_t file_id_t;
/**
 * @brief Identifies a block within a file.
 */
typedef uint64_t block_id_t;

/**
 * @brief Represents the state of a buffer using bit flags.
 */
typedef enum {
    BUFFER_CLEAN   = 0,   /**< Buffer has no pending modifications. */
    BUFFER_DIRTY   = 1,  /**< Buffer contains modified data. */
    BUFFER_PINNED  = 2,   /**< Buffer is currently in use. */
    BUFFER_VALID   = 4    /**< Buffer contains valid cached data. */
} buffer_flags_t;

/**
 * @brief Represents a node in a doubly-linked list.
 *
 * Used by the hash queues and free list.
 */
typedef struct list_node {
    struct list_node *prev; /**< Pointer to the previous node. */
    struct list_node *next; /**< Pointer to the next node. */
} list_node_t;

/**
 * @brief Describes an individual buffer in the buffer cache.
 *
 * Stores block identification, status flags, pin information,
 * data pointer, and embedded list nodes.
 */
typedef struct buffer_header {

    file_id_t file_id;  /**< Identifier of the associated file. */
    block_id_t block_id;  /**< Identifier of the cached block. */


    uint32_t flags;  /**< Current buffer state flags. */
    uint32_t pin_count;   /**< Number of active references to this buffer. */
    uint32_t touch_count;        /**< Number of recorded buffer accesses. */


    /* Payload */
    void *data;                 /**< Pointer to the block data in memory. */

    /* Embedded List Nodes (Allows node to exist on multiple lists concurrently) */
    list_node_t hash_node;     /**< Node used for hash queue membership. */
    list_node_t free_node;      /**< Node used for free list membership. */
} buffer_header_t;

/**
 * @brief Represents one bucket in the hash table.
 */
typedef struct hash_bucket {
    list_node_t head;           /**< Sentinel node for the doubly-linked hash queue. */
} hash_bucket_t;

/**
 * @brief Main control structure of the buffer cache.
 *
 * Manages buffer headers, data storage, hash table,
 * and the free list.
 */
typedef struct buffer_cache {
    size_t block_size;           /**< Size of each data block in bytes. */
    size_t num_buffers;         /**< Total number of buffers in the cache. */
    size_t num_buckets;           /**< Total number of hash table buckets. */

    buffer_header_t *headers;   /**< Array containing buffer headers. */
    void *data_pool;            /**< Contiguous memory pool for buffer data. */


    hash_bucket_t *hash_table;  /**< Hash table containing buffer queues. */
    list_node_t free_head;       /**< Sentinel node for the free list. */
} buffer_cache_t;

#endif /* BUFFER_CACHE_TYPES_H */
