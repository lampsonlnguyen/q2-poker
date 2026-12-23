/* The file name of every effect (sfx.h). */
#include "sfx.h"
const char *const sfx_files[SFX_COUNT] = {
    "",
#define SFX_NAME(id, file) file,
    SFX_LIST(SFX_NAME)
#undef SFX_NAME
};
