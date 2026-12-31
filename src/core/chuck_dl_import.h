// Temporary descriptor for built-in registrations. The type checker copies
// the signature and documentation. Query-owned descriptors stay separate.
#ifndef CHUCK_DL_IMPORT_H
#define CHUCK_DL_IMPORT_H

#include "chuck_dl.h"
#include <memory>

class Chuck_DL_ImportFunc
{
public:
    void operator =( Chuck_DL_Func * next ) { m_func.reset( next ); }
    Chuck_DL_Func * operator ->() const { return m_func.get(); }
    operator Chuck_DL_Func *() const { return m_func.get(); }

private:
    std::unique_ptr<Chuck_DL_Func> m_func;
};

#endif
