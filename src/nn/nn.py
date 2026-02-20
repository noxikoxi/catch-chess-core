import sys
import platform
from torch.utils.data import DataLoader
from src.dataloader import ChessDataset
dataset_path="/home/cacht/chess_engines/chessdata/KingBaseLite2019/"
pgn_list = [dataset_path + "A00-A39.pgn", dataset_path + "B00-B19.pgn"]
dataset = ChessDataset(pgn_list)
loader = DataLoader(dataset, batch_size=1024)

# Pobieramy pierwszy batch
data_iter = iter(loader)
X, y_policy, y_value = next(data_iter)

print(f"Kształt wejścia (X): {X.shape}")          # Powinno być [1024, 12, 8, 8]
print(f"Kształt Policy (y_policy): {y_policy.shape}") # Powinno być [1024]
print(f"Kształt Value (y_value): {y_value.shape}")   # Powinno być [1024, 1]

# Wyświetlamy przykładowe dane dla pierwszej pozycji w batchu
print("\n--- Przykładowa pozycja (indeks 0) ---")
print(f"Policy (indeks ruchu): {y_policy[0].item()}")
print(f"Value (wynik): {y_value[0].item()}")