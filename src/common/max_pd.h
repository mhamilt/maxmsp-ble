//
//  max_pd.h
//  max-ble
//
//  Created by admin on 18/12/2026.
//

#ifndef max_pd_h
#define max_pd_h

#if defined(MAXMSP)
    #include "ext.h"
    #include "ext_proto.h"
    #include "MaxObject.h"
#elif defined(PD)
    #include "m_pd.h"
#endif

#ifdef MAXMSP

    #define MAIN_RETURN int
    #define MAIN C74_EXPORT main
    #define MAIN_EXPORT

#elif defined(PD)

    #define MAIN_RETURN void
    #define MAIN myexternal_setup
    #define MAIN_EXPORT __attribute__((visibility("default")))

#endif


#if defined(PD)
#define listout(x) outlet_new((t_object *)(x), &s_list)
#define object_alloc(c) ((void *)pd_new(c))
#define A_LONG A_FLOAT
#define A_SYM A_SYMBOL
#define method t_method
#define sysmem_freeptr(ptr) free(ptr)
#define t_atom_long t_float

static inline long atom_gettype(const t_atom *a)
{
    return a->a_type;
}

static inline long atom_getlong(const t_atom *a)
{
    return (long)atom_getfloat(a);
}

static inline t_symbol *atom_getsym(const t_atom *a)
{
    return atom_getsymbol(a);
}

static inline void atom_setsym(t_atom *a, t_symbol *s)
{
    SETSYMBOL(a, s);
}

static inline void atom_setlong(t_atom *a, t_atom_long value)
{
    SETFLOAT(a, (t_float)value);
}

static inline t_atom *pd_atom_array_alloc(long count)
{
    if (count <= 0)
        return NULL;

    return (t_atom *)getbytes(
        (size_t)count * sizeof(t_atom)
    );
}

static inline void pd_atom_array_free(t_atom *array, long count)
{
    if (array)
        freebytes(array, (size_t)count * sizeof(t_atom));
}

#endif

#endif /* max_pd_h */
