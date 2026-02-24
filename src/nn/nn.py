import argparse
import pathlib
import torch
import os
import torch.nn as nn
import torch.optim as optim
from tqdm import tqdm
from torch.utils.data import DataLoader
from src.nn.dataloader import ChessDataset
import matplotlib as plt
import pandas as pd


class ResidualBlock(nn.Module):
    def __init__(self, channels, kernel_size=3, padding='same', activation=nn.ReLU()):
        super().__init__()
        self.conv1 = nn.Conv2d(channels, channels, kernel_size=kernel_size, padding=padding)
        self.bn1 = nn.BatchNorm2d(channels)
        self.conv2 = nn.Conv2d(channels, channels, kernel_size=kernel_size, padding=padding)
        self.bn2 = nn.BatchNorm2d(channels)
        self.activation = activation

    def forward(self, x):
        residual = x
        out = self.activation(self.bn1(self.conv1(x)))
        out = self.bn2(self.conv2(out))
        return self.activation(out + residual)


# Define model
class ChessNet(nn.Module):
    def __init__(self, residual_blocks=10, channels=256):
        super(ChessNet, self).__init__()
        # Input: 20 tables
        self.conv_input = nn.Sequential(
            nn.Conv2d(20, channels, kernel_size=3, padding=1),
            nn.BatchNorm2d(channels),
            nn.ReLU()
        )

        self.residual_layers = nn.Sequential(
            *[ResidualBlock(channels) for _ in range(residual_blocks)],
        )

        # Policy head (From-To moves)
        self.policy_head = nn.Sequential(
            nn.Conv2d(channels, 32, kernel_size=1),
            nn.BatchNorm2d(32),
            nn.ReLU(),
            nn.Flatten(),
            nn.Linear(32 * 8 * 8, 4352) # Max move value is 4288, but 4352 is divisible by 64
        )

        # Value Head
        self.value_head = nn.Sequential(
            nn.Conv2d(channels, 1, kernel_size=1),
            nn.BatchNorm2d(1),
            nn.ReLU(),
            nn.Flatten(),
            nn.Linear(1 * 8 * 8, channels),
            nn.ReLU(),
            nn.Linear(channels, 1),
            nn.Tanh()
        )

    def forward(self, x):
        x = self.conv_input(x)
        x = self.residual_layers(x)
        policy = self.policy_head(x)
        value = self.value_head(x)
        return policy, value

def train(
        dataset_path: pathlib.Path,
        weights_path: pathlib.Path,
        total_iterations: int,
        batch_size: int,
        n_workers: int,
        save_every_iterations: int = 5000,
        test_every_iterations: int = 1000,
):
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"Using: {device} device")

    dataset = ChessDataset(dataset_path)
    loader = DataLoader(
        dataset,
        batch_size=batch_size,
        shuffle=True,
        num_workers=n_workers,
        pin_memory=True
    )

    weights_path.mkdir(parents=True, exist_ok=True)

    model = ChessNet().to(device)
    optimizer = optim.Adam(model.parameters(), lr=0.001)
    scaler = torch.amp.GradScaler('cuda')

    # Loss criteria
    criterion_policy = nn.CrossEntropyLoss()
    criterion_value = nn.MSELoss()

    model.train()
    current_iteration = 0
    pbar = tqdm(total=total_iterations, desc="Training")

    history = {
        'iteration': [],
        'loss': [],
        'policy_acc': []
    }

    while current_iteration < total_iterations:
        for X, y_pol, y_val in loader:
            if current_iteration >= total_iterations:
                break
            X, y_pol, y_val = X.to(device), y_pol.to(device), y_val.to(device)

            optimizer.zero_grad()
            with torch.amp.autocast(device_type='cuda'):
                pred_pol, pred_val = model(X)
                loss_p = criterion_policy(pred_pol, y_pol)
                loss_v = criterion_value(pred_val.squeeze(), y_val)
                loss = loss_p + loss_v

            scaler.scale(loss).backward()
            scaler.step(optimizer)
            scaler.update()

            # accuracy calculations
            if current_iteration % test_every_iterations == 0:
                with torch.no_grad():
                    # Check how many correct moves network returned
                    pred_move = torch.argmax(pred_pol, dim=1)
                    correct_moves = (pred_move == y_pol).sum().item()
                    accuracy = correct_moves / batch_size

                history['iteration'].append(current_iteration)
                history['loss'].append(loss.item())
                history['policy_acc'].append(accuracy)
                pbar.set_postfix({
                    "loss": f"{loss.item():.4f}",
                    "acc": f"{accuracy:.2%}"
                })

            current_iteration += 1
            pbar.update(1)

            if current_iteration % save_every_iterations == 0:
                ckpt_path = os.path.join(args.weights_path, f"model_it{current_iteration}.pt")
                # Saved as TorchScript for C++
                model.eval()
                example = torch.randn(1, 20, 8, 8).to(device)
                torch.jit.trace(model, example).save(ckpt_path)
                model.train()

    pbar.close()

    # Export data
    df = pd.DataFrame(history)
    df.to_csv(weights_path / "training_log.csv", index=False)

    plt.figure(figsize=(12, 5))

    # Loss chart
    plt.subplot(1, 2, 1)
    plt.plot(df['iteration'], df['loss'], label='Total Loss')
    plt.title('Training Loss')
    plt.xlabel('Iteration')
    plt.ylabel('Loss')
    plt.grid(True)

    # Accuracy chart
    plt.subplot(1, 2, 2)
    plt.plot(df['iteration'], df['policy_acc'], color='orange', label='Policy Accuracy')
    plt.title('Policy Accuracy (Top-1)')
    plt.xlabel('Iteration')
    plt.ylabel('Accuracy')
    plt.grid(True)

    plt.tight_layout()
    plt.savefig(weights_path / "training_metrics.png")

    # Final save
    final_path =  weights_path / "final_model.pt"
    model.eval()
    torch.jit.trace(model, torch.randn(1, 20, 8, 8).to(device)).save(final_path)
    print(f"Training finished! Model saved at {final_path}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--dataset_path", type=pathlib.Path, required=True)
    parser.add_argument("--weights_path", type=pathlib.Path, default=pathlib.Path("./weights"))
    parser.add_argument("--batch_size", type=int, default=1024)
    parser.add_argument("--iterations", type=int, default=50_000)
    parser.add_argument("--threads", type=int, default=4)
    args = parser.parse_args()

    train(
        dataset_path=args.dataset_path,
        weights_path=args.weights_path,
        total_iterations=args.iterations,
        batch_size=args.batch_size,
        n_workers=args.threads
    )