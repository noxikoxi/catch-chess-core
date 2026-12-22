#include <iostream>
#include <iomanip>
#include <bitset>
#include "utils.h"
#include "board.h"


using std::cout;

static constexpr U8 castling_update[64] = {
    // Row 1: a1=14 (1110), e1=12 (1100), h1=13 (1101)
    14, 15, 15, 15, 12, 15, 15, 13,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    // Row 8: a8=11 (1011), e8=3 (0011), h8=7 (0111)
     11, 15, 15, 15,  3, 15, 15, 7
};

void Board::make_move(const moves::Move move) {
    const auto from = moves::get_from(move);
    const auto to = moves::get_to(move);
    PIECE_TYPE moving_piece = piece_board[from];
    const moves::MoveFlag flag = moves::get_flag(move);
    const auto enemy_color = static_cast<COLOR>(color_to_move ^ 1);

    StateInfo state{};
    state.board_hash = board_hash;
    state.pawns_board_hash = pawns_board_hash;
    state.en_passant_square = en_passant_square;
    state.possible_castling = possible_castling;
    state.moves_without_capture = moves_without_capture;
    state.captured_piece = ((flag == moves::CAPTURE) || (flag >= moves::PC_KNIGHT)) ? piece_board[to] : NO_PIECE;
    if (flag == moves::EN_PASSANT) state.captured_piece = PAWN;
    history.push_back(state);

    // take current hash values from en passant and castling
    board_hash ^= zobrist::castle_keys[possible_castling];
    if (en_passant_square != NO_SQ) {
        board_hash ^= zobrist::en_passant_columns_keys[en_passant_square % 8];
    }

    if (moving_piece == PAWN || flag == moves::CAPTURE || (flag >= moves::PC_KNIGHT)) {
        moves_without_capture = 0;
    } else {
        moves_without_capture++;
    }

    if ((flag == moves::CAPTURE) || (flag >= moves::PC_KNIGHT)) {
        remove_piece(enemy_color, piece_board[to], to);
    }else if (flag == moves::KING_CASTLE) {
        if (color_to_move == WHITE) { remove_piece(WHITE, ROOK, H1); add_piece(WHITE, ROOK, F1); }
        else { remove_piece(BLACK, ROOK, H8); add_piece(BLACK, ROOK, F8); }
    }else if (flag == moves::QUEEN_CASTLE){
        if (color_to_move == WHITE) { remove_piece(WHITE, ROOK, A1); add_piece(WHITE, ROOK, D1); }
        else { remove_piece(BLACK, ROOK, A8); add_piece(BLACK, ROOK, D8); }
    }else if (flag == moves::EN_PASSANT) {
        int enemy_piece_sq = (color_to_move == WHITE) ? to - 8 : to + 8;
        remove_piece(enemy_color, PAWN, static_cast<SQUARE>(enemy_piece_sq));
        moves_without_capture = 0;
    }

    remove_piece(color_to_move, moving_piece, from);
    if (flag >= moves::PROMOTION_KNIGHT) {
        moving_piece = moves::get_promoted_piece(flag);
    }
    add_piece(color_to_move, moving_piece, to);

    if (moving_piece == KING) {
        king_sq[color_to_move] = to;
    }

    en_passant_square = NO_SQ;
    if (moving_piece == PAWN && abs(to-from) == 16) {
        en_passant_square = (color_to_move == WHITE) ? from + 8 : from - 8;
    }
    if (possible_castling) {
        possible_castling &= castling_update[from];
        possible_castling &= castling_update[to];
    }

    // update hash with new castling rights and en passant
    board_hash ^= zobrist::castle_keys[possible_castling];
    if (en_passant_square != NO_SQ) {
        board_hash ^= zobrist::en_passant_columns_keys[en_passant_square % 8];
    }

    color_to_move = enemy_color;
    board_hash ^= zobrist::color_key;
    ++halfmoves_number;
}

void Board::unmake_move(const moves::Move move) {
    const StateInfo& last_state = history.back();
    const auto enemy_color = color_to_move;
    color_to_move = static_cast<COLOR>(color_to_move ^ 1);

    const auto from = moves::get_from(move);
    const auto to = moves::get_to(move);
    const moves::MoveFlag flag = moves::get_flag(move);

    if (flag == moves::KING_CASTLE) {
        if (color_to_move == WHITE) { remove_piece(WHITE, ROOK, F1); add_piece(WHITE, ROOK, H1);}
        else { remove_piece<false>(BLACK, ROOK, F8); add_piece(BLACK, ROOK, H8);}
    }else if (flag == moves::QUEEN_CASTLE) {
        if (color_to_move == WHITE) { remove_piece(WHITE, ROOK, D1); add_piece(WHITE, ROOK, A1); }
        else { remove_piece<false>(BLACK, ROOK, D8); add_piece(BLACK, ROOK, A8); }
    }

    // Undo movement of main piece
    const PIECE_TYPE piece_on_to = piece_board[to];

    if (piece_on_to == KING) {
        king_sq[color_to_move] = from;
    }

    if (flag >= moves::PROMOTION_KNIGHT) {
        remove_piece<false>(color_to_move, piece_on_to, to);
        add_piece<false>(color_to_move, PAWN, from);
    } else {
        // Standard quiet move
        remove_piece<false>(color_to_move, piece_on_to, to);
        add_piece<false>(color_to_move, piece_on_to, from);
    }

    // Undo captured piece
    if (flag == moves::CAPTURE || flag >= moves::PC_KNIGHT) {
        add_piece<false>(enemy_color, last_state.captured_piece, to);
    }
    else if (flag == moves::EN_PASSANT) {
        int enemy_piece_sq = (color_to_move == WHITE) ? to - 8 : to + 8;
        add_piece<false>(enemy_color, PAWN, static_cast<SQUARE>(enemy_piece_sq));
    }

    en_passant_square = last_state.en_passant_square;
    possible_castling = last_state.possible_castling;
    pawns_board_hash = last_state.pawns_board_hash;
    board_hash = last_state.board_hash;
    moves_without_capture = last_state.moves_without_capture;

    history.pop_back();
    --halfmoves_number;
}

void Board::make_null_move() {
    color_to_move = static_cast<COLOR>(color_to_move ^ 1);

    StateInfo state{};
    state.board_hash = board_hash;
    state.pawns_board_hash = pawns_board_hash;
    state.en_passant_square = en_passant_square;
    state.possible_castling = possible_castling;
    state.moves_without_capture = moves_without_capture + 1;
    state.captured_piece = NO_PIECE;
    history.push_back(state);

    board_hash ^= zobrist::color_key;
    if (en_passant_square != NO_SQ) {
        board_hash ^= zobrist::en_passant_columns_keys[en_passant_square % 8];
    }
    en_passant_square = NO_SQ;
    ++halfmoves_number;
}

void Board::unmake_null_move() {
    color_to_move = static_cast<COLOR>(color_to_move ^ 1);

    auto const state = history.back();
    history.pop_back();

    en_passant_square = state.en_passant_square;
    possible_castling = state.possible_castling;
    board_hash = state.board_hash;
    pawns_board_hash = state.pawns_board_hash;
    moves_without_capture = state.moves_without_capture - 1;
    --halfmoves_number;
}

bool Board::is_repetition(int count) const {
    const auto size = static_cast<int>(history.size());
    if (size < 4 || moves_without_capture < 4) return false;

    auto end = std::max(0, size - moves_without_capture);

    for (auto i = size - 2; i >= end; i -= 2) {
        if (history[i].board_hash == board_hash) {
            if (--count == 0) {
                return true;
            }
        }
    }
    return false;
}

U64 Board::get_attacks_by_color(const COLOR color) const {
    U64 attacks = 0;
    const int color_offset = color * 6;

    U64 knights = piece_bitboards[color_offset + KNIGHT];
    while (knights) {
        const int sq = get_lsb_index(knights);
        attacks |= knight_attacks[sq];
        unset_lsb(knights);
    }
    // Pawns
    attacks |= get_pawn_attacks(piece_bitboards[color_offset + PAWN], color);
    // King
    if (const U64 king = piece_bitboards[color_offset + KING]) attacks |= king_attacks[get_lsb_index(king)];

    // SLIDERS
    U64 rooks = piece_bitboards[color_offset + ROOK];
    while (rooks) {
        const int sq = get_lsb_index(rooks);
        attacks |= get_rook_attacks(sq, occupied_bitboards[BOTH]);
        unset_lsb(rooks);
    }
    U64 bishops = piece_bitboards[color_offset + BISHOP];
    while (bishops) {
        const int sq = get_lsb_index(bishops);
        attacks |= get_bishop_attacks(sq, occupied_bitboards[BOTH]);
        unset_lsb(bishops);
    }
    U64 queens = piece_bitboards[color_offset + QUEEN];
    while (queens) {
        const int sq = get_lsb_index(queens);
        attacks |= get_queen_attacks(sq, occupied_bitboards[BOTH]);
        unset_lsb(queens);
    }

    return attacks;
}

void Board::clear_position() {
    en_passant_square = NO_SQ;
    possible_castling = 0b1111;
    moves_without_capture = 0;
    color_to_move = WHITE;
    history.clear();
    king_sq[WHITE] = E1;
    king_sq[BLACK] = E8;

    for (auto& i : piece_board) i = NO_PIECE;
    for (U64& piece_bitboard : piece_bitboards) piece_bitboard = 0ULL;
    for (U64& occupied_bitboard : occupied_bitboards) occupied_bitboard = 0ULL;

    generate_hash();
    pawns_board_hash = 0;
}

void add_piece_from_char(Board& b, const char c, const SQUARE sq) {
    const COLOR color = isupper(c) ? WHITE : BLACK;
    PIECE_TYPE type;

    switch (tolower(c)) {
        case 'p': type = PAWN; break;
        case 'n': type = KNIGHT; break;
        case 'b': type = BISHOP; break;
        case 'r': type = ROOK; break;
        case 'q': type = QUEEN; break;
        case 'k': type = KING; break;
        default: return;
    }

    b.add_piece(color, type, sq);
    if (type == KING) b.king_sq[color] = sq;
}

void Board::load_fen_position(const std::string fen) {
    clear_position();

    std::stringstream ss(fen);
    std::string piece_placement, color, castling, en_passant;

    // Split by space
    ss >> piece_placement >> color >> castling >> en_passant;

    int row = 7;
    int col = 0;

    for (const char c : piece_placement) {
        if (c == '/') {
            --row;
            col = 0;
        }else if (isdigit(c)) {
            col += (c - '0');
        }else {
            const auto sq = static_cast<SQUARE>(row * 8 + col);
            add_piece_from_char(*this, c, sq);
            ++col;
        }
    }

    color_to_move = (color == "w") ? WHITE : BLACK;

    possible_castling = 0;
    if (castling != "-") {
        for (const char c : castling) {
            if (c == 'K') possible_castling |= 0b0010; // White King
            if (c == 'Q') possible_castling |= 0b0001; // White Queen
            if (c == 'k') possible_castling |= 0b1000; // Black King
            if (c == 'q') possible_castling |= 0b0100; // Black Queen
        }
    }

    // En Passant
    if (en_passant.size() == 2 &&
        en_passant[0] >= 'a' && en_passant[0] <= 'h' &&
        en_passant[1] >= '1' && en_passant[1] <= '8') {
        const int c = en_passant[0] - 'a';
        const int r = en_passant[1] - '1';
        en_passant_square = r * 8 + c;
    } else {
        en_passant_square = NO_SQ;
    }

    generate_hash();
    generate_pawns_hash();
}

void Board::reset_position() {
    clear_position();

    // Pawns
    for (int pos = 0; pos < 8; ++pos) add_piece(WHITE, PAWN, static_cast<SQUARE>(8 + pos));
    for (int pos = 0; pos < 8; ++pos) add_piece(BLACK, PAWN, static_cast<SQUARE>(48 + pos));

    // Rooks
    add_piece(WHITE, ROOK, A1);
    add_piece(WHITE, ROOK, H1);
    add_piece(BLACK, ROOK, A8);
    add_piece(BLACK, ROOK, H8);

    // Knights
    add_piece(WHITE, KNIGHT, B1);
    add_piece(WHITE, KNIGHT, G1);
    add_piece(BLACK, KNIGHT, B8);
    add_piece(BLACK, KNIGHT, G8);

    // Bishops
    add_piece(WHITE, BISHOP, C1);
    add_piece(WHITE, BISHOP, F1);
    add_piece(BLACK, BISHOP, C8);
    add_piece(BLACK, BISHOP, F8);

    // Queens
    add_piece(WHITE, QUEEN, D1);
    add_piece(BLACK, QUEEN, D8);

    // Kings
    add_piece(WHITE, KING, E1);
    add_piece(BLACK, KING, E8);

    // Calculate hash
    generate_hash();
    generate_pawns_hash();
}

bool Board::is_square_attacked(const SQUARE square, const COLOR attacker) const {
    const int offset = attacker * 6;
    if (pawn_attacks[attacker ^ 1][square] & piece_bitboards[offset + PAWN]) return true;
    if (knight_attacks[square] & piece_bitboards[offset + KNIGHT]) return true;
    if (king_attacks[square] & piece_bitboards[offset + KING]) return true;

    const U64 occ = occupied_bitboards[BOTH];
    const U64 diag = piece_bitboards[offset + BISHOP] | piece_bitboards[offset + QUEEN];
    if (diag && (get_bishop_attacks(square, occ) & diag)) return true;

    const U64 ortho = piece_bitboards[offset + ROOK] | piece_bitboards[offset + QUEEN];
    if (ortho && (get_rook_attacks(square, occ) & ortho)) return true;

    return false;
}

bool Board::is_in_check() const {
    return is_square_attacked(king_sq[color_to_move], static_cast<COLOR>(color_to_move^1));
}

U64 Board::get_attackers_at_square(const SQUARE square, const U64 occ) const {
    U64 attackers = 0;

    // Pawns (square from which pawns can attack are opposite to what opponent can attack)
    attackers |= pawn_attacks[WHITE][square] & piece_bitboards[6];
    attackers |= pawn_attacks[BLACK][square] & piece_bitboards[0];

    // Knights
    attackers |= knight_attacks[square] & (piece_bitboards[KNIGHT] | piece_bitboards[KNIGHT + 6]);

    // King
    attackers |= king_attacks[square] & (piece_bitboards[KING] | piece_bitboards[KING + 6]);

    // Sliding pieces (Bishops, Rooks, Queens)
    attackers |= get_sliding_attackers(square, occ);

    return attackers;
}

U64 Board::get_sliding_attackers(const SQUARE square, const U64 occ) const {
    U64 attackers = 0;
    const U64 bishops_queens = (piece_bitboards[BISHOP] | piece_bitboards[BISHOP + 6] |
                                piece_bitboards[QUEEN]  | piece_bitboards[QUEEN + 6]);
    const U64 rooks_queens   = (piece_bitboards[ROOK]   | piece_bitboards[ROOK + 6] |
                                piece_bitboards[QUEEN]  | piece_bitboards[QUEEN + 6]);

    attackers |= get_bishop_attacks(square, occ) & bishops_queens;
    attackers |= get_rook_attacks(square, occ) & rooks_queens;

    return attackers;
}

bool Board::operator==(const Board& other) const {
    for (int i = 0; i < 12; ++i) {
        if (piece_bitboards[i] != other.piece_bitboards[i]) return false;
    }
    for (int i = 0; i < 64; ++i) {
        if (piece_board[i] != other.piece_board[i]) return false;
    }
    for (int i = 0; i < 3; ++i) {
        if (occupied_bitboards[i] != other.occupied_bitboards[i]) return false;
    }
    if (king_sq[WHITE] != other.king_sq[WHITE] || king_sq[BLACK] != other.king_sq[BLACK]) {
        return false;
    }
    if (color_to_move != other.color_to_move) return false;
    if (en_passant_square != other.en_passant_square) return false;
    if (possible_castling != other.possible_castling) return false;
    if (moves_without_capture != other.moves_without_capture) return false;

    return true;
}

std::ostream& operator<<(std::ostream& os, const Board& board) {
    os << "\n[SIDE: " << (board.color_to_move == WHITE ? "W" : "B")
       << " | K_SQ: W" << board.king_sq[WHITE] << " B" << board.king_sq[BLACK]
       << " | CASTLE: " << std::bitset<4>(board.possible_castling)
       << " | EP: " << (board.en_passant_square == NO_SQ ? "-" : std::to_string(board.en_passant_square))
       << " | HIST: " << board.history.size() << "]\n";

    os << "PIECE BITBOARDS (0-5 White, 6-11 Black):\n";
    os << "Idx | Value (HEX)        | Idx | Value (HEX)\n";
    os << "----------------------------------------------\n";

    for (int i = 0; i < 6; ++i) {
        os << " " << i << "  | 0x" << std::setw(16) << std::setfill('0') << std::hex << board.piece_bitboards[i]
           << " | " << (i + 6) << "  | 0x" << std::setw(16) << std::hex << std::setfill('0') << board.piece_bitboards[i + 6]
           << std::dec << std::setfill(' ') << "\n";
    }

    os << "OCC | W: 0x" << std::hex << board.occupied_bitboards[WHITE]
       << " | B: 0x" << board.occupied_bitboards[BLACK]
       << " | ALL: 0x" << board.occupied_bitboards[BOTH] << std::dec << "\n";

    return os;
}

void Board::generate_hash() {
    board_hash = 0;
    // Piece hash
    for (int sq = 0; sq < 64; ++sq) {
        const auto piece = piece_board[sq];
        if (piece != NO_PIECE) {
            const COLOR c = get_color_at_sq(static_cast<SQUARE>(sq));
            board_hash ^= zobrist::piece_keys[sq][zobrist::get_piece_idx(piece, c)];
        }
    }
    // Side to move
    if (color_to_move == BLACK) {
    board_hash ^= zobrist::color_key;
    }
    // Castling
    board_hash ^= zobrist::castle_keys[possible_castling];
    // En Passant
    if (en_passant_square != NO_SQ) {
        board_hash ^= zobrist::en_passant_columns_keys[en_passant_square % 8];
    }
}

void Board::generate_pawns_hash() {
    pawns_board_hash = 0;

    U64 white_pawns = get_piece_bitboard(WHITE, PAWN);
    while (white_pawns) {
        const int sq = get_lsb_index(white_pawns);
        pawns_board_hash ^= zobrist::piece_keys[sq][PAWN];
        unset_lsb(white_pawns);
    }

    U64 black_pawns = get_piece_bitboard(BLACK, PAWN);
    while (black_pawns) {
        const int sq = get_lsb_index(black_pawns);
        pawns_board_hash ^= zobrist::piece_keys[sq][6];
        unset_lsb(black_pawns);
    }
}

void Board::print() const {
    auto piece_symbols = "PNBRQKpnbrqk";
    std::string board[64];
    for (auto& ch : board) ch = ' ';

    for (int i = 0; i < 12; ++i) {
        auto piece_bitboard = piece_bitboards[i];
        while (piece_bitboard) {
            const int square = get_lsb_index(piece_bitboard);
            unset_lsb(piece_bitboard);
            board[square] = piece_symbols[i];
        }
    }

    render_board([board](const int square){
        return board[square];
    });
}