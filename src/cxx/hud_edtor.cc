/*
 * @symbol _vt.10ChildOwner     D_8001050C
 * @symbol _vt.14ChildOwnerBase D_8001060C
 * @symbol _._10ChildOwner      EntityDestructor_DestroyAllChildEntities
 */
#include "game.hh"

/* Not derived from EntityBase: its destructor ends on its own vtable. */
struct ChildOwnerBase {
    u8 p00[0x18];
    HEAP_DELETE
    virtual ~ChildOwnerBase() { }
};
struct ChildOwner : ChildOwnerBase {
    s32 p1C;
    EntityBase *a[9];                       /* 20 */
    EntityBase *b[3], *c[3];                /* 44, 50 */
    EntityBase *d[13];                      /* 5C */
    s32 p90;
    EntityBase *e[3];                       /* 94 */
    ~ChildOwner();
};

ChildOwner::~ChildOwner() {
    delete a[0];
    delete a[1];
    delete a[2];
    delete a[3];
    delete a[4];
    delete a[5];
    delete a[6];
    delete a[7];
    delete a[8];
    for (u8 i = 0; i < 3; i++) {
        delete b[i];
        delete c[i];
    }
    delete d[0];
    delete d[1];
    delete d[2];
    delete d[3];
    delete d[4];
    delete d[5];
    delete d[6];
    delete d[7];
    delete d[8];
    delete d[9];
    delete d[10];
    delete d[11];
    delete d[12];
    delete e[0];
    delete e[1];
    delete e[2];
}
