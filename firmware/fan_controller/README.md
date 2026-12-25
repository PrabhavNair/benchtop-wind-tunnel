# Aero Surrogate

A small neural network that predicts an airfoil's lift and drag coefficients (CL, CD) from its shape and angle of attack, trained on XFoil simulations, plus an LLM agent that can call it as a tool.

XFoil takes a second or more per angle and sometimes fails to converge; the trained network answers in milliseconds.

## How it works

### 1. Dataset ([`neural-wind-tunnel/build_dataset.py`](neural-wind-tunnel/build_dataset.py))
- Samples **400 random NACA 4-digit airfoils**: max camber 0 to 6%, camber position 20 to 60% of chord, thickness 6 to 18%.
- Runs XFoil on each at **11 angles of attack** (−6° to 14°, 2° steps), at Re = 200,000.
- **4,400 runs, 3,984 converged** (90.5%). Non-converged points are dropped.
- Output: [`dataset_train.csv`](neural-wind-tunnel/dataset_train.csv) with m, p, t, alpha, CL, CD, CM.

### 2. Model ([`neural-wind-tunnel/model.py`](neural-wind-tunnel/model.py))
An MLP: 4 inputs (m, p, t, alpha) → 64 → 64 → 2 outputs (CL, CD), ReLU activations. Inputs and outputs are normalized to mean 0, std 1.

### 3. Training ([`neural-wind-tunnel/train.py`](neural-wind-tunnel/train.py))
Adam (lr 1e-3), batch size 32, 200 epochs, MSE loss, 15% validation split.

![Training loss](neural-wind-tunnel/training_loss.png)

### 4. Agent ([`agent.py`](agent.py), [`tools.py`](tools.py))
An LLM agent (Groq) with tools that include querying the surrogate model and searching a small airfoil knowledge base (ChromaDB, built from the `.dat` files in [`data/`](data/)). [`tunnel_serial.py`](tunnel_serial.py) talks to the [benchtop wind tunnel](https://github.com/PrabhavNair/benchtop-wind-tunnel)'s ESP32 over USB.

## Results

<!-- Day 9: numbers from evaluate.py go here -->

## Run it

```bash
python -m venv .venv
.venv\Scripts\Activate.ps1        # macOS/Linux: source .venv/bin/activate
pip install -r requirements.txt

# surrogate
cd neural-wind-tunnel
python train.py          # trains on dataset_train.csv (XFoil not needed)
python predict.py        # example predictions
python build_dataset.py  # optional: regenerate the dataset (needs XFoil, ~5 min)
cd ..

# agent
copy .env.example .env   # then put your Groq API key in .env
python ingest.py         # builds the ChromaDB knowledge base
python chat.py           # start chatting with the agent
```

## Limitations
- Only NACA 4-digit shapes, one Reynolds number (200,000), and angles from −6° to 14°. Anything outside that range is extrapolation.
- XFoil is itself an approximation; near stall its results are less reliable.
- The model predicts CL and CD only; CM is in the dataset but not used yet.

## Next steps
- Add Reynolds number as an input and generate data across the range the benchtop tunnel actually runs at.
- Compare predictions against measurements from the physical tunnel.
