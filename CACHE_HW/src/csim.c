/*
 * csim.c - Cache simulator (student starter)
 *
 * Implement a set-associative cache simulator that replays Valgrind traces
 * and reports hits, misses, and evictions under LRU, FIFO, and LFU.
 *
 * Required CLI (see README):
 *   ./csim [-hv] -s <s> -E <E> -b <b> -t <trace> [-r lru|fifo|lfu]
 *
 * You must call printSummary(hits, misses, evictions) before exiting.
 */
#include "cachelab.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef enum {
    POLICY_LRU,
    POLICY_FIFO,
    POLICY_LFU
} replacement_policy_t;

typedef struct { 
    int valid;
    unsigned long long tag;
    unsigned long long last_used;
    unsigned long long load_time;
    unsigned long long freq;
} cache_line_t;


typedef struct {
    cache_line_t *lines;
} cache_set_t;

typedef struct {
    cache_set_t *sets;
    int set_count;
    int E;
    int b;
    int s;
} cache_t;

static int verbose = 0;
static int hits = 0;
static int misses = 0;
static int evictions = 0;
static replacement_policy_t policy = POLICY_LRU;
static cache_t cache;

static void printUsage(char *name)
{
    printf("Usage: %s [-hv] -s <num> -E <num> -b <num> -t <file> [-r <policy>]\n", name);
    printf("Options:\n");
    printf("  -h            Print this help message.\n");
    printf("  -v            Optional verbose flag.\n");
    printf("  -s <num>      Number of set index bits.\n");
    printf("  -E <num>      Number of lines per set.\n");
    printf("  -b <num>      Number of block offset bits.\n");
    printf("  -t <file>     Trace file.\n");
    printf("  -r <policy>   Replacement policy: lru, fifo, lfu (default: lru)\n");
    printf("\nExamples:\n");
    printf("  linux>  %s -s 4 -E 2 -b 4 -t test/traces/yi.trace\n", name);
    printf("  linux>  %s -s 2 -E 2 -b 4 -t test/traces/policy.trace -r fifo\n", name);
}

static replacement_policy_t parsePolicy(const char *name)
{
    if (strcmp(name, "lru") == 0) {
        return POLICY_LRU;
    }
    if (strcmp(name, "fifo") == 0) {
        return POLICY_FIFO;
    }
    if (strcmp(name, "lfu") == 0) {
        return POLICY_LFU;
    }
    fprintf(stderr, "Unknown replacement policy: %s\n", name);
    exit(1);
}

/* TODO: allocate the cache data structure for 2^s sets, E lines each. */
static void initCache(int s, int E, int b)
{
    int i, j;
    int set_count = 1 << s;
    cache_line_t* line;

    cache.set_count = set_count;
    cache.E = E;
    cache.b = b;
    cache.s = s;

    cache.sets = malloc(set_count * sizeof(cache_set_t));
    // malloc failure
    if (!cache.sets) {
        fprintf(stderr, "Failed to allocate sets\n");
        exit(EXIT_FAILURE);
    }
    for (i = 0; i < set_count; ++i) {
        cache.sets[i].lines = malloc(E * sizeof(cache_line_t));
        // malloc failure
        if (!cache.sets[i].lines){
            for (int k = 0; k < i; ++k)
                free(cache.sets[k].lines);

            free(cache.sets);

            fprintf(stderr, "Failed to allocate lines\n");
            exit(EXIT_FAILURE);
        }

        for (j=0; j < E; ++j) {
            line = &cache.sets[i].lines[j];
            line->valid = 0;
            line->tag = 0;
            line->last_used = 0;
            line->load_time = 0;
            line->freq = 0;
        }
        
    }
}

/* TODO: free all heap allocations from initCache. */
static void freeCache(void)
{
    int i;
    int set_count = cache.set_count;

    for (i = 0; i < set_count; ++i) 
        free(cache.sets[i].lines);

    free(cache.sets);
}

/*
 * TODO: simulate one memory access at `addr`.
 * Update hits / misses / evictions according to the selected policy.
 * If verbose is set, print a helpful per-access trace line.
 */
static void accessData(unsigned long long addr)
{
    int i;
    unsigned long long set_idx, tag;
    static unsigned long long access_ctr = 0;
    static unsigned long long load_ctr = 0;
    cache_set_t *set;
    cache_line_t *line;

    // extract set index
    set_idx = (addr >> cache.b) & ((1ULL << cache.s) - 1);
    // extract tag
    tag = addr >> (cache.s + cache.b);

    set = &cache.sets[set_idx];
    for (i = 0; i < cache.E; ++i) {
        line = &set->lines[i];
        if (line->valid && line->tag == tag){
            hits++;
            if (verbose)
                printf(" hit");
            switch (policy) {
                case POLICY_LRU:
                    line->last_used = access_ctr++;
                    break;
                case POLICY_LFU:
                    line->freq++;
                    break;
                case POLICY_FIFO:
                    break;
            }
            return;
        }
    }
    misses++;
    for (i = 0; i < cache.E; ++i) {
        line = &set->lines[i];
        if (!line->valid) {
            if (verbose)
                printf(" miss");
            line->valid = 1;
            line->tag = tag;
            line->last_used = access_ctr++;
            line->load_time = load_ctr++;
            line->freq=1;
            return;
        }
    }

    evictions++;
    if (verbose)
        printf(" miss eviction");
    int evict_idx = 0;
    switch (policy) {
        case POLICY_LRU:
            for (int i = 1; i < cache.E; ++i) 
                if (set->lines[i].last_used < set->lines[evict_idx].last_used)
                    evict_idx = i;
            break;
        case POLICY_FIFO:
            for (int i = 1; i < cache.E; ++i)
                if (set->lines[i].load_time < set->lines[evict_idx].load_time)
                    evict_idx=i;
            break;
        case POLICY_LFU:
            for (int i = 1; i < cache.E; ++i)
                if (set->lines[i].freq < set->lines[evict_idx].freq || 
                        (set->lines[i].freq == set->lines[evict_idx].freq &&
                         set->lines[i].load_time < set->lines[evict_idx].load_time))
                    evict_idx=i;
            break;
    }
    line = &set->lines[evict_idx]; 
    line->tag = tag; 
    line->last_used = access_ctr++; 
    line->load_time = load_ctr++; 
    line->freq = 1;
}

/* TODO: replay the Valgrind trace file (ignore I-lines; M counts as two accesses). */
static void replayTrace(const char *tracefile)
{
    FILE *fp;
    char op;
    unsigned long long addr, block_f, block_l, block;
    int size;

    fp = fopen(tracefile, "r");
    if (!fp) {
        fprintf(stderr, "Failed to open tracefile: %s\n", tracefile);
        exit(EXIT_FAILURE);
    }
    while (fscanf(fp, " %c %llx,%d", &op, &addr, &size) == 3) {
        if (op == 'I')
            continue;
        if (verbose)
            printf("%c %llx,%d", op, addr, size);
        block_f = addr >> cache.b;
        block_l = (addr + size - 1) >> cache.b;
        switch (op) {
            // handle M cases accessing twice
            case 'M':
                for (block = block_f; block <= block_l; ++block) 
                    accessData(block << cache.b);
                for (block = block_f; block <= block_l; ++block) 
                    accessData(block << cache.b);
                break;
            case 'L':
            case 'S':
                for (block = block_f; block <= block_l; ++block) 
                    accessData(block << cache.b);
                break;
        }
        if (verbose)
            printf("\n");
    }
    fclose(fp);
}

int main(int argc, char **argv)
{
    int s = -1;
    int E = -1;
    int b = -1;
    char *tracefile = NULL;
    int opt;

    while ((opt = getopt(argc, argv, "hvs:E:b:t:r:")) != -1) {
        switch (opt) {
        case 'h':
            printUsage(argv[0]);
            exit(0);
        case 'v':
            verbose = 1;
            break;
        case 's':
            s = atoi(optarg);
            break;
        case 'E':
            E = atoi(optarg);
            break;
        case 'b':
            b = atoi(optarg);
            break;
        case 't':
            tracefile = optarg;
            break;
        case 'r':
            policy = parsePolicy(optarg);
            break;
        default:
            printUsage(argv[0]);
            exit(1);
        }
    }

    if (s < 0 || E < 1 || b < 0 || tracefile == NULL) {
        printUsage(argv[0]);
        fprintf(stderr, "csim: Missing required command line argument\n");
        exit(1);
    }

    initCache(s, E, b);
    replayTrace(tracefile);
    freeCache();
    printSummary(hits, misses, evictions);
    return 0;
}
