#ifndef COMPILER_MSVC
 #define COMPILER_MSVC 0
#endif

#ifndef COMPILER_CLANG
 #define COMPILER_CLANG 0
#endif

#if !COMPILER_MSVC && !COMPILER_CLANG
 #if defined(_MSC_VER)
  #undef  COMPILER_MSVC
  #define COMPILER_MSVC 1
  #if _MSVC_LANG >= 202002L
   #define CPP_VER 20
  #elif _MSVC_LANG >= 201703L
   #define CPP_VER 17
  #endif
 #elif defined(__clang__)
  #undef  COMPILER_CLANG
  #define COMPILER_CLANG 1
  #if __cplusplus >= 202002L
   #define CPP_VER 20
  #elif __cplusplus >= 201703L
   #define CPP_VER 17
  #endif
 #endif
 // TODO - Detect more compilers!
#endif

#if CPP_VER >= 20
 #define CONST_FN consteval
#else
 #define CONST_FN constexpr
#endif
