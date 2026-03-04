#include <gtest/gtest.h>
#include "types.h"
#include "bitboard.h"

// set_bit

TEST(BitboardTest, SetBit_SetsCorrectBit) {
    U64 bb = 0ULL;
    set_bit(bb, 0);
    EXPECT_EQ(bb, 1ULL);
}

TEST(BitboardTest, SetBit_SetsHighBit) {
    U64 bb = 0ULL;
    set_bit(bb, 63);
    EXPECT_EQ(bb, 1ULL << 63);
}

TEST(BitboardTest, SetBit_AlreadySet_NoChange) {
    U64 bb = 0ULL;
    set_bit(bb, 5);
    set_bit(bb, 5);
    EXPECT_EQ(count_bits(bb), 1);
}

// get_bit

TEST(BitboardTest, GetBit_ReturnsNonZeroIfSet) {
    U64 bb = 0ULL;
    set_bit(bb, 10);
    EXPECT_NE(get_bit(bb, 10), 0ULL);
}

TEST(BitboardTest, GetBit_ReturnsZeroIfNotSet) {
    U64 bb = 0ULL;
    set_bit(bb, 10);
    EXPECT_EQ(get_bit(bb, 9),  0ULL);
    EXPECT_EQ(get_bit(bb, 11), 0ULL);
}

// unset_bit

TEST(BitboardTest, UnsetBit_ClearsCorrectBit) {
    U64 bb = 0ULL;
    set_bit(bb, 7);
    unset_bit(bb, 7);
    EXPECT_EQ(bb, 0ULL);
}

TEST(BitboardTest, UnsetBit_DoesNotAffectOtherBits) {
    U64 bb = 0ULL;
    set_bit(bb, 3);
    set_bit(bb, 7);
    unset_bit(bb, 3);
    EXPECT_NE(get_bit(bb, 7), 0ULL);
    EXPECT_EQ(get_bit(bb, 3), 0ULL);
}

TEST(BitboardTest, UnsetBit_AlreadyClear_NoChange) {
    U64 bb = 0ULL;
    unset_bit(bb, 5);
    EXPECT_EQ(bb, 0ULL);
}

// count_bits

TEST(BitboardTest, CountBits_EmptyBoard) {
    EXPECT_EQ(count_bits(0ULL), 0);
}

TEST(BitboardTest, CountBits_FullBoard) {
    EXPECT_EQ(count_bits(~0ULL), 64);
}

TEST(BitboardTest, CountBits_KnownValue) {
    U64 bb = 0ULL;
    set_bit(bb, 0);
    set_bit(bb, 7);
    set_bit(bb, 63);
    EXPECT_EQ(count_bits(bb), 3);
}

// get_lsb_index

TEST(BitboardTest, GetLsbIndex_SingleBitAtZero) {
    U64 bb = 0ULL;
    set_bit(bb, 0);
    EXPECT_EQ(get_lsb_index(bb), 0);
}

TEST(BitboardTest, GetLsbIndex_SingleBitAt63) {
    U64 bb = 0ULL;
    set_bit(bb, 63);
    EXPECT_EQ(get_lsb_index(bb), 63);
}

TEST(BitboardTest, GetLsbIndex_MultipleBits_ReturnsLowest) {
    U64 bb = 0ULL;
    set_bit(bb, 5);
    set_bit(bb, 20);
    set_bit(bb, 40);
    EXPECT_EQ(get_lsb_index(bb), 5);
}

// get_msb_index

TEST(BitboardTest, GetMsbIndex_SingleBitAt63) {
    U64 bb = 0ULL;
    set_bit(bb, 63);
    EXPECT_EQ(get_msb_index(bb), 63);
}

TEST(BitboardTest, GetMsbIndex_SingleBitAtZero) {
    U64 bb = 0ULL;
    set_bit(bb, 0);
    EXPECT_EQ(get_msb_index(bb), 0);
}

TEST(BitboardTest, GetMsbIndex_MultipleBits_ReturnsHighest) {
    U64 bb = 0ULL;
    set_bit(bb, 5);
    set_bit(bb, 20);
    set_bit(bb, 40);
    EXPECT_EQ(get_msb_index(bb), 40);
}

// mirror_bb

TEST(BitboardTest, MirrorBb_A1MapsToA8) {
    U64 bb = 0ULL;
    set_bit(bb, A1);
    const U64 mirrored = mirror_bb(bb);
    EXPECT_NE(get_bit(mirrored, A8), 0ULL);
    EXPECT_EQ(count_bits(mirrored), 1);
}

TEST(BitboardTest, MirrorBb_H8MapsToH1) {
    U64 bb = 0ULL;
    set_bit(bb, H8);
    const U64 mirrored = mirror_bb(bb);
    EXPECT_NE(get_bit(mirrored, H1), 0ULL);
    EXPECT_EQ(count_bits(mirrored), 1);
}

TEST(BitboardTest, MirrorBb_PreservesColumnFlipsRow) {
    // d4 = sq 27 (row 3, col 3) → d5 = sq 35 (row 4, col 3)
    U64 bb = 0ULL;
    set_bit(bb, D4);
    const U64 mirrored = mirror_bb(bb);
    EXPECT_NE(get_bit(mirrored, D5), 0ULL);
}

TEST(BitboardTest, MirrorBb_DoubleFlipIsIdentity) {
    U64 bb = 0ULL;
    set_bit(bb, 0);
    set_bit(bb, 27);
    set_bit(bb, 63);
    EXPECT_EQ(mirror_bb(mirror_bb(bb)), bb);
}

TEST(BitboardTest, MirrorBb_PreservesBitCount) {
    U64 bb = 0ULL;
    set_bit(bb, 5);
    set_bit(bb, 20);
    set_bit(bb, 40);
    EXPECT_EQ(count_bits(mirror_bb(bb)), count_bits(bb));
}

// unset_lsb

TEST(BitboardTest, UnsetLsb_RemovesLowestBit) {
    U64 bb = 0ULL;
    set_bit(bb, 3);
    set_bit(bb, 10);
    set_bit(bb, 20);
    unset_lsb(bb);
    EXPECT_EQ(get_bit(bb, 3),  0ULL);
    EXPECT_NE(get_bit(bb, 10), 0ULL);
    EXPECT_NE(get_bit(bb, 20), 0ULL);
}

TEST(BitboardTest, UnsetLsb_SingleBit_ResultIsZero) {
    U64 bb = 0ULL;
    set_bit(bb, 15);
    unset_lsb(bb);
    EXPECT_EQ(bb, 0ULL);
}

TEST(BitboardTest, UnsetLsb_IterateAllBits) {
    U64 bb = 0ULL;
    set_bit(bb, 5);
    set_bit(bb, 20);
    set_bit(bb, 40);

    int count = 0;
    U64 copy = bb;
    while (copy) {
        unset_lsb(copy);
        ++count;
    }
    EXPECT_EQ(count, 3);
    EXPECT_EQ(copy, 0ULL);
}