/* What the translated src/cxx files need from the host. */
#include "psx_abi.hh"

/* The C library's free(). The game allocates from its own heap and never calls
   InitHeap or malloc, so there is nothing here to give back. */
extern "C" void builtin_delete(void *) { }
extern "C" void port_panic(const char *format, ...);

/* gcc 2.7.2 calls __builtin_delete for a class with no operator delete. */
void operator delete(void *p) noexcept { builtin_delete(p); }
void operator delete(void *p, unsigned) noexcept { builtin_delete(p); }

/* The table for a class whose own has no known address. The original stores it
   for a moment while a derived constructor or destructor runs; nothing should
   ever call through it. */
extern "C" {
static void UnmappedVirtual() { port_panic("virtual call through a vtable that src/cxx does not name"); }
#define UNMAPPED { 0, 0, (void *)UnmappedVirtual }
PsxVtableEntry PsxVt_unmapped[12] = { { 0, 0, 0 },
    UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED, UNMAPPED };
}
