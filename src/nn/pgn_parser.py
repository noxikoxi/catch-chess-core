import argparse
import struct
import time
import os
import pathlib
import chess.pgn
import numpy as np

# For move encoding
QUEEN_DIRECTIONS = [
    (1, 0), (-1, 0), (0, 1), (0, -1),   # N S E W
    (1, 1), (1, -1), (-1, 1), (-1, -1)  # NE NW SE SW
]

KNIGHT_DELTAS = [
    (2, 1), (2, -1), (-2, 1), (-2, -1),
    (1, 2), (1, -2), (-1, 2), (-1, -2)
]

def bitboard_to_array(bb: int):
    return np.unpackbits(np.array([bb], dtype='<u8').view(np.uint8), bitorder='little').reshape(8, 8).astype(np.uint8)

def to_bitboard_table(board: chess.Board):
    """
    Returns:
        - 12 tables for each piece.
        - 4 tables for castling.
        - 1 table for en-passant square.
        - 1 table for halfmoves.
        - 1 table for 3-fold rules (1 if 2 repetitions were made, else 0)
    """
    data_tensor = np.zeros((19, 8, 8), dtype=np.uint8)

    # Instead of a color tensor, board is flipped
    if board.turn is chess.BLACK:
        board = board.mirror()

    layer_idx = 0
    # Pieces (0 - 11)
    for color in [chess.WHITE, chess.BLACK]:
        for piece in [chess.PAWN, chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN, chess.KING]:
            bb = board.pieces_mask(piece, color)
            data_tensor[layer_idx] = bitboard_to_array(bb)
            layer_idx += 1

    # White King-side (12)
    if board.has_kingside_castling_rights(chess.WHITE): data_tensor[12] = 1
    # White Queen-side (13)
    if board.has_queenside_castling_rights(chess.WHITE): data_tensor[13] = 1
    # Black King-side (14)
    if board.has_kingside_castling_rights(chess.BLACK): data_tensor[14] = 1
    # Black Queen-side (15)
    if board.has_queenside_castling_rights(chess.BLACK): data_tensor[15] = 1

    # EN-passant (16)
    if board.ep_square is not None:
        row, col = divmod(board.ep_square, 8)
        data_tensor[16, row, col] = 1

    # Halfmoves (17)
    data_tensor[17] = min(board.halfmove_clock, 100)

    # Repetitions (18)
    if board.is_repetition(2):
        data_tensor[18] = 1

    return data_tensor


def encode_move(move: chess.Move):
    # move.from_square * 64 is in range 0 - 4096
    base_idx = move.from_square * 64 + move.to_square
    if not move.promotion or move.promotion == chess.QUEEN: # Promotion to queen by default
        return base_idx

    if move.promotion == chess.KNIGHT: return 4096 + move.to_square
    if move.promotion == chess.BISHOP: return 4160 + move.to_square
    if move.promotion == chess.ROOK:   return 4224 + move.to_square

    return base_idx # Total of 4288 possible values

def encode_move_73(move: chess.Move) -> int:
    """
    In total 73 values:
    - 56 for queen moves
    - 8 for knight moves
    - 9 for promotions
    """
    from_sq = move.from_square
    to_sq = move.to_square

    dr = chess.square_rank(to_sq) - chess.square_rank(from_sq)
    dc = chess.square_file(to_sq) - chess.square_file(from_sq)

    # Under-promotions
    if move.promotion and move.promotion != chess.QUEEN:
        promo_map = {
            chess.KNIGHT : 0,
            chess.BISHOP: 1,
            chess.ROOK : 2,
        }
        direction = dc + 1 # 0 - left, 1 - center, 2 - right
        move_idx = 64 + promo_map[move.promotion] * 3 + direction
        return from_sq * 73 + move_idx

    # Knight moves
    if (dr, dc) in KNIGHT_DELTAS:
        move_idx = 56 + KNIGHT_DELTAS.index((dr, dc))
        return from_sq * 73 + move_idx

    # Queen moves and promotion
    for dir_idx, (ddr, ddc) in enumerate(QUEEN_DIRECTIONS):
        for dist in range(1, 8):
            if dr == ddr * dist and dc == ddc * dist:
                move_idx = dir_idx * 7 + (dist-1) # 0-55
                return from_sq * 73 + move_idx

    raise ValueError(f"Cannot encode move {move}")


class PGNParser:
    def __init__(self, pgn_path: pathlib.Path):
        self.pgn_path = pgn_path

        if not self.pgn_path.exists():
            raise FileNotFoundError(f"File not found: {self.pgn_path}")

        if self.pgn_path.suffix != '.pgn':
            print(f"Warning: File {self.pgn_path.name} is not in pgn format.")

    def parse_and_export(self, output_path: pathlib.Path):
        total_size = os.path.getsize(self.pgn_path)
        start_time = time.time()

        with open(output_path, "ab") as output_file:
            position_counter = 0
            game_counter = 0

            with open(self.pgn_path, "r", encoding="latin-1") as input_file :
                while True:
                    game = chess.pgn.read_game(input_file)
                    if game is None:
                        break

                    # Game result for Value Head
                    result_str = game.headers.get("Result", "*")
                    game_result = 0.0
                    if result_str == "1-0":
                        game_result = 1.0
                    elif result_str == "0-1":
                        game_result = -1.0

                    board = game.board()
                    for move in game.mainline_moves():
                        if board.turn == chess.BLACK:
                            # Flip move if Black turn
                            mirrored_from = chess.square_mirror(move.from_square)
                            mirrored_to = chess.square_mirror(move.to_square)
                            network_move = chess.Move(mirrored_from, mirrored_to, move.promotion)
                        else:
                            network_move = move

                        # Prepare data
                        x_data = to_bitboard_table(board)
                        y_policy = encode_move_73(network_move)
                        y_value = game_result if board.turn == chess.WHITE else -game_result

                        # Write to file
                        output_file.write(x_data.tobytes())  # 1216 bytes
                        output_file.write(struct.pack('<H', y_policy))  # 2 bytes (uint16)
                        output_file.write(struct.pack('<f', y_value))  # 4 bytes (float32)

                        position_counter += 1
                        board.push(move)

                    game_counter += 1
                    if (game_counter % 200) == 0:
                        # Calculate progress
                        current_pos = input_file.tell()
                        elapsed = time.time() - start_time
                        progress = current_pos / total_size

                        # Speed and ETA
                        pos_per_sec = position_counter / elapsed if elapsed > 0 else 0
                        eta_seconds = (elapsed / progress) - elapsed if progress > 0 else 0
                        eta_str = time.strftime("%H:%M:%S", time.gmtime(eta_seconds))

                        print(f"[{progress:>6.2%}] Games: {game_counter} | "
                              f"Pos: {position_counter} | "
                              f"{pos_per_sec:>6.0f} pos/s | "
                              f"ETA: {eta_str}")

            print(f"\nFinished! Total positions: {position_counter} in {time.time() - start_time:.1f}s")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="PGN to binary format converter")
    parser.add_argument("pgn_path", help="Filepath to PGN", type=pathlib.Path)
    parser.add_argument("output_path", help="Path to output .bin file", type=pathlib.Path)

    args = parser.parse_args()

    try:
        pgn_parser = PGNParser(args.pgn_path)
        print(f"Starting export to {args.output_path}...")
        pgn_parser.parse_and_export(args.output_path)
        print("Export finished successfully.")
    except Exception as e:
        print(f"Error during export: {e}")
