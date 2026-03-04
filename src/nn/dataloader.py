import torch
import numpy as np
from torch.utils.data import Dataset

class ChessDataset(Dataset):
    def __init__(self, bin_path):
        self.record_size = 1280 + 2 + 4 + 4 # 1280 (X) + 2 (move) + 4 (val) + 4(moves left)
        # Read file as a raw bytes
        self.data = np.memmap(bin_path, dtype=np.uint8, mode='r')
        self.n_samples = len(self.data) // self.record_size

    def __len__(self):
        return self.n_samples

    def __getitem__(self, idx):
        # Calculate file offset
        start = idx * self.record_size
        row = self.data[start : start + self.record_size]

        # Parse raw bytes
        x = row[:1280].view(np.uint8).reshape(20, 8, 8).astype(np.float32)
        x_float = torch.from_numpy(x.astype(np.float32))
        x_float[17] /= 100.0 # halfmoves normalization
        x_float[18] /= 200.0 # total_moves normalization

        y_policy = row[1280:1282].view(np.uint16)[0]
        y_value = row[1282:1286].view(np.float32)[0]
        moves_left = row[1286:].view(np.float32)[0]

        # Return tensor (X as float32 for network)
        return (
            x_float,
            torch.tensor(int(y_policy), dtype=torch.long),
            torch.tensor(y_value, dtype=torch.float32),
            torch.tensor(moves_left, dtype=torch.float32),
        )
