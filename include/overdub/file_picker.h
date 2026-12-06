#ifndef OVERDUB_FILE_PICKER_H
#define OVERDUB_FILE_PICKER_H

#include "abi.h"
#include "nuklear.h"

MOD_EXTERN_C_BEGIN

MOD_API nk_bool
file_picker_init(struct nk_file_picker *picker);

MOD_EXTERN_C_END

#endif /* OVERDUB_FILE_PICKER_H */
