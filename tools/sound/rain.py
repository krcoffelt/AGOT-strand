"""Makes rain.ogg, steady rain on sand, mud and thatch: python3 tools/sound/rain.py (needs numpy, scipy, soundfile). The weather sets how loud it is."""
import os
import numpy as np, soundfile as sf
from synth import SR, band, finish, hit, loop, noise, place, rng, wander

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'Strand', 'Art', 'Sound', 'rain.ogg')


def rain(r, length=24):
    """A soft wash from thousands of far drops, with near ones that can be told apart: ticks on hard ground, duller pats on mud and cloth."""
    n = length + 3; out = 0.30 * band(noise(r, n), 900, 9000, 1) * wander(r, n, 0.8, 0.75, 1) + 0.16 * band(noise(r, n), 180, 900, 1) * wander(r, n, 0.5, 0.7, 1)
    ticks = [band(noise(r, 0.02), r.uniform(1800, 4200), 12000) * hit(0.02, 0.0004, r.uniform(0.006, 0.016)) for _ in range(24)]
    pats = [band(noise(r, 0.05), r.uniform(220, 500), r.uniform(1100, 2200)) * hit(0.05, 0.001, r.uniform(0.02, 0.045)) for _ in range(24)]
    for kind, rate, gain in ((ticks, 230, 0.5), (pats, 90, 0.75)):
        for at in r.uniform(0, n, int(n * rate)): place(out, kind[r.integers(24)], at, gain * r.pareto(2.6) * 0.6 if r.random() < 0.9 else gain)
    limit = 5 * np.sqrt(np.mean(out ** 2))
    return finish(loop(limit * np.tanh(out / limit), 3), 0.6, fade=0)


if __name__ == '__main__':
    x = rain(rng(20261225)).astype('float32')
    with sf.SoundFile(OUT, 'w', SR, 1, format='OGG', subtype='VORBIS') as f:      # in pieces, as build.py does
        for i in range(0, len(x), SR): f.write(x[i:i + SR])
    print(os.path.getsize(OUT) // 1024, 'KB')
