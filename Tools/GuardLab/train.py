"""NS-11B offline DQN experiment. Evaluation is in the synthetic world only."""
import argparse
from collections import Counter
import json
from pathlib import Path

import numpy as np
from encounters import Environment, baseline


INPUTS = 11


def network(rng):
    layers = []
    for n, m in [(INPUTS, 16), (16, 16), (16, 2)]:
        layers.extend([(rng.normal(size=(n, m)) * (2/n)**.5).astype(np.float32),
                       np.zeros(m, np.float32)])
    return layers


def forward(weights, states):
    a, b, c, d, e, f = weights
    h1 = np.maximum(0, states @ a + b)
    h2 = np.maximum(0, h1 @ c + d)
    return h1, h2, h2 @ e + f


class DQN:
    def __init__(self, rng):
        self.rng = rng
        self.params = network(rng)
        self.target = [w.copy() for w in self.params]
        self.first = [np.zeros_like(w) for w in self.params]
        self.second = [np.zeros_like(w) for w in self.params]
        self.buffer = np.empty((8192, 2*INPUTS+3), np.float32)
        self.steps = self.updates = 0

    def observe(self, state, action, reward, after, done):
        row = self.buffer[self.steps % len(self.buffer)]
        row[:INPUTS], row[INPUTS:INPUTS+3], row[INPUTS+3:] = state, (action, reward, done), after
        self.steps += 1
        if self.steps < 256 or self.steps % 2:
            return
        batch = self.buffer[self.rng.integers(min(self.steps, len(self.buffer)), size=64)]
        states, next_states = batch[:, :INPUTS], batch[:, INPUTS+3:]
        rows = np.arange(len(batch))
        choices = rows, batch[:, INPUTS].astype(int)
        # Double DQN uses the online model to pick and frozen model to score.
        greedy = forward(self.params, next_states)[2].argmax(axis=1)
        future = forward(self.target, next_states)[2][rows, greedy]
        targets = batch[:, INPUTS+1] + .93 * (1 - batch[:, INPUTS+2]) * future

        h1, h2, scores = forward(self.params, states)
        # Huber loss on the selected actions, backpropagated through both ReLUs.
        g = np.zeros_like(scores)
        g[choices] = np.clip(scores[choices] - targets, -1, 1) / len(batch)
        g2 = (g @ self.params[4].T) * (h2 > 0)
        g1 = (g2 @ self.params[2].T) * (h1 > 0)
        grads = (states.T @ g1, g1.sum(0), h1.T @ g2, g2.sum(0), h2.T @ g, g.sum(0))
        self.updates += 1
        rate = .001 * (1 - .999**self.updates)**.5 / (1 - .9**self.updates)
        for w, m, v, grad in zip(self.params, self.first, self.second, grads):
            m *= .9
            m += .1 * grad
            v *= .999
            v += .001 * grad**2
            w -= rate * m / (np.sqrt(v) + 1e-8)
        if self.updates % 160 == 0:
            self.target = [w.copy() for w in self.params]


def episode(seed, model=None, epsilon=None):
    env = Environment(seed)
    rng = np.random.default_rng([seed, 1])
    state = np.array(env.reset(), np.float32)
    totals = Counter()
    while True:
        if model is None:
            action = int(baseline(state, rng))
        elif epsilon is not None and rng.random() < epsilon:
            action = int(rng.integers(2))
        else:
            action = int(forward(model.params, state)[2].argmax())
        after, reward, done, info = env.step(action)
        after = np.array(after, np.float32)
        if epsilon is not None:
            model.observe(state, action, reward, after, done)
        else:
            totals.update(info)
            totals["return_total"] += float(reward)
            totals["decisions"] += 1
            totals["switch_requests"] += action
        if done:
            return totals
        state = after


def evaluate(model, seeds):
    scripted, learned, paired = Counter(), Counter(), []
    for seed in seeds:
        ref = episode(seed)
        test = episode(seed, model)
        scripted.update(ref)
        learned.update(test)
        paired.append(test["return_total"] - ref["return_total"])
    def means(totals):
        return {key: float(value / len(seeds)) for key, value in totals.items()}
    return {"scripted": means(scripted), "learned": means(learned),
            "paired_return_delta": float(np.mean(paired)),
            "paired_wins": sum(x > 0 for x in paired),
            "paired_losses": sum(x < 0 for x in paired)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--seed", type=int, default=1102)
    parser.add_argument("--episodes", type=int, default=900)
    parser.add_argument("--eval-episodes", type=int, default=256)
    args = parser.parse_args()
    if args.seed < 0 or min(args.episodes, args.eval_episodes) < 1:
        parser.error("Require nonnegative seed and positive episode counts")
    model = DQN(np.random.default_rng(args.seed))
    for i in range(args.episodes):
        epsilon = max(.04, 1 - i / (.75 * args.episodes))
        episode(args.seed + i, model, epsilon)
    if not model.updates:
        parser.error("Too few transitions to train. Increase --episodes.")
    start = args.seed + args.episodes
    results = evaluate(model, range(start, start + args.eval_episodes))
    probe = np.array([1, 0, .5, .25, .625, .75, 0, .375, .3, .8, .25], np.float32)
    report = dict(scope="Synthetic encounters, mean per-episode totals. No human ratings.",
                  seed=args.seed, episodes=args.episodes, steps=model.steps, updates=model.updates,
                  evaluation_seed=start, evaluation_episodes=args.eval_episodes,
                  parity={"obs": probe.tolist(), "scores": forward(model.params, probe)[2].tolist()},
                  **results)
    weights = np.concatenate([w.ravel() for w in model.params])
    if not np.isfinite(weights).all():
        raise ArithmeticError("Non-finite policy")
    data = json.dumps(report, allow_nan=False, indent=2)
    args.out.mkdir(parents=True, exist_ok=True)
    text = "NS11B2\n" + " ".join(format(float(x), ".9g") for x in weights) + "\n"
    (args.out / "policy.txt").write_text(text, encoding="ascii")
    (args.out / "report.json").write_text(data + "\n", encoding="ascii")
    print(data)


if __name__ == "__main__":
    main()
