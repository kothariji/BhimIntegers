// Second translation unit for test_compile.cpp: including the header twice in one program
// must link without duplicate-symbol errors. Uses the default global names (v1 style).
#include "../BhimInteger.h"

int fromSecondTranslationUnit() {
    return factBhim(5).to<int>();
}
