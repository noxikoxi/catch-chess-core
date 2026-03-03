import chess
from src.nn.pgn_parser import encode_move_73

def test_range():
    board = chess.Board()
    for move in board.legal_moves:
        idx = encode_move_73(move)
        assert 0 <= idx < 4672, f"Out of range: {move} -> {idx}"
    print("test_range: OK")

def test_uniqueness():
    board = chess.Board()
    indices = [encode_move_73(m) for m in board.legal_moves]
    assert len(indices) == len(set(indices)), "Duplicate indices!"
    print("test_uniqueness: OK")

def test_promotions():
    board = chess.Board("8/P7/8/8/8/8/8/8 w - - 0 1")
    for move in board.legal_moves:
        idx = encode_move_73(move)
        assert 0 <= idx < 4672, f"Promotion out of range: {move} -> {idx}"
    print("test_promotions: OK")

def test_kiwipete():
    board = chess.Board("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -")
    indices = [encode_move_73(m) for m in board.legal_moves]
    assert len(indices) == len(set(indices)), "Duplicate indices in kiwipete!"
    print(f"test_kiwipete: OK ({len(indices)} moves)")

if __name__ == "__main__":
    test_range()
    test_uniqueness()
    test_promotions()
    test_kiwipete()
    print("All tests passed!")