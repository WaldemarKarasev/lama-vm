#pragma once

extern "C" {

#include <gc.h>
#include <runtime.h>
#include <runtime_common.h>

// GC stack boundaries
extern std::size_t __gc_stack_top;
extern std::size_t __gc_stack_bottom;

// Lama std functions
int Lwrite(int n);
int Lread(void);

int Llength(void *p);
int LtagHash(char *s);

void *Belem(void *p, int index);

int Btag(void *p, int tag, int count);
int Barray_patt(void *p, int count);

void *Bsta(void *value, int index, void *object);

char *de_hash(int hash);
}