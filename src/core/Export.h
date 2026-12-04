#pragma once
#include <QtGlobal>

// Sous Windows, une DLL doit déclarer explicitement ce qu'elle exporte (classes Qt comprises).
#if defined(PRISMA_CORE_LIBRARY)
#  define PRISMA_EXPORT Q_DECL_EXPORT
#else
#  define PRISMA_EXPORT Q_DECL_IMPORT
#endif
