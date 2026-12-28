#include <stdint.h>
uint64_t lab_cb(uint64_t x);
uint64_t lab_magic(uint64_t x){return lab_cb(x);}
