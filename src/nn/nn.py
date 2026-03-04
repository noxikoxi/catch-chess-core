import argparse
import pathlib
import torch
import torch.nn as nn
import torch.optim as optim
from torchsummary import summary
from tqdm import tqdm
from torch.utils.data import DataLoader, random_split
from src.nn.dataloader import ChessDataset
import matplotlib.pyplot as plt
import pandas as pd
import numpy as np


class ResidualBlock(nn.Module):
    # Squeeze and Excitation block used if `use_se`= true
    def __init__(self, channels, se_ratio=4, kernel_size=3, padding='same', activation=nn.ReLU(), use_se=False):
        super().__init__()
        self.conv1 = nn.Conv2d(channels, channels, kernel_size=kernel_size, padding=padding)
        self.bn1 = nn.BatchNorm2d(channels)
        self.conv2 = nn.Conv2d(channels, channels, kernel_size=kernel_size, padding=padding)
        self.bn2 = nn.BatchNorm2d(channels)
        self.activation = activation

        self.use_se = use_se
        self.se_fc1 = None
        self.se_fc2 = None
        if self.use_se:
            self.se_fc1 = nn.Linear(channels, channels // se_ratio)
            self.se_fc2 = nn.Linear(channels // se_ratio, channels * 2)

    def forward(self, x):
        residual = x
        out = self.activation(self.bn1(self.conv1(x)))
        out = self.bn2(self.conv2(out))

        if self.use_se:
            # Global average pool
            se = out.mean(dim=[2, 3]) # [B, C, 8, 8] -> [B, C, 1]
            se = self.activation(self.se_fc1(se))
            se = self.se_fc2(se)

            scale, bias = se.chunk(2, dim=1) # split into two equal parts, Both with shape [B, C]
            scale = torch.sigmoid(scale).unsqueeze(-1).unsqueeze(-1) # [B, C] -> [B, C, 1, 1]
            bias = bias.unsqueeze(-1).unsqueeze(-1) # [B, C] -> [B, C, 1, 1]
            out = out * scale + bias

        return self.activation(out + residual)


class EarlyStopping:
    def __init__(self, patience=6, verbose=False, delta=0.0001, path='best_model.pt'):
        self.patience = patience
        self.verbose = verbose
        self.counter = 0
        self.best_val_loss = None
        self.early_stop = False
        self.val_loss_min = np.inf
        self.delta = delta
        self.path = path

    def __call__(self, val_loss, model):
        if self.best_val_loss is None:
            self.best_val_loss = val_loss
            self.save_checkpoint(val_loss, model)
        elif val_loss < self.best_val_loss - self.delta:
            self.best_val_loss = val_loss
            self.save_checkpoint(val_loss, model)
            self.counter = 0
        else:
            self.counter += 1
            if self.verbose:
                tqdm.write(f'EarlyStopping counter: {self.counter} out of {self.patience}')
            if self.counter >= self.patience:
                self.early_stop = True


    def save_checkpoint(self, val_loss, model):
        if self.verbose:
            tqdm.write(f'Validation loss decreased ({self.val_loss_min:.6f} --> {val_loss:.6f}).  Saving model ...')

        orig_device = next(model.parameters()).device
        orig_dtype = next(model.parameters()).dtype

        model.eval()
        model.to("cpu").to(torch.float32)
        example = torch.randn(1, 20, 8, 8).to(torch.float32)
        with torch.no_grad():
            traced_model = torch.jit.trace(model, example)
            traced_model.save(self.path)

        model.to(orig_device).to(orig_dtype)
        model.train()

        self.val_loss_min = val_loss


# Define model
class ChessNet(nn.Module):
    def __init__(self, residual_blocks=10, channels=256, use_se=False):
        super(ChessNet, self).__init__()
        # Input: 20 tables
        self.conv_input = nn.Sequential(
            nn.Conv2d(20, channels, kernel_size=3, padding=1),
            nn.BatchNorm2d(channels),
            nn.ReLU()
        )

        self.residual_layers = nn.Sequential(
            *[ResidualBlock(channels, use_se=use_se) for _ in range(residual_blocks)],
        )

        # Policy head (From-To moves)
        self.policy_head = nn.Sequential(
            nn.Conv2d(channels, 73, kernel_size=1),
            nn.BatchNorm2d(73),
            nn.ReLU(),
            nn.Flatten(), # → [B, 4672]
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

        # Moves Left Head
        self.moves_left_head = nn.Sequential(
            nn.Conv2d(channels, 8, kernel_size=1),
            nn.BatchNorm2d(8),
            nn.ReLU(),
            nn.Flatten(),
            nn.Linear(8 * 64, 128),
            nn.ReLU(),
            nn.Linear(128, 1),
            nn.Softplus() # always positive value
        )

    def forward(self, x):
        x = self.conv_input(x)
        x = self.residual_layers(x)
        policy = self.policy_head(x)
        value = self.value_head(x)
        moves_left = self.moves_left_head(x)
        return policy, value, moves_left

def train(
        dataset_path: pathlib.Path,
        weights_path: pathlib.Path,
        total_iterations: int,
        batch_size: int,
        n_workers: int,
        residual_layers: int,
        save_every_iterations: int = 10000,
        test_every_iterations: int = 1000,
        save_train_history_every_iterations: int = 100,
        use_se: bool = False
):
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"Using: {device} device")

    full_dataset = ChessDataset(dataset_path)
    train_size = int(0.96 * len(full_dataset))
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
    model = ChessNet(residual_layers, use_se=use_se).to(device)

    summary(model, (20, 8, 8))

    print(f"Total samples: {len(full_dataset)}")
    print(f"Training samples: {len(train_dataset)}")
    print(f"Testing samples: {len(test_dataset)}")

    weights_path.mkdir(parents=True, exist_ok=True)

    optimizer = optim.SGD(
        model.parameters(),
        lr=0.1,
        momentum=0.9,
        weight_decay=0.0001
    )

    lr_scheduler = optim.lr_scheduler.CosineAnnealingLR(
        optimizer,
        T_max=total_iterations,
        eta_min=1e-4
    )

    # Loss criteria
    criterion_policy = nn.CrossEntropyLoss()
    criterion_value = nn.MSELoss()
    criterion_moves_left = nn.MSELoss()

    model.train()
    current_iteration = 0
    pbar = tqdm(total=total_iterations, desc="Training")

    train_history = {
        'iteration': [],
        'loss': [],
        'policy_loss': [],
        'value_loss': [],
        "moves_left_loss": []
    }
    test_history = {
        'iteration': [],
        'policy_acc': [],
        'value_loss': [],
        "moves_left_loss": [],
    }

    early_stopping = EarlyStopping(patience=6, verbose=True, path= weights_path / "best_model.pt")

    tqdm.write("Training started. Press Ctrl+C to stop and save results.")
    try:
        while current_iteration < total_iterations:
            for X, y_pol, y_val, y_moves in train_loader:
                if current_iteration >= total_iterations:
                    break
                X, y_pol, y_val, y_moves = X.to(device), y_pol.to(device), y_val.to(device), y_moves.to(device)

                optimizer.zero_grad()
                with torch.amp.autocast(device_type='cuda', dtype=torch.bfloat16):
                    pred_pol, pred_val, pred_m = model(X)
                    loss_p = criterion_policy(pred_pol, y_pol)
                    loss_v = criterion_value(pred_val.squeeze(), y_val)
                    loss_m = criterion_moves_left(pred_m.squeeze(), y_moves)
                    loss = loss_p + 0.5 * loss_v + 0.1 * loss_m

                    if current_iteration % save_train_history_every_iterations == 0:
                        train_history["iteration"].append(current_iteration)
                        train_history["loss"].append(loss.item())
                        train_history["policy_loss"].append(loss_p.item())
                        train_history["value_loss"].append(loss_v.item())
                        train_history["moves_left_loss"].append(loss_m.item())

                        pbar.set_postfix({
                            "loss": f"{loss.item():.4f}",
                            "pol": f"{loss_p.item():.4f}",
                            "val": f"{loss_v.item():.4f}",
                            "ml": f"{loss_m.item():.4f}",
                            "lr": f"{lr_scheduler.get_last_lr()[0]:.6f}",
                        })

                loss.backward()
                torch.nn.utils.clip_grad_norm_(model.parameters(), max_norm=1.0)
                optimizer.step()
                optimizer.zero_grad()

                # Update the Learning Rate based on the current iteration
                lr_scheduler.step()

                # accuracy calculations
                if current_iteration % test_every_iterations == 0:
                    model.eval()
                    total_correct = 0
                    total_value_loss = 0.0
                    total_moves_left_loss = 0.0

                    with torch.no_grad():
                        # Check how many correct moves network predicted
                        for x_test, y_p, y_v, y_m in test_loader:
                            x_test = x_test.to(device)
                            y_p = y_p.to(device)
                            y_v = y_v.to(device)
                            y_m = y_m.to(device)

                            policy_pred, value_pred, moves_left_pred = model(x_test)

                            pred_move = torch.argmax(policy_pred, dim=1)
                            total_correct += (pred_move == y_p).sum().item()

                            val_loss = torch.nn.functional.mse_loss(value_pred.squeeze(), y_v)
                            total_value_loss += val_loss.item() * x_test.size(0)

                            moves_left_loss = torch.nn.functional.mse_loss(moves_left_pred.squeeze(), y_m)
                            total_moves_left_loss += moves_left_loss.item() * x_test.size(0)

                    avg_acc = total_correct / test_size
                    avg_val_mse = total_value_loss / test_size
                    avg_moves_left = total_moves_left_loss / test_size

                    test_history['iteration'].append(current_iteration)
                    test_history['policy_acc'].append(avg_acc)
                    test_history['value_loss'].append(avg_val_mse)
                    test_history['moves_left_loss'].append(avg_moves_left)

                    tqdm.write(
                        f"[TEST  {current_iteration:>6}] "
                        f"acc={avg_acc:.2%} "
                        f"val={avg_val_mse:.4f} "
                        f"ml={avg_moves_left:.4f}"
                    )

                    early_stopping(avg_val_mse, model)
                    if early_stopping.early_stop:
                        tqdm.write("Early stopping...")
                        break

                    model.train()

                current_iteration += 1
                pbar.update(1)

                if current_iteration % save_every_iterations == 0:
                    ckpt_path = args.weights_path / f"model_it{current_iteration}.pt"
                    # Saved as TorchScript for C++
                    model.eval()
                    model.to("cpu").to(torch.float32)
                    example_input = torch.randn(1, 20, 8, 8).to(torch.float32)
                    torch.jit.trace(model, example_input).save(ckpt_path)
                    model.train()
        pbar.close()
    except KeyboardInterrupt:
        tqdm.write("\n[!] Training interrupted by user.")
        tqdm.write("Saving the current state and generating final plots...")
    finally:
        # This block runs ALWAYS (whether training finished or was interrupted)

        # Export data
        train_df = pd.DataFrame(train_history)
        test_df = pd.DataFrame(test_history)
        train_df.to_csv(weights_path / "training_log.csv", index=False)
        test_df.to_csv(weights_path / "test_log.csv", index=False)

        plt.figure(figsize=(16, 6))

        # Train Dashboard
        plt.subplot(2, 2, 1)
        plt.plot(train_df['iteration'], train_df['loss'], label='Total Loss')
        plt.title('Training Loss')
        plt.xlabel('Iteration')
        plt.ylabel('Loss')
        plt.grid(True)

        plt.subplot(2, 2, 2)
        plt.plot(train_df['iteration'], train_df['policy_loss'], label='Total Policy Loss')
        plt.title('Train Policy Loss')
        plt.xlabel('Iteration')
        plt.ylabel('Policy Loss')
        plt.grid(True)

        # Accuracy chart
        plt.subplot(2, 2, 3)
        plt.plot(train_df['iteration'], train_df['value_loss'], label='Total Value Loss')
        plt.title('Train Value Loss')
        plt.xlabel('Iteration')
        plt.ylabel('Value Loss')
        plt.grid(True)

        # Moves Left chart
        plt.subplot(2, 2, 4)
        plt.plot(train_df['iteration'], train_df['moves_left_loss'], label='Total Moves Left Loss')
        plt.title('Train Moves Left Loss')
        plt.xlabel('Iteration')
        plt.ylabel('Moves Left Loss')
        plt.grid(True)

        plt.tight_layout()
        plt.savefig(weights_path / "dashboard_train.png")

        # Test Dashboard
        plt.figure(figsize=(12, 5))

        # Policy Accuracy
        plt.subplot(1, 3, 1)
        plt.plot(test_df['iteration'], test_df['policy_acc'], marker='o', color='green', linewidth=2)
        plt.title('Test Policy Accuracy (Top-1)')
        plt.ylabel('Accuracy (%)')
        plt.xlabel('Iteration')
        plt.grid(True)

        # Value MSE
        plt.subplot(1, 3, 2)
        plt.plot(test_df['iteration'], test_df['value_loss'], marker='s', color='darkred', linewidth=2)
        plt.title('Test Value MSE')
        plt.ylabel('MSE Loss')
        plt.xlabel('Iteration')
        plt.grid(True)

        # Value MSE
        plt.subplot(1, 3, 3)
        plt.plot(test_df['iteration'], test_df['moves_left_loss'], marker='s', color='orange', linewidth=2)
        plt.title('Test Moves Left MSE')
        plt.ylabel('Moves Left Loss')
        plt.xlabel('Iteration')
        plt.grid(True)

        plt.tight_layout()
        plt.savefig(weights_path / "dashboard_test.png")

        # Final save
        final_path =  weights_path / "final_model.pt"
        model.eval()
        model.to("cpu").to(torch.float32)
        example_input = torch.randn(1, 20, 8, 8).to(torch.float32)
        torch.jit.trace(model, example_input).save(final_path)
        tqdm.write(f"Model saved at {final_path}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--dataset_path", type=pathlib.Path, required=True)
    parser.add_argument("--weights_path", type=pathlib.Path, default=pathlib.Path("./weights"))
    parser.add_argument("--batch_size", type=int, default=1024)
    parser.add_argument("--residual_layers", type=int, default=10)
    parser.add_argument("--iterations", type=int, default=50_000)
    parser.add_argument("--threads", type=int, default=4)
    parser.add_argument("--use_se", type=bool, default=False)
    args = parser.parse_args()

    train(
        dataset_path=args.dataset_path,
        weights_path=args.weights_path,
        total_iterations=args.iterations,
        batch_size=args.batch_size,
        n_workers=args.threads,
        residual_layers=args.residual_layers,
        use_se=args.use_se
    )