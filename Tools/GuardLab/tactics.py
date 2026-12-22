"""Train the Guard Lab search policy. Each episode begins at contact loss.

Synthetic 1.5 s decisions model risk and diminishing search value. No geometry,
actual characters or damage simulation. Compare held-out runs under the same
external events. Scores measure only the assumptions in this simulator.
"""
import argparse
from collections import Counter
import json
from pathlib import Path

import numpy as np
from train import forward

ACTIONS = ('investigate', 'post', 'reposition', 'retreat', 'coordinate', 'disengage')
PROBE = [.2, .7, .6, .4, 1, 0, 1, 0, .8, .5, .4, .3]


def legal(x, shelter):
    age, pressure, _, _, hit, covered, ally = x[:7]
    return np.array([True, shelter or covered, not covered,
                     shelter and (pressure > .15 or hit), ally,
                     age >= .45 and pressure < .25], bool)


class Trainer:
    """Double DQN with masked exploration, greedy selection and bootstrap."""
    def __init__(self, rng):
        self.rng = rng
        self.net = []
        for n, m in [(12, 32), (32, 32), (32, 6)]:
            self.net.extend([rng.normal(0, (2/n)**.5, (n, m)).astype('f'), np.zeros(m, 'f')])
        self.target = [w.copy() for w in self.net]
        self.first = [np.zeros_like(w) for w in self.net]
        self.second = [np.zeros_like(w) for w in self.net]
        self.replay = np.empty((8192, 33), 'f')
        self.count = self.updates = 0

    def observe(self, x, a, reward, end, y, mask):
        self.replay[self.count % len(self.replay)] = (*x, a, reward, end, *y, *mask)
        self.count += 1
        if self.count < 384 or self.count % 2:
            return
        batch = self.replay[self.rng.integers(min(self.count, len(self.replay)), size=64)]
        states, nxt = batch[:, :12], batch[:, 15:27]
        rows = np.arange(len(batch))
        greedy = np.where(batch[:, 27:], forward(self.net, nxt)[2], -np.inf).argmax(1)
        future = forward(self.target, nxt)[2][rows, greedy]
        target = batch[:, 13] + .78 * (1 - batch[:, 14]) * future
        h1, h2, scores = forward(self.net, states)
        g = np.zeros_like(scores)
        choices = rows, batch[:, 12].astype(int)
        g[choices] = np.clip(scores[choices] - target, -1, 1) / len(batch)
        g2 = (g @ self.net[4].T) * (h2 > 0)
        g1 = (g2 @ self.net[2].T) * (h1 > 0)
        grads = states.T @ g1, g1.sum(0), h1.T @ g2, g2.sum(0), h2.T @ g, g.sum(0)
        self.updates += 1
        rate = .001 * (1 - .999**self.updates)**.5 / (1 - .9**self.updates)
        for w, m, v, grad in zip(self.net, self.first, self.second, grads):
            m *= .9
            m += .1 * grad
            v *= .999
            v += .001 * grad**2
            w -= rate * m / (np.sqrt(v) + 1e-8)
        if self.updates % 160 == 0:
            self.target = [w.copy() for w in self.net]


def scripted(x, mask, roll):
    # Approximate the live weighted post decision and subsequent search.
    age, pressure, _, nerve, hit, covered, *_ = x
    chance = .22 + .46*(1-nerve) + .17*pressure + .18*hit + .08*covered
    if age < .25 and mask[1] and roll < min(.86, chance):
        return 1
    return 5 if age >= .75 and mask[5] else 0


def episode(seed, agent=None, epsilon=None):
    rng = np.random.default_rng(seed)
    age = rng.uniform(.08, .19)
    pressure = rng.uniform(0, .75)
    hit_time = rng.uniform(.2, 4) if rng.random() < .42 else 0
    stress = rng.uniform(.05, .75) if hit_time else rng.uniform(0, .48)
    courage = rng.choice([.34, .54, .74, .88])
    covered = rng.random() < .23
    ally = rng.random() < .55
    partner = rng.random() < .25
    sight = rng.uniform(.06, .76)
    recent = min(1, pressure+rng.uniform(0, .48))
    distance = rng.uniform(.1, 1)
    checks = 0
    stats = Counter()

    def state():
        return np.array([age, pressure, stress, courage*(1-.72*stress), hit_time > 0,
                         covered, ally, partner, sight, recent, distance, checks], 'f')

    events = rng.random((7, 6))
    for i, (roll, _, bullet, glimpse, noise, available) in enumerate(events[:-1]):
        x = state()
        mask = legal(x, available < .78)
        if agent is None:
            a = scripted(x, mask, roll)
        elif epsilon is not None and agent.rng.random() < epsilon:
            a = int(agent.rng.choice(np.flatnonzero(mask)))
        else:
            a = int(np.where(mask, forward(agent.net, x)[2], -np.inf).argmax())
        assert mask[a]
        stats[ACTIONS[a]] += 1
        # Fresh contact is worth resolving. As evidence decays, an empty
        # sweep costs time and leaving the assignment becomes less useful.
        danger = .12 + .55*pressure + .22*recent + .12*(hit_time > 0)
        fresh = (1-age)*(.6 + .4*sight)
        nerve = x[3]
        exposure = [.8, .18, .47, .08, .34, .12][a]
        risk = danger*exposure
        got_hit = bullet < risk*.45
        odds = [.55-.32*distance, .27, .3+.2*distance, .04, .51, 0][a]
        found = glimpse < odds*fresh
        value = [
            .85*nerve + .65*(1-distance) - .56*partner - .5*checks,
            .29 + .35*(1-nerve) + .46*partner + .23*covered - .38*checks,
            .72*distance + .39*nerve - .32*pressure - .45*checks,
            .9*danger + .52*stress - .44*covered - .36,
            .84 - .55*partner + .16*nerve - .24*pressure,
            0
        ][a]
        reward = fresh*value + 1.2*found - risk*(1.18-.64*nerve) - .72*got_hit - .13 - .28*age
        if a == 5:
            reward = .5*age + .13*checks - fresh - .25*recent
        stats.update(reward=float(reward), exposure=float(risk), hits=int(got_hit),
                     contacts=int(found), decisions=1)
        covered = a in (1, 3)
        if a == 4:
            ally, partner = False, True
        if a == 0:
            distance = max(.05, distance-.18)
        if a == 3:
            distance = min(1, distance+.15)
        age = min(1, age+.15)
        checks = min(1, checks+.5)
        sight *= .47
        hit_time = 4 if got_hit else max(0, hit_time-1.5)
        recent = max(pressure, recent-.375)
        pressure = min(1, .18*pressure + .64*got_hit + .42*(noise < .14))
        stress = min(1, .8*stress+.22*pressure)
        end = a == 5 or found or i == 5
        if epsilon is not None:
            y = state()
            agent.observe(x, a, reward, end, y, legal(y, events[i+1, -1] < .78))
        if end:
            break
    return stats


def evaluate(model, seeds):
    counts = Counter()
    for seed in seeds:
        counts.update(episode(seed, model))
    return dict(actions={k: counts[k] for k in ACTIONS},
                per_episode={k: counts[k]/len(seeds) for k in
                             ('reward', 'decisions', 'contacts', 'hits', 'exposure')})


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--episodes', type=int, default=6000)
    parser.add_argument('--seed', type=int, default=1104)
    args = parser.parse_args()
    agent = Trainer(np.random.default_rng(args.seed))
    for i in range(args.episodes):
        episode(args.seed+i, agent, max(.06, .95-1.16*i/args.episodes))
    held = range(args.seed+args.episodes+10000, args.seed+args.episodes+11024)
    report = dict(format='NS11D1', seed=args.seed, episodes=args.episodes, updates=agent.updates,
                  held_out_start=held.start, held_out_count=len(held),
                  scripted=evaluate(None, held), learned=evaluate(agent, held),
                  parity=dict(input=PROBE, scores=forward(agent.net, np.array(PROBE, 'f'))[2].tolist()))
    weights = np.concatenate([p.ravel() for p in agent.net])
    if not agent.updates or not np.isfinite(weights).all() or np.max(np.abs(weights)) > 100:
        raise ValueError('Invalid weights or insufficient training')
    args.out.mkdir(parents=True, exist_ok=True)
    text = 'NS11D1\n' + ' '.join(format(float(v), '.9g') for v in weights) + '\n'
    (args.out/'policy.txt').write_text(text, encoding='ascii')
    data = json.dumps(report, indent=2, allow_nan=False)
    (args.out/'report.json').write_text(data+'\n', encoding='ascii')
    print(data)
