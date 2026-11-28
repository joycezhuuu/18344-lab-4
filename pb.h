#ifndef _PB_H_
#define _PB_H_
#include "el.h"
#include "csr.h"
#include "graph.h"

typedef struct { vertex_t src, dst; } pb_edge_t;

typedef struct {
  pb_edge_t *edges;      /* all edges, grouped by bin */
  unsigned long *start;  /* bin b = edges[start[b]] up to edges[start[b+1]-1] */
  unsigned long nbins;
  unsigned long shift;   /* bin number = src >> shift */
  unsigned long num_edges;
} pb_bins_t;

pb_bins_t *pb_bin_EL(el_t *el, unsigned long shift);
void PB_CSR_count_neigh(pb_bins_t *b, csr_offset_t *oa);
void PB_CSR_neigh_pop(pb_bins_t *b, csr_t *csr);
#endif