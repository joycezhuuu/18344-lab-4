/*
 * Copyright 2002-2020 Intel Corporation.
 * 
 * This software is provided to you as Sample Source Code as defined in the accompanying
 * End User License Agreement for the Intel(R) Software Development Products ("Agreement")
 * section 1.L.
 * 
 * This software and the related documents are provided as is, with no express or implied
 * warranties, other than those that are expressly stated in the License.
 */

/*! @file
 *  This file contains an ISA-portable cache simulator
 *  data cache hierarchies
 */


#include "pin.H"

#include <iostream>
#include <fstream>
#include <cassert>

#include "cache.h"

using std::cerr;
using std::endl;
using std::string;

/* ===================================================================== */
/* Commandline Switches */
/* ===================================================================== */

KNOB<string> KnobOutputFile(KNOB_MODE_WRITEONCE,    "pintool",
    "o", "memhier.stats", "specify dcache file name");
KNOB<UINT32> KnobL1CacheSize(KNOB_MODE_WRITEONCE, "pintool",
    "l1c","2", "cache size in kilobytes");
KNOB<UINT32> KnobL1LineSize(KNOB_MODE_WRITEONCE, "pintool",
    "l1b","64", "cache block size in bytes");

KNOB<UINT32> KnobSetBits(KNOB_MODE_WRITEONCE, "pintool",
    "s","5", "number of set bits");
KNOB<UINT32> KnobAssociativity(KNOB_MODE_WRITEONCE, "pintool",
    "E","2", "cache associativity");
KNOB<UINT32> KnobBlockBits(KNOB_MODE_WRITEONCE, "pintool",
    "b","6", "number of block bits");
KNOB<string> KnobPolicy(KNOB_MODE_WRITEONCE, "pintool",
    "p","lru", "replacement policy (random, lru, bit-plru)");

//add L2 knobs
KNOB<UINT32> KnobL2SetBits(KNOB_MODE_WRITEONCE, "pintool",
    "l2s","7", "L2 number of set bits");
KNOB<UINT32> KnobL2Associativity(KNOB_MODE_WRITEONCE, "pintool",
    "l2E","4", "L2 cache associativity");
KNOB<UINT32> KnobL2BlockBits(KNOB_MODE_WRITEONCE, "pintool",
    "l2b","6", "L2 number of block bits");
KNOB<string> KnobL2Policy(KNOB_MODE_WRITEONCE, "pintool",
    "l2p","lru", "L2 replacement policy (random, lru, bit-plru)");

KNOB<string> KnobL1Write(KNOB_MODE_WRITEONCE, "pintool", "wp", "write-back",
        "L1 write policy (write-back, write-through)");
KNOB<string> KnobL2Write(KNOB_MODE_WRITEONCE, "pintool", "l2wp", "write-back",
        "L2 write policy (write-back, write-through)");
/* ===================================================================== */

INT32 Usage()
{
    cerr <<
        "This tool is a cache simulator.\n"
        "\n";

    cerr << KNOB_BASE::StringKnobSummary();

    cerr << endl;

    return -1;
}

static bool roi_active = false;
static unsigned roi_begins = 0;
static unsigned roi_ends = 0;

static VOID BeginRoi() {
    ++roi_begins;
    roi_active = true;
}

static VOID EndRoi() {
    roi_active = false;
    ++roi_ends;
}

static VOID InstrumentRoi(IMG img, VOID *) {
    if (!IMG_IsMainExecutable(img))
        return;

    RTN begin = RTN_FindByName(img, "lab4_roi_begin");
    if (RTN_Valid(begin)) {
        RTN_Open(begin);
        RTN_InsertCall(begin, IPOINT_BEFORE, AFUNPTR(BeginRoi), IARG_END);
        RTN_Close(begin);
    }

    RTN end = RTN_FindByName(img, "lab4_roi_end");
    if (RTN_Valid(end)) {
        RTN_Open(end);
        RTN_InsertCall(end, IPOINT_BEFORE, AFUNPTR(EndRoi), IARG_END);
        RTN_Close(end);
    }
}

/* ===================================================================== */

VOID Load(ADDRINT addr, UINT32 size, ADDRINT instAddr)
{
    if (roi_active)
        mhLoad((void *)addr, size, (void *)instAddr);
}

/* ===================================================================== */

VOID Store(ADDRINT addr, UINT32 size, ADDRINT instAddr)
{
    if (roi_active)
        mhStore((void *)addr, size, (void *)instAddr);
}


/* ===================================================================== */

VOID Instruction(INS ins, void * v)
{
    UINT32 memOperands = INS_MemoryOperandCount(ins);

    // Instrument each memory operand. If the operand is both read and written
    // it will be processed twice.
    // Iterating over memory operands ensures that instructions on IA-32 with
    // two read operands (such as SCAS and CMPS) are correctly handled.
    for (UINT32 memOp = 0; memOp < memOperands; memOp++)
    {
        const UINT32 size = INS_MemoryOperandSize(ins, memOp);
        
        if (INS_MemoryOperandIsRead(ins, memOp))
        {
                // map sparse INS addresses to dense IDs
          const ADDRINT iaddr = INS_Address(ins);

          INS_InsertPredicatedCall(
                        ins, IPOINT_BEFORE,  (AFUNPTR) Load,
                        IARG_MEMORYOP_EA, memOp,
                        IARG_UINT32, size,
                        IARG_ADDRINT, iaddr,
                        IARG_END);
        }
        
        if (INS_MemoryOperandIsWritten(ins, memOp))
        {
          const ADDRINT iaddr = INS_Address(ins);

          INS_InsertPredicatedCall(
                        ins, IPOINT_BEFORE,  (AFUNPTR) Store,
                        IARG_MEMORYOP_EA,memOp,
                        IARG_UINT32, size,
                        IARG_ADDRINT, iaddr,
                        IARG_END);
        }
    }
}

/* ===================================================================== */

VOID Fini(int code, VOID * v)
{

    std::ofstream out(KnobOutputFile.Value().c_str());

    const size_t a1 = l1_cache->accesses;
    const size_t h1 = l1_cache->hits;
    const size_t m1 = l1_cache->misses; 

    const size_t a2 = l2_cache->accesses;
    const size_t h2 = l2_cache->hits;
    const size_t m2 = l2_cache->misses; 

    // const UINT32 s = KnobSetBits.Value();
    // const UINT32 E = KnobAssociativity.Value();
    // const UINT32 b = KnobBlockBits.Value();

    out << "[L1]" << std::endl;
    out << "Set bits (s): " << KnobSetBits.Value() << std::endl;
    out << "Associativity (E): " << KnobAssociativity.Value() << std::endl;
    out << "Block bits (b): " << KnobBlockBits.Value() << std::endl;
    out << "Line size (B): " << (1u << KnobBlockBits.Value()) << std::endl;
    out << "Cache size (KB): " << ((double)(1u << KnobSetBits.Value()) * KnobAssociativity.Value() * (1u << KnobBlockBits.Value())) / 1024.0 << std::endl;
    out << "Policy: " << KnobPolicy.Value() << std::endl;
    out << "Total Accesses: " << a1 << std::endl;
    out << "Hits: " << h1 << std::endl;
    out << "Misses: " << m1 << std::endl;
    out << "Hit Rate: " << (a1 ? (double)h1 / a1 : 0.0) << std::endl;
    out << "Miss Rate: " << (a1 ? (double)m1 / a1 : 0.0) << std::endl;

    out << "[L2]" << std::endl;
    out << "Set bits (s): " << KnobL2SetBits.Value() << std::endl;
    out << "Associativity (E): " << KnobL2Associativity.Value() << std::endl;
    out << "Block bits (b): " << KnobL2BlockBits.Value() << std::endl;
    out << "Line size (B): " << (1u << KnobL2BlockBits.Value()) << std::endl;
    out << "Cache size (KB): " << ((double)(1u << KnobL2SetBits.Value()) * KnobL2Associativity.Value() * (1u << KnobL2BlockBits.Value())) / 1024.0 << std::endl;
    out << "Policy: " << KnobL2Policy.Value() << std::endl;
    out << "Total Accesses: " << a2 << std::endl;
    out << "Hits: " << h2 << std::endl;
    out << "Misses: " << m2 << std::endl;
    out << "Hit Rate: " << (a2 ? (double)h2 / a2 : 0.0) << std::endl;
    out << "Miss Rate (local): " << (a2 ? (double)m2 / a2 : 0.0) << std::endl;

    out << "[Overall]" << std::endl;
    out << "Global Miss Rate (L2 misses / all accesses): " << (a1 ? (double)m2 / a1 : 0.0) << std::endl;

    out << "ROI begins: " << roi_begins << ", ROI ends: " << roi_ends << '\n';
    out.close();
}

/* ===================================================================== */

//move to a helper function
static replacement_policy_t parsePolicy(const string& p){
    if (p == "lru") {
        return POLICY_LRU;
    } else if (p == "bit-plru") {
        return POLICY_BIT_PLRU;
    } else {
        return POLICY_RANDOM;
    }
}

int main(int argc, char *argv[])
{
    PIN_InitSymbols();

    if( PIN_Init(argc,argv) )
    {
        return Usage();
    }

    // Extract the values
    size_t s = KnobSetBits.Value();
    size_t E = KnobAssociativity.Value();
    size_t b = KnobBlockBits.Value();
    string policyStr = KnobPolicy.Value();

    l1_cache = new_cache(s, E, b);
    l1_cache->policy = parsePolicy(policyStr);
    l1_cache->wpolicy = (KnobL1Write.Value() == "write-through") ? WRITE_THROUGH : WRITE_BACK;

    // if (policyStr == "lru") {
    //     l1_cache->policy = POLICY_LRU;
    // } else if (policyStr == "bit-plru") {
    //     l1_cache->policy = POLICY_BIT_PLRU;
    // } else {
    //     l1_cache->policy = POLICY_RANDOM;
    // }
    
    l2_cache = new_cache(KnobL2SetBits.Value(), KnobL2Associativity.Value(), KnobL2BlockBits.Value());
    l2_cache->policy = parsePolicy(KnobL2Policy.Value());
    l2_cache->wpolicy = (KnobL2Write.Value() == "write-through") ? WRITE_THROUGH : WRITE_BACK;

    IMG_AddInstrumentFunction(InstrumentRoi, 0);
    INS_AddInstrumentFunction(Instruction, 0);
    PIN_AddFiniFunction(Fini, 0);

    // Never returns

    PIN_StartProgram();
    
    return 0;
}

/* ===================================================================== */
/* eof */
/* ===================================================================== */
