import torch
import torch.nn as nn
import torch.optim as optim
from torch.utils.data import DataLoader
from src.nn.dataloader import ChessDataset

# Define model
class ResidualBlock(nn.Module):
    def __init__(self, channels):
        super().__init__()
        self.conv1 = nn.Conv2d(channels, channels, kernel_size=3, padding=1)
        self.bn1 = nn.BatchNorm2d(channels)
        self.conv2 = nn.Conv2d(channels, channels, kernel_size=3, padding=1)
        self.bn2 = nn.BatchNorm2d(channels)
        self.relu = nn.ReLU()

    def forward(self, x):
        residual = x
        out = self.relu(self.bn1(self.conv1(x)))
        out = self.bn2(self.conv2(out))
        out += residual  # Skip connections
        return self.relu(out)


class ChessNet(nn.Module):
    def __init__(self):
        super(ChessNet, self).__init__()
        # Input: 20 tables
        self.conv_block = nn.Sequential(
            nn.Conv2d(20, 64, kernel_size=3, padding=1),
            nn.BatchNorm2d(64),
            nn.ReLU(),
            nn.Conv2d(64, 128, kernel_size=3, padding=1),
            nn.BatchNorm2d(128),
            nn.ReLU(),
            nn.Conv2d(128, 64, kernel_size=3, padding=1),
            nn.BatchNorm2d(64),
            nn.ReLU(),
        )

        # Flattened size: 64 * 8 * 8 = 4096
        self.flatten = nn.Flatten()

        # Policy Head
        # size 20480 is every possible combination of an encoded move
        self.policy_head = nn.Linear(64 * 8 * 8, 32768)

        # Value Head (position score from -1 to 1)
        self.value_head = nn.Sequential(
            nn.Linear(64 * 8 * 8, 128),
            nn.ReLU(),
            nn.Linear(128, 1),
            nn.Tanh()  # Tanh [-1, 1]
        )

    def forward(self, x):
        x = self.conv_block(x)
        x = self.flatten(x)
        policy = self.policy_head(x)
        value = self.value_head(x)
        return policy, value


def train():
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"Using: {device} device")

    dataset_path = "/home/cacht/chess_engines/chessdata/KingBaseLite2019/dataset.bin"
    dataset = ChessDataset(dataset_path)
    loader = DataLoader(
        dataset,
        batch_size=1024,
        shuffle=True,
        num_workers=4,
        pin_memory=True
    )

    model = ChessNet().to(device)
    optimizer = optim.Adam(model.parameters(), lr=0.001)

    # Loss criteria
    criterion_policy = nn.CrossEntropyLoss()
    criterion_value = nn.MSELoss()

    model.train()
    for epoch in range(5):
        running_loss = 0.0
        for i, (images, moves, values) in enumerate(loader):
            images, moves, values = images.to(device), moves.to(device), values.to(device)

            optimizer.zero_grad()

            pred_policy, pred_value = model(images)

            loss_p = criterion_policy(pred_policy, moves)
            loss_v = criterion_value(pred_value.squeeze(), values)

            loss = loss_p + loss_v

            loss.backward()
            optimizer.step()

            running_loss += loss.item()
            if i % 100 == 99:
                print(f"[{epoch + 1}, {i + 1:5d}] loss: {running_loss / 100:.3f}")
                running_loss = 0.0

    model.eval()
    example_input = torch.randn(1, 20, 8, 8).to(device)
    traced_script = torch.jit.trace(model, example_input)
    traced_script.save("chess_model.pt")
    print("Model saves as chess_model.pt")


if __name__ == "__main__":
    train()