#include "types.h"

U64 knight_attacks[64];

void generate_knight_attacks() {
    for (int i = 0; i < 64; i++) {
        knight_attacks[i] = static_cast<U64>((i << 3) | 1);
    }
}