/*
 * An EntityBase that nothing is derived from in this file, so the compiler made
 * out-of-line copies of its destructor and of its delete operator. Every file
 * that includes the entity classes has such a pair at its end.
 */
#ifndef PLAIN_HH
#define PLAIN_HH
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
#endif
