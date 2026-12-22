"""Synthetic, one-second cover decisions. No UE geometry, hit model or live players.

A seed fixes the opponent's whole timeline for paired policy comparisons.
Only previously seen range, pressure and personal memory reach the policy.
The reward is a design hypothesis, not a human believability score.
"""
import numpy as np

SCENARIOS = ("loading", "mezzanine", "coworker", "crossfire")
STEPS = 24


def baseline(obs, rng):
    """Approximate NS-11 after a burst or cover pause, without navigation."""
    covered, _, pressure, stress, nerve, recent, _, _ = obs[:8]
    if covered:
        # Once memory expires a live guard can search or return to patrol.
        # Approximate this exit rather than trapping the proxy in cover forever.
        if recent <= 0:
            return int(pressure < .42 and (stress < .56 or rng.random() < .30))
        return int(stress < .56 and pressure < .42)
    return int(rng.random() < .84 - .71 * nerve)


class Environment:
    def __init__(self, seed):
        rng = np.random.default_rng(seed)
        self.scenario = str(rng.choice(SCENARIOS))
        self.calm = float(rng.choice([.34, .88, .74, .54]))
        self.starts_hidden = bool(rng.integers(2))
        t = np.arange(STEPS + 1)
        # Intermittent opportunities to see an operator from a firing lane.
        period = rng.integers(5, 10)
        phase = (t + rng.integers(period)) % period
        lane = phase < rng.integers(2, period)
        self.loss_at = -10
        if self.scenario == "mezzanine":
            lane = phase < 2
        elif self.scenario == "coworker":
            self.loss_at = int(rng.integers(3, 15))
        elif self.scenario == "crossfire":
            lane |= (t + rng.integers(5)) % 6 < 2
        initial = rng.uniform(.45, .95) if self.scenario == "mezzanine" else rng.uniform(.2, .65)
        ranges = np.clip(initial + rng.normal(0, .06, len(t)).cumsum(), .08, 1.)
        # A volley can continue through a break in sight. Noise is perceptible
        # behind shelter, but proximity and stress depend on exposure.
        shooting = lane & (rng.random(len(t)) < (.9 if self.scenario == "crossfire" else .6))
        risk = np.convolve(shooting, [1., .56, .28], mode="full")[:len(t)]
        risk = np.clip(risk * rng.uniform(.48, .96, len(t)), 0, 1)
        self.events = list(zip(lane.tolist(), ranges.tolist(), risk.tolist()))

    def reset(self):
        self.t = self.hidden_steps = 0
        self.covered = self.starts_hidden
        self.previous_switch = False
        self.stress = self.pressure = 0.
        self.sight_history = self.pressure_history = self.glimpse = 0.
        self.visible = False
        # Episode begins shortly after first contact.
        self.age = 1
        self.distance = self.events[0][1]
        return self._observe()

    def _observe(self):
        in_lane, distance, risk = self.events[self.t]
        before = self.visible
        self.visible = in_lane and not self.covered
        # One simulated second per decision. Entry approximates the brief
        # glimpse before recognition. No hidden lane events enter the history.
        self.glimpse = 1. if self.visible and not before else max(0., self.glimpse-.25)
        self.sight_history += (float(self.visible)-self.sight_history)*(1-np.exp(-.5))
        if self.visible:
            self.distance, self.age = distance, 0
        self.pressure = max(self.pressure - .46, risk * (.46 if self.covered else 1.))
        self.pressure_history = max(self.pressure, self.pressure_history-.25)
        if self.t == self.loss_at:
            self.stress += 1. - .42 * self.calm
        if self.pressure > .25:
            self.stress += (self.pressure - .25) * (1.1 - .55 * self.calm)
        elif self.pressure < .1:
            self.stress -= .095 + .08 * self.calm
        self.stress = min(1., max(0., self.stress))
        self.nerve = self.calm * (1. - .72 * self.stress)
        return np.array([self.covered, self.visible, self.pressure, self.stress,
                         self.nerve, max(0., 1. - self.age / 5),
                         0 <= self.t - self.loss_at < 4, self.distance, self.sight_history,
                         self.pressure_history, self.glimpse], dtype=np.float32)

    def step(self, action):
        if self.t >= STEPS or action not in (0, 1):
            raise ValueError("Expected an active episode and a binary action")
        reverse = bool(action and self.previous_switch)
        self.previous_switch = bool(action)
        previously_visible = self.visible
        self.covered ^= bool(action)
        self.hidden_steps = self.hidden_steps + 1 if self.covered else 0
        self.t += 1
        self.age += 1
        obs = self._observe()
        exposed = not self.covered
        danger = self.events[self.t][2] * exposed
        prolonged = self.hidden_steps > 3
        # Continuing to watch a lane has value, especially for confident
        # guards. Repeated changes waste time. Hiding forever loses awareness.
        reward = (.24 * exposed + (.34 + .28 * self.nerve) * self.visible
                  - danger * (1.55 - .68 * self.nerve + .35 * self.stress)
                  - .09 * action - .22 * reverse - .44 * prolonged)
        info = dict(switches=float(action), reversals=float(reverse), exposed=float(exposed),
                    visible=float(self.visible), danger_exposure=float(danger > .5),
                    prolonged_hiding=float(prolonged),
                    reacquisitions=float(self.visible and not previously_visible))
        return obs, float(reward), self.t == STEPS, info


if __name__ == "__main__":
    for seed in range(64):
        left, right = Environment(seed), Environment(seed)
        assert left.events == right.events
        first = left.reset()
        assert np.array_equal(first, right.reset())
        for tick in range(STEPS):
            seen = left.distance
            obs, _, done, _ = left.step(int(not left.covered))
            right.step(int(right.covered))
            assert not obs[1] and obs[7] == np.float32(seen)
            assert np.all((obs >= 0) & (obs <= 1)) and done == (tick == STEPS - 1)
        assert np.array_equal(first, left.reset())
    print("Paired timelines, stale range, observation bounds and reset passed.")
