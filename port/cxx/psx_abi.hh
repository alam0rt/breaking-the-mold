/* PSX gcc 2.7.2 object layouts, for building src/cxx on a modern compiler.
 *
 * A gcc 2.7.2 pointer to member function is {s16 delta, s16 index, pfn}:
 *   index == 0  null
 *   index <  0  pfn is the function; call it on (char *)this + delta
 *   index >  0  pfn holds the offset of the vtable pointer inside the object;
 *               entry index-1 of that table is {s16 delta, s16, fn}
 * A modern compiler uses {fn, adj}. The C half of the port reads and writes the
 * old layout, so src/cxx typedefs such as TickFn become PsxMember on the host.
 *
 * On i386 SysV a non-static member function takes `this` as its first stack
 * argument, so it can be called as, and from, a plain C function.
 */
#ifndef PORT_PSX_ABI_HH
#define PORT_PSX_ABI_HH
#ifndef __i386__
#error "the member-function calling convention below is i386 SysV only"
#endif

#include "view.h"     /* these three for what patches.py puts in */
#include "super.h"
#include "smooth.h"
#include "title.h"
extern "C" { int port_title_start(int stage); int port_title_find(int stage); void port_title_stop_song();   /* title_tour.cc */
void port_title_song(int level, int stage); int port_title_leaves_out(int kind); void *port_title_make_player(void *state);
int port_title_hush(int force); }
extern "C" void port_stage_loaded(void *level);     /* port/cxx/extra/editor_game.cc */

struct PsxVtableEntry { short delta, index; void *fn; };

template <class C, class R, class... A> struct PsxMember {
    short delta, index;
    union { void *fn; short vptrOffset; };

    PsxMember() = default;
    PsxMember(int) : delta(0), index(0), fn(0) { }      /* null */
    template <class D, class S, class... B> PsxMember(S (D::*m)(B...)) {
        struct { void *fn; int adj; } host;
        static_assert(sizeof host == sizeof m, "Itanium member pointer");
        __builtin_memcpy(&host, &m, sizeof host);
        delta = host.adj;
        index = host.fn ? -1 : 0;
        fn = host.fn;
    }
    template <class D, class S, class... B> PsxMember(const PsxMember<D, S, B...> &m)
        : delta(m.delta), index(m.index), fn(m.fn) { }

    explicit operator bool() const { return index != 0; }
    bool operator==(const PsxMember &m) const {
        return index == m.index && (index == 0 || (delta == m.delta && fn == m.fn));
    }
    bool operator!=(const PsxMember &m) const { return !(*this == m); }

    struct Call {
        void *self; void *fn;
        R operator()(A... a) const { return ((R (*)(void *, A...))fn)(self, a...); }
    };
    Call Bind(void *object) const {
        char *self = (char *)object + delta;
        if (index < 0) return Call{self, fn};
        const PsxVtableEntry *table = *(const PsxVtableEntry **)((char *)object + vptrOffset);
        return Call{self + table[index - 1].delta, table[index - 1].fn};
    }
};

template <class O, class C, class R, class... A>
inline typename PsxMember<C, R, A...>::Call operator->*(O *object, const PsxMember<C, R, A...> &m) {
    return m.Bind(object);
}

/* A virtual call: slots count from 1, entry 0 of a table is unused. */
template <class R, class... A> inline R PsxVcall(void *object, void *vptr, int slot, A... a) {
    const PsxVtableEntry &e = ((const PsxVtableEntry *)vptr)[slot];
    return ((R (*)(void *, A...))e.fn)((char *)object + e.delta, a...);
}

/* `delete p`: through the table when the class has a virtual destructor. */
template <class T> inline auto PsxDeleteImpl(T *p, int) -> decltype(p->v_Delete()) { if (p) p->v_Delete(); }
template <class T> inline void PsxDeleteImpl(T *p, long) { delete p; }
template <class T> inline void PsxDelete(T *p) { PsxDeleteImpl(p, 0); }

struct PsxPlace { };
inline void *operator new(unsigned, PsxPlace, void *p) { return p; }
#endif
