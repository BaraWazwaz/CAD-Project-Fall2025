import matplotlib.pyplot as plt
import numpy as np

def read_pipeline_file(filename="pipeline.txt"):
    stages = ["IF", "RR", "IE", "MA", "WB"]
    grid = []
    with open(filename, "r") as f:
        lines = [line.rstrip("\n") for line in f if line.strip()]
    SLOT_WIDTH = 7
    for line in lines:
        row = []
        for i in range(0, len(line), SLOT_WIDTH):
            cell = line[i:i+SLOT_WIDTH].strip()
            row.append(cell)
        grid.append(row)
    max_len = max(len(row) for row in grid)
    for row in grid:
        while len(row) < max_len:
            row.append("")
    return stages, grid

def plot_pipeline(stages, grid):
    n_stages = len(stages)
    n_cycles = len(grid[0])
    fig, ax = plt.subplots(figsize=(1.2 * n_cycles, 1.2 * n_stages))
    for s in range(n_stages):
        for t in range(n_cycles):
            text = grid[s][t]
            if text == "":
                continue
            rect = plt.Rectangle((t, n_stages - 1 - s), 1, 1, fill=False)
            ax.add_patch(rect)
            ax.text(t + 0.5, n_stages - 1 - s + 0.5, text, ha="center", va="center", fontsize=10)
    ax.set_xlim(0, n_cycles)
    ax.set_ylim(0, n_stages)
    ax.set_xticks(np.arange(0.5, n_cycles, 1))
    ax.set_xticklabels([str(i + 1) for i in range(n_cycles)])
    ax.set_yticks(np.arange(0.5, n_stages, 1))
    ax.set_yticklabels(stages[::-1])
    ax.set_xlabel("Clock cycle")
    ax.set_ylabel("Pipeline stage")
    ax.set_title("Pipeline Timing Diagram")
    ax.grid(True, which="both", linestyle="--", linewidth=0.5)
    plt.tight_layout()
    plt.savefig("pipeline.png")

if __name__ == "__main__":
    stages, grid = read_pipeline_file("pipeline.txt")
    plot_pipeline(stages, grid)