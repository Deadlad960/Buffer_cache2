/**
 * @file buffer_cache.c
 * @brief Implements buffer cache operations, hash queues,
 *        free-list management, and buffer flushing.
 */

#include "buffer_cache_internals.h"
#include "buffer_cache.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>


/**
 * @brief Reads a block from the specified file.
 *
 * @param file_id Identifier of the source file.
 * @param block_id Identifier of the block to read.
 * @param data Destination memory for the block contents.
 * @param block_size Number of bytes to read.
 * @return true if the read succeeds, false otherwise.
 *
 * @note This function is currently a placeholder.
 *       Disk I/O implementation is pending.
 */
static bool disk_read(file_id_t file_id, block_id_t block_id, void *data, size_t block_size)
{

}

/**
 * @brief Writes a buffer's data to its corresponding disk block.
 *
 * This function is responsible for writing the contents of a buffer
 * to the specified block of a file on disk.
 *
 * @param file_id Identifier of the file to write to.
 * @param block_id Identifier of the disk block to write.
 * @param data Pointer to the buffer containing the data to write.
 * @param block_size Number of bytes to write to the disk block.
 *
 * @return true if the write operation succeeds, false otherwise.
 *
 * @note Currently, this function is a placeholder and does not perform
 * actual disk I/O.
 */
static bool disk_write(file_id_t file_id, block_id_t block_id, const void *data, size_t block_size)
{

}


/* --- Hash Queue Operations --- */

/* 1. Calculate the hash bucket index */
size_t hash_func(file_id_t file_id, block_id_t block_id, size_t num_buckets)
{
    if (num_buckets == 0)
    {
        return 0;
    }

    uint64_t hash = (uint64_t)file_id * 31 + block_id;

    return (size_t)(hash % num_buckets);
}


/* 2. Find a buffer in the hash queue */
buffer_header_t* hash_queue_find(buffer_cache_t *cache, file_id_t file_id, block_id_t block_id)
{
    if (cache == NULL || cache->num_buckets == 0)
    {
        return NULL;
    }

    size_t index = hash_func(file_id, block_id, cache->num_buckets); // finding total index number

    list_node_t *head = &cache->hash_table[index].head; // ptr of head in the index

    list_node_t *current = head->next;

    while (current != head)
    {
        buffer_header_t *buf =
            (buffer_header_t *)((char *)current -
            offsetof(buffer_header_t, hash_node));

        if (buf->file_id == file_id && buf->block_id == block_id)
        {
            return buf;
        }

        current = current->next;
    }

    return NULL;
}


/* 3. Insert a buffer into its hash queue */
void hash_queue_insert(buffer_cache_t *cache, buffer_header_t *buf)
{
    if (cache == NULL || buf == NULL || cache->num_buckets == 0)
    {
        return;
    }

    list_node_t *node = &buf->hash_node;

    if (node->prev != NULL || node->next != NULL)
    {
        return;
    }

    size_t index = hash_func(buf->file_id, buf->block_id, cache->num_buckets);

    list_node_t *head = &cache->hash_table[index].head;

    /* Insert the node immediately after the head */
    node->next = head->next;
    node->prev = head;

    head->next->prev = node;
    head->next = node;
}


/* 4. Remove a buffer from its hash queue */
void hash_queue_remove(buffer_cache_t *cache, buffer_header_t *buf)
{
    if (cache == NULL || buf == NULL)
    {
        return;
    }

    list_node_t *node = &buf->hash_node;

    if (node->prev == NULL || node->next == NULL)
    {
        return;
    }

    // Connect the previous and next nodes
    node->prev->next = node->next;
    node->next->prev = node->prev;

    node->prev = NULL;
    node->next = NULL;
}


/* --- Free List Operations --- */

/* 1. Take one buffer off the FRONT of the free list (LRU end). */
buffer_header_t *free_list_pop(buffer_cache_t *cache)
{
    if (cache == NULL)
    {
        return NULL;
    }

    list_node_t *head = &cache->free_head;   /* dummy node */
    list_node_t *node = head->next;          /* first real node */

    if (node == head)                        /* head points to itself => empty */
    {
        return NULL;
    }

    /* unlink: make head and the node after "node" point at each other */
    head->next = node->next;
    node->next->prev = head;

    /* clear unlinked pointers for safety */
    node->next = NULL;
    node->prev = NULL;

    return (buffer_header_t *)((char *)node - offsetof(buffer_header_t, free_node));
}


/* 2. Put a buffer on the BACK of the free list (MRU end). */
void free_list_push(buffer_cache_t *cache, buffer_header_t *buf)
{
    if (cache == NULL || buf == NULL)
    {
        return;
    }

    list_node_t *head = &cache->free_head;
    list_node_t *node = &buf->free_node;

    if (node->prev != NULL || node->next != NULL)
    {
        return;
    }

    /* link: old node <-> new node <-> head */
    node->next = head;
    node->prev = head->prev;
    head->prev->next = node;
    head->prev = node;
}


/* 3. Remove a specific buffer from anywhere in the free list (used on cache hit). */
void free_list_remove(buffer_cache_t *cache, buffer_header_t *buf)
{
    if (cache == NULL || buf == NULL)
    {
        return;
    }

    list_node_t *node = &buf->free_node;

    if (node->prev == NULL || node->next == NULL)
    {
        return;
    }

    node->prev->next = node->next;
    node->next->prev = node->prev;

    node->prev = NULL;
    node->next = NULL;
}


/* --- Buffer Cache Operations --- */

buffer_cache_t* buffer_cache_init(size_t num_buffers, size_t num_buckets, size_t block_size)
{
    if (num_buckets == 0 || num_buffers == 0 || block_size == 0)
        return NULL;

    buffer_cache_t *cache = malloc(sizeof(buffer_cache_t));

    if (cache == NULL)
        return NULL;

    cache->num_buckets = num_buckets;
    cache->num_buffers = num_buffers;
    cache->block_size = block_size;
    cache->headers = NULL;
    cache->data_pool = NULL;
    cache->hash_table = NULL;

    /* Initialize free list dummy */
    cache->free_head.next = &cache->free_head;
    cache->free_head.prev = &cache->free_head;

    /* Allocate hash table */
    cache->hash_table = malloc(num_buckets * sizeof(hash_bucket_t));

    if (cache->hash_table == NULL) {
        free(cache);
        return NULL;
    }

    // Initialize every hash bucket
    for (size_t i = 0; i < num_buckets; i++) {
        cache->hash_table[i].head.next =
            &cache->hash_table[i].head;

        cache->hash_table[i].head.prev =
            &cache->hash_table[i].head;
    }

    /* Allocate buffer headers (calloc zeroes out all embedded list pointers to NULL) */
    cache->headers = calloc(num_buffers, sizeof(buffer_header_t));
    if (cache->headers == NULL)
    {
        free(cache->hash_table);
        free(cache);
        return NULL;
    }

    /* Allocate contiguous data block pool */
    cache->data_pool = malloc(num_buffers * block_size);
    if (cache->data_pool == NULL)
    {
        free(cache->headers);
        free(cache->hash_table);
        free(cache);
        return NULL;
    }

    /* Bind each buffer header to its data slot and push onto the free list */
    for (size_t i = 0; i < num_buffers; i++)
    {
        buffer_header_t *buf = &cache->headers[i];
        buf->data = (char *)cache->data_pool + (i * block_size);
        buf->hash_node.next = NULL;
        buf->hash_node.prev = NULL;
        buf->free_node.next = NULL;
        buf->free_node.prev = NULL;

        free_list_push(cache, buf);
    }

    return cache;
}


void buffer_cache_destroy(buffer_cache_t *cache)
{
    if (cache == NULL)
    {
        return;
    }

    free(cache->data_pool);
    free(cache->headers);
    free(cache->hash_table);
    free(cache);
}


buffer_header_t* buffer_read(buffer_cache_t *cache, file_id_t file_id, block_id_t block_id)
{
    if (cache == NULL)
    {
        return NULL;
    }

    /* 1. Search hash queue for the requested block */
    buffer_header_t *buf = hash_queue_find(cache, file_id, block_id);

    if (buf != NULL)
    {
        /* SCENARIO 2: Block is in cache and currently pinned/busy */
        if (buf->pin_count > 0 || (buf->flags & BUFFER_PINNED))
        {
            buf->pin_count++;
            buf->touch_count++;
            return buf;
        }

        /* SCENARIO 1: Block is in cache and free (unpinned) */
        free_list_remove(cache, buf);
        buf->pin_count = 1;
        buf->touch_count++;
        buf->flags |= BUFFER_PINNED;
        return buf;
    }

    /* 2. Cache Miss: pop the LRU buffer from the front of the free list */
    buffer_header_t *victim = free_list_pop(cache);

    /* SCENARIO 5: Free list is empty (all buffers are currently pinned) */
    if (victim == NULL)
    {
        return NULL;
    }

    /* SCENARIO 4: Victim buffer is dirty — flush old contents to disk before reusing */
    if (victim->flags & BUFFER_DIRTY)
    {
        if (!disk_write(victim->file_id, victim->block_id, victim->data, cache->block_size))
        {
            /* Write failed: put dirty buffer back and abort */
            free_list_push(cache, victim);
            return NULL;
        }
        victim->flags &= ~BUFFER_DIRTY;
    }

    /* SCENARIO 3 (and continuation of Scenario 4): Evict old block & load new block */
    if (victim->flags & BUFFER_VALID)
    {
        hash_queue_remove(cache, victim);
    }

    victim->file_id = file_id;
    victim->block_id = block_id;
    victim->flags = BUFFER_CLEAN;
    victim->pin_count = 0;
    victim->touch_count = 0;

    if (!disk_read(file_id, block_id, victim->data, cache->block_size))
    {
        /* Disk read failed: return clean invalid buffer to free list */
        free_list_push(cache, victim);
        return NULL;
    }

    victim->flags = (BUFFER_VALID | BUFFER_PINNED);
    victim->pin_count = 1;
    victim->touch_count = 1;
    hash_queue_insert(cache, victim);

    return victim;
}


void buffer_release(buffer_cache_t *cache, buffer_header_t *buf, bool dirty)
{
    if (cache == NULL || buf == NULL)
    {
        return;
    }

    if (dirty)
    {
        buf->flags |= BUFFER_DIRTY;
    }

    if (buf->pin_count > 0)
    {
        buf->pin_count--;
    }

    if (buf->pin_count == 0)
    {
        buf->flags &= ~BUFFER_PINNED;

        /* Keep valid block on hash queue and push to MRU (back) of free list */
        free_list_push(cache, buf);
    }
}


bool buffer_flush(buffer_cache_t *cache, buffer_header_t *buf)
{
    /* Prevents a Segmentation Fault */
    if (cache == NULL || buf == NULL)
    {
        return false;
    }

    if (!(buf->flags & BUFFER_VALID) || !(buf->flags & BUFFER_DIRTY))
    {
        /* Nothing new to save */
        return true;
    }

    if (!disk_write(buf->file_id, buf->block_id, buf->data, cache->block_size))
    {
        return false;
    }

    buf->flags &= ~BUFFER_DIRTY;
    return true;
}


size_t buffer_flush_all(buffer_cache_t *cache)
{
    if (cache == NULL)
    {
        return 0;
    }

    size_t flushed = 0;

    for (size_t i = 0; i < cache->num_buffers; i++)
    {
        buffer_header_t *buf = &cache->headers[i];

        if ((buf->flags & BUFFER_VALID) && (buf->flags & BUFFER_DIRTY))
        {
            if (buffer_flush(cache, buf))
            {
                flushed++;
            }
        }
    }

    return flushed;
}
