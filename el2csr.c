#include <stdio.h>
#include <stdlib.h>
#include "el.h"
#include "csr.h"
#include "graph.h"
#include "pb.h"


/*Convert an input edge list in the file in argv[1] into a csr in the file in
 * argv[2]*/
int main(int argc, char *argv[]){

  if( argc < 3 || argc > 4 ){
    fprintf(stderr,"Usage: pb <input edge list file> <output csr file> [log2 bin size in vertices\n");
    exit(-1);
  }
  el_t *el = init_el_file(argv[1]);

  //bin covers 2^shift vertices
  //default 2^12 = 4096 vertices
  unsigned long shift = 12;
  if (argc == 4)
    shift = strtoul(argv[3], NULL, 10);

  lab4_roi_begin();

  /*This is an argument to CSR_count_neigh*/  
  csr_offset_t *g_oa = CSR_alloc_offset_array(MAX_VTX);

  /*TODO: insert a call to your implementation of pb_bin_EL(el,...)
          which should populate your bins.
  */
  // printf("Binning edges...");
  pb_bins_t *bins = pb_bin_EL(el, shift);
  // printf("Done.\n");

  // printf("Counting neighbors...");
  /*TODO: replace this call with a call to your PB_CSR_count_neigh(...)*/
  // CSR_EL_count_neigh(el,g_oa);
  PB_CSR_count_neigh(bins, g_oa);
  // printf("Done.\n");

  /*g_oa contains offsets counted from edge list*/

  /*Sequential accumulation round*/ 
  // printf("Accumulating neighbor counts...");
  csr_t *csr = CSR_alloc();
  csr->na = CSR_alloc_neigh_array(el->num_edges+1); //
  csr->oa = g_oa;

  /*Need a spare one of these for output later*/
  csr_offset_t *oa_out = CSR_alloc_offset_array(MAX_VTX);
  CSR_cumul_neigh_count(csr->oa, oa_out);
  // printf("Done.\n");


  /*Done with bin read for neighbor count.  Now bin read for neighbor pop*/

  // printf("Populating neighbors...");
  /*TODO: replace this call with a call to your PB_CSR_neigh_pop(...)*/
  // CSR_EL_neigh_pop(el,csr);
  PB_CSR_neigh_pop(bins, csr);
  lab4_roi_end();
  // printf("Done.\n");
 
 
  /*Put the "output" OA into the CSR to use in output*/  
  csr->oa = oa_out;
  CSR_out(argv[2],el->num_edges,csr);
  return 0;
 
}
