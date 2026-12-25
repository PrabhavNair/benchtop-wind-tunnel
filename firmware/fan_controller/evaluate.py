# Honest evaluation of the surrogate on airfoils it has never seen.
# train.py splits by row, so the same shape ends up in train and val at
# different angles. Here whole shapes are held out instead, and the
# normalization stats come from the training shapes only.
#
# usage (from neural-wind-tunnel/): python evaluate.py

import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import torch
import torch.nn as nn

from model import INPUT_FEATURES, OUTPUT_TARGETS, SurrogateModel
from train import load_dataset, BATCH_SIZE, LEARNING_RATE, NUM_EPOCHS

HERE = Path(__file__).resolve().parent
TEST_FRACTION = 0.15
SEED = 0


def r2(y, p):
    return 1 - ((y - p) ** 2).sum() / ((y - y.mean()) ** 2).sum()


def main():
    X, y = load_dataset(HERE / "dataset_train.csv")

    # one group per airfoil shape (m, p, t)
    shape_keys = np.round(X[:, :3], 6)
    _, groups = np.unique(shape_keys, axis=0, return_inverse=True)
    groups = groups.ravel()
    n_shapes = groups.max() + 1

    rng = np.random.default_rng(SEED)
    test_shapes = rng.choice(n_shapes, size=int(n_shapes * TEST_FRACTION), replace=False)
    test_mask = np.isin(groups, test_shapes)
    X_tr, y_tr = X[~test_mask], y[~test_mask]
    X_te, y_te = X[test_mask], y[test_mask]
    print(f"{n_shapes} shapes: {n_shapes - len(test_shapes)} train, {len(test_shapes)} test "
          f"({len(X_tr)} / {len(X_te)} rows)")

    # normalize with training stats only
    xm, xs = X_tr.mean(0), X_tr.std(0)
    ym, ys = y_tr.mean(0), y_tr.std(0)
    Xt = torch.tensor((X_tr - xm) / xs)
    yt = torch.tensor((y_tr - ym) / ys)

    torch.manual_seed(SEED)
    model = SurrogateModel()
    opt = torch.optim.Adam(model.parameters(), lr=LEARNING_RATE)
    loss_fn = nn.MSELoss()
    for epoch in range(NUM_EPOCHS):
        model.train()
        perm = torch.randperm(len(Xt))
        for i in range(0, len(Xt), BATCH_SIZE):
            b = perm[i:i + BATCH_SIZE]
            loss = loss_fn(model(Xt[b]), yt[b])
            opt.zero_grad()
            loss.backward()
            opt.step()

    model.eval()
    with torch.no_grad():
        pred = model(torch.tensor((X_te - xm) / xs)).numpy() * ys + ym

    results = {"test_shapes": int(len(test_shapes)), "test_rows": int(len(X_te))}
    for j, name in enumerate(OUTPUT_TARGETS):
        mae = float(np.abs(pred[:, j] - y_te[:, j]).mean())
        results[name] = {"mae": mae, "r2": float(r2(y_te[:, j], pred[:, j]))}
        print(f"{name}: MAE {mae:.4f}, R2 {results[name]['r2']:.3f}")

    with open(HERE / "results.json", "w") as f:
        json.dump(results, f, indent=2)

    fig, axes = plt.subplots(1, 2, figsize=(10, 4.5), dpi=150)
    for j, (ax, name) in enumerate(zip(axes, OUTPUT_TARGETS)):
        lo, hi = min(y_te[:, j].min(), pred[:, j].min()), max(y_te[:, j].max(), pred[:, j].max())
        ax.scatter(y_te[:, j], pred[:, j], s=10, alpha=0.5, color="#2a78d6", linewidths=0)
        ax.plot([lo, hi], [lo, hi], "--", color="#888", linewidth=1)
        ax.set(xlabel=f"XFoil {name.upper()}", ylabel=f"Predicted {name.upper()}",
               title=f"{name.upper()} on unseen airfoils (R² {results[name]['r2']:.3f})")
        ax.grid(True, alpha=0.2)
    fig.tight_layout()
    fig.savefig(HERE / "pred_vs_xfoil.png", bbox_inches="tight")
    print("saved results.json and pred_vs_xfoil.png")


if __name__ == "__main__":
    main()
