import argparse
import pathlib
import chess.pgn
import numpy as np

def bitboard_to_array(bb: int):
    return np.unpackbits(np.array([bb], dtype='<u8').view(np.uint8), bitorder='little').reshape(8, 8).astype(np.int8)

def to_bitboard_table(board: chess.Board):
    """
    Returns:
        - 12 tables for each piece.
        - 1 table for color to move. 0 -> white, 1 -> black
        - 4 tables for castling.
        - 1 table for en-passant square.
        - 1 table for halfmoves.
        - 1 table for 3-fold rules (1 if 2 repetitions were made, else 0)
    """
    data_tensor = np.zeros((20, 8, 8), dtype=np.int8)
    layer_idx = 0
    # Pieces (0 - 11)
    for color in [chess.WHITE, chess.BLACK]:
        for piece in [chess.PAWN, chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN, chess.KING]:
            bb = board.pieces_mask(piece, color)
            data_tensor[layer_idx] = bitboard_to_array(bb)
            layer_idx += 1

    # Turn (12)
    if not board.turn:
        data_tensor[12] = np.ones((8, 8), dtype=np.int8)

    # White King-side (13)
    if board.has_kingside_castling_rights(chess.WHITE):
        data_tensor[13] = np.ones((8, 8), dtype=np.int8)

    # White Queen-side (14)
    if board.has_queenside_castling_rights(chess.WHITE):
        data_tensor[14] = np.ones((8, 8), dtype=np.int8)

    # Black King-side (15)
    if board.has_kingside_castling_rights(chess.BLACK):
        data_tensor[15] = np.ones((8, 8), dtype=np.int8)

    # Black Queen-side (16)
    if board.has_queenside_castling_rights(chess.BLACK):
        data_tensor[16] = np.ones((8, 8), dtype=np.int8)

    # EN-passant (17)
    if board.ep_square is not None:
        row, col = divmod(board.ep_square, 8)
        data_tensor[17, row, col] = 1

    # Halfmoves (18)
    data_tensor[18] = np.full((8, 8), board.halfmove_clock, dtype=np.int8)

    # Repetitions (19)
    if board.is_repetition(2):
        data_tensor[19] = np.ones((8, 8), dtype=np.int8)

    return data_tensor


def encode_move(move: chess.Move):
    """
    16 bits stucture
    bits 0-5: from_square (0-63)
    bits 6-11: to_square (0-63)
    bits 12-14: promotion (0 = none, 1 = knight, 2 = bishop, 3 = rook, 4 = queen)
    """
    p_val = move.promotion if move.promotion else 0
    return (p_val << 12) | (move.to_square << 6) | move.from_square


class PGNParser:
    def __init__(self, pgn_path: pathlib.Path):
        self.pgn_path = pgn_path

        if not self.pgn_path.exists():
            raise FileNotFoundError(f"File not found: {self.pgn_path}")

        if self.pgn_path.suffix != '.pgn':
            print(f"Warning: File {self.pgn_path.name} is not in pgn format.")

    def parse(self):
        with open(self.pgn_path, "r") as f:
            while True:
                game = chess.pgn.read_game(f)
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
                    # Position before move
                    # [12][64][64]
                    X = to_bitboard_table(board)

                    # Move made (Policy)
                    y_policy = encode_move(move)

                    # Final value as tensor
                    y_value = game_result if board.turn == chess.WHITE else -game_result

                    yield X, y_policy, y_value

                    board.push(move)




if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="PGN to binary format converter")
    parser.add_argument("pgn_path", help="Filepath to PGN", type=pathlib.Path)

    args = parser.parse_args()
    pgn_parser = PGNParser(args.pgn_path)
    t = pgn_parser.parse()

    # for data in t:
    #     print(data[0].shape, data[1], data[2])
    #
    # print(bitboard_to_array(66))