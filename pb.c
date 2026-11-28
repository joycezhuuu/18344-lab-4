#include <stdlib.h>
#include <string.h>
#include "pb.h"

pb_bins_t *pb_bin_EL(el_t *el, unsigned long shift){
  pb_edge_t *in = (pb_edge_t *)el->el;
  unsigned long m = el->num_edges;

  pb_bins_t *b = malloc(sizeof *b);
  b->shift = shift;
  b->num_edges = m;
  b->nbins = ((MAX_VTX - 1) >> shift) + 1;
  b->start = calloc(b->nbins + 1, sizeof(unsigned long));
  b->edges = malloc(m * sizeof(pb_edge_t));

  for(unsigned long i = 0; i < m; i++)
    b->start[(in[i].src >> shift) + 1]++;
  for(unsigned long i = 0; i < b->nbins; i++)
    b->start[i+1] += b->start[i];

  unsigned long *next = malloc(b->nbins * sizeof(unsigned long));
  memcpy(next, b->start, b->nbins * sizeof(unsigned long));
  for(unsigned long i = 0; i < m; i++)
    b->edges[next[in[i].src >> shift]++] = in[i];
  free(next);
  return b;
}

void PB_CSR_count_neigh(pb_bins_t *b, csr_offset_t *oa){
  memset(oa, 0, MAX_VTX * sizeof(csr_offset_t));
  for(unsigned long i = 0; i < b->num_edges; i++)
    oa[b->edges[i].src]++;
}

void PB_CSR_neigh_pop(pb_bins_t *b, csr_t *csr){
  csr_offset_t *oa = csr->oa;
  csr_vertex_t *na = csr->na;
  for(unsigned long i = 0; i < b->num_edges; i++){
    vertex_t src = b->edges[i].src;
    na[oa[src]] = b->edges[i].dst;
    oa[src]++;
  }
}