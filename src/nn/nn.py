import argparse
import pathlib
import torch
import torch.nn as nn
import torch.optim as optim
from tqdm import tqdm
from torch.utils.data import DataLoader, random_split
from src.nn.dataloader import ChessDataset
import matplotlib.pyplot as plt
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
        save_train_history_every_iterations: int = 100,
):
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"Using: {device} device")

    full_dataset = ChessDataset(dataset_path)
    train_size = int(0.98 * len(full_dataset))
    test_size = len(full_dataset) - train_size

    generator = torch.Generator().manual_seed(42)

    train_dataset, test_dataset = random_split(
        full_dataset,
        [train_size, test_size],
        generator=generator
    )

    train_loader = DataLoader(
        train_dataset,
        batch_size=batch_size,
        shuffle=True,
        num_workers=n_workers,
        pin_memory=True  # Faster data transfer to GPU
    )

    test_loader = DataLoader(
        test_dataset,
        batch_size=batch_size,
        shuffle=False,
        num_workers=n_workers,
        pin_memory=True
    )

    print(f"Total samples: {len(full_dataset)}")
    print(f"Training samples: {len(train_dataset)}")
    print(f"Testing samples: {len(test_dataset)}")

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

    train_history = {
        'iteration': [],
        'loss': [],
        'policy_loss': [],
        'value_loss': [],
    }
    test_history = {
        'iteration': [],
        'policy_acc': [],
        'value_loss': []
    }

    print("Training started. Press Ctrl+C to stop and save results.")
    try:
        while current_iteration < total_iterations:
            for X, y_pol, y_val in train_loader:
                if current_iteration >= total_iterations:
                    break
                X, y_pol, y_val = X.to(device), y_pol.to(device), y_val.to(device)

                optimizer.zero_grad()
                with torch.amp.autocast(device_type='cuda'):
                    pred_pol, pred_val = model(X)
                    loss_p = criterion_policy(pred_pol, y_pol)
                    loss_v = criterion_value(pred_val.squeeze(), y_val)
                    loss = loss_p + (1.2 * loss_v)

                    if current_iteration % save_train_history_every_iterations == 0:
                        train_history["iteration"].append(current_iteration)
                        train_history["loss"].append(loss.item())
                        train_history["policy_loss"].append(loss_p.item())
                        train_history["value_loss"].append(loss_v.item())

                scaler.scale(loss).backward()
                scaler.step(optimizer)
                scaler.update()

                # accuracy calculations
                if current_iteration % test_every_iterations == 0:
                    model.eval()
                    total_correct = 0
                    total_value_loss = 0.0

                    with torch.no_grad():
                        # Check how many correct moves network predicted
                        for x_test, y_p, y_v in test_loader:
                            x_test = x_test.to(device)
                            y_p = y_p.to(device)
                            y_v = y_v.to(device)

                            policy_pred, value_pred = model(x_test)

                            pred_move = torch.argmax(policy_pred, dim=1)
                            total_correct += (pred_move == y_p).sum().item()

                            val_loss = torch.nn.functional.mse_loss(value_pred.squeeze(), y_v)
                            total_value_loss += val_loss.item() * x_test.size(0)

                    avg_acc = total_correct / test_size
                    avg_val_mse = total_value_loss / test_size

                    test_history['iteration'].append(current_iteration)
                    test_history['policy_acc'].append(avg_acc)
                    test_history['value_loss'].append(avg_val_mse)

                    pbar.set_postfix({
                        "loss": f"{loss.item():.4f}",
                        "test_value_loss": f"{avg_val_mse:.4f}",
                        "test_acc": f"{avg_acc:.2%}"
                    })

                    model.train()

                current_iteration += 1
                pbar.update(1)

                if current_iteration % save_every_iterations == 0:
                    ckpt_path = args.weights_path / f"model_it{current_iteration}.pt"
                    # Saved as TorchScript for C++
                    model.eval()
                    example = torch.randn(1, 20, 8, 8).to(device)
                    torch.jit.trace(model, example).save(ckpt_path)
                    model.train()
        pbar.close()
    except KeyboardInterrupt:
        print("\n[!] Training interrupted by user.")
        print("Saving the current state and generating final plots...")
    finally:
        # This block runs ALWAYS (whether training finished or was interrupted)

        # Export data
        train_df = pd.DataFrame(train_history)
        test_df = pd.DataFrame(test_history)
        train_df.to_csv(weights_path / "training_log.csv", index=False)
        test_df.to_csv(weights_path / "test_log.csv", index=False)

        plt.figure(figsize=(16, 6))

        # Train Dashboard
        plt.subplot(1, 3, 1)
        plt.plot(train_df['iteration'], train_df['loss'], label='Total Loss')
        plt.title('Training Loss')
        plt.xlabel('Iteration')
        plt.ylabel('Loss')
        plt.grid(True)

        plt.subplot(1, 3, 2)
        plt.plot(train_df['iteration'], train_df['policy_loss'], label='Total Policy Loss')
        plt.title('Train Policy Loss')
        plt.xlabel('Iteration')
        plt.ylabel('Policy Loss')
        plt.grid(True)

        # Accuracy chart
        plt.subplot(1, 3, 3)
        plt.plot(train_df['iteration'], train_df['value_loss'], label='Total Value Loss')
        plt.title('Train Value Loss')
        plt.xlabel('Iteration')
        plt.ylabel('Value Loss')
        plt.grid(True)

        plt.tight_layout()
        plt.savefig(weights_path / "dashboard_train.png")

        # Test Dashboard
        plt.figure(figsize=(12, 5))

        # Policy Accuracy
        plt.subplot(1, 2, 1)
        plt.plot(test_df['iteration'], test_df['policy_acc'], marker='o', color='green', linewidth=2)
        plt.title('Test Policy Accuracy (Top-1)')
        plt.ylabel('Accuracy (%)')
        plt.xlabel('Iteration')
        plt.grid(True)

        # Value MSE
        plt.subplot(1, 2, 2)
        plt.plot(test_df['iteration'], test_df['value_loss'], marker='s', color='darkred', linewidth=2)
        plt.title('Test Value MSE')
        plt.ylabel('MSE Loss')
        plt.xlabel('Iteration')
        plt.grid(True)

        plt.tight_layout()
        plt.savefig(weights_path / "dashboard_test.png")

        # Final save
        final_path =  weights_path / "final_model.pt"
        model.eval()
        torch.jit.trace(model, torch.randn(1, 20, 8, 8).to(device)).save(final_path)
        print(f"Model saved at {final_path}")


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