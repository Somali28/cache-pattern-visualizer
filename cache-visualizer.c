#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "stdint.h"
#include "stdbool.h"
#include "math.h"

/* Static Setup */
#define CACHE_SIZE_BYTES 1024
#define CACHE_LINE_SIZE_BYTES 64
#define ASSOCIATIVITY 1

#define NUM_LINES (CACHE_SIZE_BYTES /CACHE_LINE_SIZE_BYTES) // 16
#define NUM_SETS  (NUM_LINES/ASSOCIATIVITY) // 16

#define OFFSET_BITS log2(CACHE_LINE_SIZE_BYTES) // 6
#define INDEX_BITS  log2(NUM_SETS) // 4
#define TAG_BITS    64 - (OFFSET_BITS + INDEX_BITS) // 54

uint64_t address_traces[32] = {
    0x0000000000000000ULL,
    0x0000000000000008ULL,
    0x0000000000000010ULL,
    0x0000000000000020ULL,
    0x0000000000000040ULL,
    0x0000000000000080ULL,
    0x00000000000000C0ULL,
    0x0000000000000100ULL,
    0x0000000000000140ULL,
    0x0000000000000180ULL,
    0x00000000000001C0ULL,
    0x0000000000000200ULL,
    0x0000000000000240ULL,
    0x0000000000000280ULL,
    0x00000000000002C0ULL,
    0x0000000000000300ULL,
    0x0000000000000000ULL,
    0x0000000000000040ULL,
    0x0000000000000080ULL,
    0x00000000000000C0ULL,
    0x0000000000000400ULL,
    0x0000000000000800ULL,
    0x0000000000000C00ULL,
    0x0000000000001000ULL,
    0x0000000000001400ULL,
    0x0000000000001800ULL,
    0x0000000000001C00ULL,
    0x0000000000002000ULL,
    0x0000000000000040ULL,
    0x0000000000000080ULL,
    0x0000000000000100ULL,
    0x0000000000000140ULL
}; /* Mix sequential, same-line, and conflict addresses */

typedef struct
{
    bool valid;
    uint64_t tag;
    uint32_t lru;
} cacheline_e;

typedef struct
{
    cacheline_e lines[ASSOCIATIVITY];
} cacheset_e;

typedef struct 
{
    cacheset_e sets[NUM_SETS];
} cache_e;

typedef enum
{
    MISS = 0,
    HIT
} acceses_result_e;

/* Global Statistics */
uint32_t total_access = 0;
uint32_t cache_hits = 0;
uint32_t cache_misses = 0;

/* Address decoding function */
uint64_t get_index(uint64_t address)
{
    return (address >> (uint64_t)OFFSET_BITS) & (NUM_SETS - 1);
}

uint64_t get_tag(uint64_t address)
{
    return address >> ((uint64_t)OFFSET_BITS + (uint64_t)INDEX_BITS);
}

/* LRU helping functions */

/*Find line with matching tag */
cacheline_e find_line_with_tag(cacheset_e set, uint64_t tag)
{
    for (int i = 0; i < ASSOCIATIVITY; i++)
    {
        if(set.lines[i].valid && set.lines[i].tag == tag)
            return set.lines[i];
    }
    return (cacheline_e){0};
}

/* Choose Eviction Victim LRU*/
cacheline_e choose_lru_victim(cacheset_e set)
{
    uint32_t lru_l = 0;
    cacheline_e line = {0};
    for (int i = 0; i < ASSOCIATIVITY; i++)
    {
        if(set.lines[i].valid == false)
            return set.lines[i];
        else
        {
            if (set.lines[i].lru > lru_l)
            {
                lru_l = set.lines[i].lru;
                line.valid = set.lines[i].valid;
                line.tag = set.lines[i].tag;
                line.lru = set.lines[i].lru;
            }
        }
    }
    return line;
}

/* Update LRU State*/
void update_lru(cacheset_e* set, cacheline_e accessed_line)
{
    for (int i = 0; i < ASSOCIATIVITY; i++)
    {
        if(set->lines[i].tag == accessed_line.tag && set->lines[i].valid)
            set->lines[i].lru = 0;
        else
        {
            if(set->lines[i].valid)
                set->lines[i].lru++;
        }
    }
}

/* Core Cahe access algorithm */
acceses_result_e cache_access(cache_e* cache, uint64_t address)
{
    total_access++;
    uint64_t index = get_index(address);
    uint64_t tag = get_tag(address);

    cacheset_e* set = &cache->sets[index];
    cacheline_e line = find_line_with_tag(*set, tag);

    if(line.valid == 1) /* Matching line exists in cache */
    {
        cache_hits++;
        update_lru(set, line);
        return HIT;
    }
    else /* Line not present in Cache */
    {
        cache_misses++;
        cacheline_e victim = choose_lru_victim(*set);
        victim.valid = true;
        victim.tag = tag;
        update_lru(set, victim);
        return MISS;
    }
}

/* Cache Initialization */
void init_cache(cache_e* cache)
{
    for (int i = 0; i < NUM_SETS; i++)
    {
        for (int j = 0; j < ASSOCIATIVITY; j++)
        {
            cache->sets[i].lines[j].valid = false;
            cache->sets[i].lines[j].tag = 0;
            cache->sets[i].lines[j].lru = 0;
        }
    }
}

int main()
{
    cache_e cache; /* Revisit the variable declaration */
    init_cache(&cache);
    acceses_result_e result;

    for ( int i = 0; i < sizeof(address_traces)/sizeof(address_traces[0]); i++)
    {
        result = cache_access(&cache, address_traces[i]);
        printf("Cache access result : %d, for address %lu\n", result, address_traces[i]);
    }

    /* Final Statistics */
    printf("Total accesses :%d\n", total_access);
    printf("Cache hits     :%d\n", cache_hits);
    printf("Cache misses   :%d\n", cache_misses);
    printf("Miss rate      :%f\n", (float)cache_misses / total_access);
}


