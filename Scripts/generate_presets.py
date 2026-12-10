import argparse
import collections
import gzip
import json
import math
import pathlib
import random
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MOTHERS = ROOT / "Presets" / "Mothers"
BANK = ROOT / "Presets" / "Factory" / "factory_bank.json.gz"
LAB = ROOT / "build" / "release" / "Release" / "PresetLab.exe"

FORMAT = 1
SEED = 2026
CATEGORIES = ["Bass", "Lead", "Pad", "Pluck", "Keys", "Arp", "FX", "Atmosphere", "Drum"]
PRESETS_PER_MOTHER = 25
HIGHEST_ROUND = 14
SCALE_STEP = 0.2

RENDER_VOLUME = -24.0
LOWEST_VOLUME = -60.0
HIGHEST_VOLUME = 6.0
TARGET_LOUDNESS = -18.0
LOUDNESS_TOLERANCE = 1.5
DRUM_PEAK = -6.0
DRUM_TOLERANCE = 1.0
HIGHEST_PEAK = -0.3
LOWEST_PEAK = -24.0
PEAK_MARGIN = 0.1
HIGHEST_DC = 0.01
SILENCE = -60.0
SLOW_STARTERS = {("FX", "Riser")}
SLOW_CATEGORIES = {"Atmosphere"}

DISTANCE = 0.12
SUBCATEGORY_DISTANCE = {"Sub": 0.07, "Kick": 0.08, "Snare": 0.08, "Hat": 0.07, "Tom": 0.07, "Percussion": 0.08,
                        "Organ": 0.09}

CATEGORY_PLANS = {"Bass": (2.0, [24]), "Lead": (2.0, [48]), "Pad": (2.0, [48]), "Pluck": (2.0, [48]),
                  "Keys": (2.0, [48]), "Arp": (2.0, [48, 52, 55]), "Atmosphere": (3.0, [48])}
SUBCATEGORY_PLANS = {"Riser": (4.0, [48]), "Downlifter": (2.0, [60]), "Impact": (2.0, [36]), "Sweep": (3.0, [48]),
                     "Kick": (0.3, [36]), "Snare": (0.2, [48]), "Hat": (0.1, [72]), "Tom": (0.3, [43]),
                     "Percussion": (0.2, [60])}

TABLE_FAMILIES = [[0, 1, 2, 3], [4, 5, 6, 7, 29, 30], [8, 9, 23], [10, 11, 12, 25], [13, 14, 15, 22], [16, 17, 18],
                  [19, 20], [21, 24, 25], [26, 27, 28]]
FILTER_PARTNERS = {0: 1, 1: 0, 2: 3, 3: 2, 6: 7, 7: 6}
MACRO_FIRST_SLOT = 13
MODULATION_SLOTS = 16
LFO_SOURCES = {4: 1, 5: 2, 6: 3, 7: 4}
SMOOTH_SHAPES = [0, 1, 6]
DELAY_DIVISIONS = [15, 18, 19]

ADJECTIVES = {
    "Bass": "Deep Dark Heavy Solid Rubber Molten Iron Sunken Gritty Hollow Thick Rolling Low Buried Dense Magma "
            "Concrete Velvet Crushed Tidal Obsidian Rusty Muddy Granite Warped Pulsing Brutal Smoky Murky Titan "
            "Seismic Charred Sludge Basalt Primal",
    "Lead": "Bright Sharp Neon Solar Electric Silver Soaring Screaming Laser Golden Vivid Radiant Piercing Blazing "
            "Chrome Cosmic Wild Shining Frantic Liquid Plasma Scarlet Rapid Searing Stellar Crimson Fierce Lunar "
            "Polar Amber Zenith Ultra Prism Astral Keen",
    "Pad": "Warm Soft Endless Distant Frozen Misty Gentle Floating Silken Amber Quiet Hazy Dreaming Open Pale "
           "Northern Slow Glowing Calm Velour Twilight Autumn Winter Coastal Silent Faded Tender Boreal Airy "
           "Celestial Drifting Lucid Hushed Serene Mellow",
    "Pluck": "Tiny Crisp Glassy Quick Bouncing Sparkling Dry Pointed Clear Snappy Wooden Crystal Brittle Light "
             "Ringing Plucked Dew Copper Ivory Nimble Frosted Pixel Marble Lively Dotted Clean Porcelain Brisk "
             "Fine Springy",
    "Keys": "Vintage Smooth Mellow Dusty Classic Rounded Honey Lounge Midnight Velvet Painted Sunday Evening "
            "Cherry Maple Satin Rustic Parlour Studio Gilded Cosy Faded Rainy Linen Walnut Pastel Gentle Lazy "
            "Nostalgic Quilted",
    "Arp": "Spinning Running Cyclic Pulsing Orbital Stepping Racing Weaving Turning Skipping Hypnotic Mirrored "
           "Clockwork Looping Cascading Dancing Winding Rising Flickering Chasing Circular Motor Binary Kinetic "
           "Quantum Rolling Strobing Braided Gliding Ticking",
    "FX": "Falling Rising Sudden Colliding Warping Vanishing Surging Torn Rushing Splitting Howling Crashing "
          "Inverted Spiral Charged Shattered Escaping Rupturing Whipping Looming",
    "Atmosphere": "Ancient Hidden Vast Lonely Submerged Windswept Abandoned Shadowed Ethereal Forgotten Glacial "
                  "Subterranean Spectral Restless Nocturnal Barren Sacred Rainswept Orbiting Veiled",
    "Drum": "Tight Punchy Booming Snapping Raw Dusty Hard Soft Round Cracking Short Fat Lean Steel Paper Rubber "
            "Block Knocking Clipped Splashy",
}
NOUNS = {
    "Bass": "Engine Floor Beast Anchor Cavern Piston Current Pillar Mantle Serpent Foundry Quake Trench Boulder "
            "Furnace Rumble Reactor Mass Keel Abyss Girder Thunder Core Bunker Hammer Undertow Crater Mammoth "
            "Turbine Bedrock",
    "Lead": "Blade Comet Arrow Signal Flare Falcon Beacon Spear Rocket Siren Voltage Ray Meteor Talon Spark "
            "Antenna Sabre Phoenix Dart Horizon Needle Nova Lance Fury Ribbon Wire Pulsar Banner Sting Vector",
    "Pad": "Horizon Meadow Cloud Tide Aurora Harbor Valley Veil Lagoon Canopy Glacier Dawn Dusk Mirage Fields "
           "Shore Halo Breeze Cathedral Lake Snowfall Ember Plateau Drift Garden Summit Estuary Bloom Moon Reverie",
    "Pluck": "Drop Pebble Petal Chime Bead Needle Seed Ripple Spark Thimble Cricket Marble Pin Icicle Button "
             "Sprig Coin Feather Shard Berry Quill Dewdrop Tack Flint Charm Acorn Prism Bubble Splinter Glint",
    "Keys": "Parlour Piano Lantern Teacup Library Fireside Balcony Gramophone Armchair Window Letter Postcard "
            "Attic Cafe Rosewood Ballroom Sonata Hearth Porch Verse Salon Chapel Diary Waltz Cabinet Veranda "
            "Alcove Study Almanac Interlude",
    "Arp": "Wheel Gear Lattice Carousel Helix Pattern Relay Circuit Pendulum Sequence Spiral Mosaic Conveyor "
           "Metronome Satellite Ladder Matrix Rotor Kaleidoscope Loom Switch Staircase Orbit Cog Network Tracer "
           "Rail Dial Spindle Ratchet",
    "FX": "Portal Rift Impact Vortex Launch Descent Eruption Tremor Wake Breach Cyclone Detonation Plunge Ascent "
          "Shockwave Meltdown Warning Passage Whirl Flash",
    "Atmosphere": "Ruins Expanse Cavern Forest Station Monolith Wasteland Sanctuary Fog Tundra Reef Nebula Vault "
                  "Marsh Observatory Canyon Wreck Threshold Hollow Chasm",
    "Drum": "Thud Crack Tick Knock Slap Boom Snap Clap Stomp Click Pop Hit Strike Beat Punch Rim Skin Shell "
            "Stick Bell",
}


class Parameter:
    def __init__(self, line):
        name, discrete, minimum, maximum, default = line.split()
        self.name = name
        self.discrete = discrete == "1"
        self.minimum = float(minimum)
        self.maximum = float(maximum)
        self.default = float(default)

    def constrain(self, value):
        value = min(max(value, self.minimum), self.maximum)
        return int(round(value)) if self.discrete else round(value, 4)


class Preset:
    def __init__(self, parameters, values):
        self.parameters = parameters
        self.values = dict(values)

    def get(self, name):
        return self.values.get(name, self.parameters[name].default)

    def set(self, name, value):
        self.values[name] = self.parameters[name].constrain(value)

    def shift(self, rng, name, amount):
        self.set(name, self.get(name) + rng.uniform(-amount, amount))

    def scale(self, rng, name, low, high):
        self.set(name, self.get(name) * rng.uniform(low, high))

    def octaves(self, rng, name, amount):
        self.set(name, self.get(name) * 2.0 ** rng.uniform(-amount, amount))

    def changed(self):
        stored = {name: self.parameters[name].constrain(value) for name, value in self.values.items()}
        return {name: stored[name] for name in self.parameters
                if name in stored and stored[name] != self.parameters[name].constrain(self.parameters[name].default)}


def used_sources(preset):
    return {int(preset.get(f"mod{slot}.src")) for slot in range(1, MODULATION_SLOTS + 1)}


def vary_oscillator(rng, preset, name, scale, drum):
    if not preset.get(f"{name}.on"):
        return
    preset.shift(rng, f"{name}.wtPos", 0.18 * scale)
    preset.scale(rng, f"{name}.level", 0.85, 1.1)
    table = int(preset.get(f"{name}.table"))
    families = [family for family in TABLE_FAMILIES if table in family]
    if families and rng.random() < 0.25 * scale:
        preset.set(f"{name}.table", rng.choice(families[0]))
    if preset.get(f"{name}.warp"):
        preset.shift(rng, f"{name}.warpAmt", 0.12 * scale)
    if preset.get(f"{name}.unison") > 1:
        preset.shift(rng, f"{name}.detune", 0.08 * scale)
        if rng.random() < 0.3:
            preset.set(f"{name}.unison", preset.get(f"{name}.unison") + rng.choice([-2, -1, 1, 2]))
        preset.shift(rng, f"{name}.spread", 0.2)
    if rng.random() < 0.4:
        preset.shift(rng, f"{name}.fine", 5.0)
    if not drum and name == "oscB" and rng.random() < 0.08 * scale:
        preset.set(f"{name}.octave", preset.get(f"{name}.octave") + rng.choice([-1, 1]))


def vary_filter(rng, preset, name, scale):
    if not preset.get(f"{name}.on"):
        return
    preset.octaves(rng, f"{name}.cutoff", 1.0 * scale)
    preset.set(f"{name}.reso", preset.get(f"{name}.reso") + rng.uniform(-0.12, 0.15) * scale)
    kind = int(preset.get(f"{name}.type"))
    if kind in FILTER_PARTNERS and rng.random() < 0.2:
        preset.set(f"{name}.type", FILTER_PARTNERS[kind])
    if rng.random() < 0.3:
        preset.set(f"{name}.drive", preset.get(f"{name}.drive") + rng.uniform(0.0, 0.25))


def vary_envelopes(rng, preset, scale):
    for stage in ("a", "d", "r"):
        preset.octaves(rng, f"env1.{stage}", 0.7 * scale)
    if preset.get("env1.s") > 0.0:
        preset.shift(rng, "env1.s", 0.12 * scale)
    preset.shift(rng, "env1.curve", 0.3)
    sources = used_sources(preset)
    if 2 in sources:
        preset.octaves(rng, "env2.d", 0.9 * scale)
    if 3 in sources:
        preset.octaves(rng, "env3.a", 0.4 * scale)


def vary_modulators(rng, preset, scale):
    for source, number in LFO_SOURCES.items():
        if source not in used_sources(preset):
            continue
        name = f"lfo{number}"
        if preset.get(f"{name}.sync"):
            if rng.random() < 0.5:
                preset.set(f"{name}.div", preset.get(f"{name}.div") + rng.choice([-3, 3]))
        else:
            preset.octaves(rng, f"{name}.rate", 0.6 * scale)
        if int(preset.get(f"{name}.shape")) in SMOOTH_SHAPES and rng.random() < 0.15:
            preset.set(f"{name}.shape", rng.choice(SMOOTH_SHAPES))
    for slot in range(1, MACRO_FIRST_SLOT):
        if preset.get(f"mod{slot}.src"):
            preset.scale(rng, f"mod{slot}.amt", 0.6, 1.35)


def vary_effects(rng, preset, category, scale):
    if category in ("Lead", "Pad", "Pluck", "Keys", "Arp", "FX", "Atmosphere"):
        if not preset.get("chorus.on") and rng.random() < 0.15 * scale:
            preset.set("chorus.on", 1)
            preset.set("chorus.mix", rng.uniform(0.15, 0.45))
        if not preset.get("delay.on") and rng.random() < 0.12 * scale:
            preset.set("delay.on", 1)
            preset.set("delay.mix", rng.uniform(0.08, 0.25))
            preset.set("delay.pingpong", 1)
        if not preset.get("reverb.on") and rng.random() < 0.15 * scale:
            preset.set("reverb.on", 1)
            preset.set("reverb.mix", rng.uniform(0.1, 0.3))
    if preset.get("dist.on"):
        preset.shift(rng, "dist.drive", 0.2 * scale)
        preset.shift(rng, "dist.tone", 0.25)
    if preset.get("chorus.on"):
        preset.scale(rng, "chorus.mix", 0.6, 1.5)
        preset.octaves(rng, "chorus.rate", 0.5)
    if preset.get("delay.on"):
        preset.scale(rng, "delay.mix", 0.6, 1.5)
        preset.shift(rng, "delay.feedback", 0.1)
        if rng.random() < 0.25:
            preset.set("delay.div", rng.choice(DELAY_DIVISIONS))
    if preset.get("reverb.on"):
        preset.scale(rng, "reverb.mix", 0.6, 1.5)
        preset.shift(rng, "reverb.size", 0.18)
        preset.shift(rng, "reverb.damping", 0.2)


def vary_arpeggiator(rng, preset):
    if not preset.get("arp.on"):
        return
    if preset.get("arp.mode") != 5 and rng.random() < 0.35:
        preset.set("arp.mode", rng.randrange(5))
    preset.scale(rng, "arp.gate", 0.7, 1.3)
    if rng.random() < 0.3:
        preset.set("arp.octaves", preset.get("arp.octaves") + rng.choice([-1, 1]))
    if rng.random() < 0.2:
        preset.set("arp.swing", rng.uniform(0.5, 0.62))
    for step in range(1, int(preset.get("arp.length")) + 1):
        if rng.random() < 0.12:
            preset.set(f"arp.step{step}.vel", rng.randrange(50, 128))


def vary(rng, preset, category, scale):
    drum = category == "Drum"
    vary_oscillator(rng, preset, "oscA", scale, drum)
    vary_oscillator(rng, preset, "oscB", scale, drum)
    if preset.get("sub.on"):
        preset.scale(rng, "sub.level", 0.7, 1.2)
    if preset.get("noise.on"):
        preset.scale(rng, "noise.level", 0.6, 1.4)
        preset.shift(rng, "noise.tone", 0.25)
    vary_filter(rng, preset, "flt1", scale)
    vary_filter(rng, preset, "flt2", scale)
    vary_envelopes(rng, preset, scale)
    vary_modulators(rng, preset, scale)
    vary_effects(rng, preset, category, scale)
    vary_arpeggiator(rng, preset)


def plan(mother):
    return SUBCATEGORY_PLANS.get(mother["subcategory"], CATEGORY_PLANS.get(mother["category"]))


def candidate_line(mother, preset):
    hold, notes = plan(mother)
    values = " ".join(f"{name}={value}" for name, value in preset.changed().items())
    return f"{hold} {','.join(map(str, notes))} {values}"


def run_lab(lab, lines):
    result = subprocess.run([str(lab)], input="\n".join(lines) + "\n", capture_output=True, text=True, check=True)
    return [list(map(float, line.split())) for line in result.stdout.splitlines()]


def chosen_volume(category, peak, loudness):
    if category == "Drum":
        ideal = DRUM_PEAK - peak + RENDER_VOLUME
        volume = min(max(ideal, LOWEST_VOLUME), HIGHEST_VOLUME)
        return volume if abs(volume - ideal) <= DRUM_TOLERANCE else None
    ideal = TARGET_LOUDNESS - loudness + RENDER_VOLUME
    ceiling = HIGHEST_PEAK - PEAK_MARGIN - peak + RENDER_VOLUME
    volume = min(max(min(ideal, ceiling), LOWEST_VOLUME), HIGHEST_VOLUME)
    return volume if abs(volume - ideal) <= LOUDNESS_TOLERANCE - PEAK_MARGIN else None


def judge(mother, measures):
    finite, peak, loudness, dc, attack, lead, tail, width = measures[:8]
    category, subcategory = mother["category"], mother["subcategory"]
    if not finite:
        return "not finite", None
    volume = chosen_volume(category, peak, loudness)
    if volume is None:
        return "loudness", None
    gain = volume - RENDER_VOLUME
    if not LOWEST_PEAK <= peak + gain <= HIGHEST_PEAK:
        return "peak", None
    if dc * 10.0 ** (gain / 20.0) > HIGHEST_DC:
        return "dc", None
    slow = (category, subcategory) in SLOW_STARTERS or category in SLOW_CATEGORIES
    if not slow and lead + gain < SILENCE:
        return "silent start", None
    if tail + gain > SILENCE:
        return "tail", None
    return None, volume


def features(measures):
    attack, width = measures[4], measures[7]
    centroids, bands, envelope = measures[8:11], measures[11:35], measures[35:43]
    return ([math.log2(max(value, 20.0) / 20.0) / 10.0 for value in centroids]
            + [value / 60.0 for value in bands]
            + [value / 96.0 for value in envelope]
            + [math.log10(attack + 0.01) / 4.0, width / 2.0])


def tags(mother, preset, measures):
    centroid = sum(measures[8:11]) / 3.0
    result = [mother["subcategory"].lower(), "mono" if preset.get("master.mode") else "poly"]
    traits = [("arp", preset.get("arp.on")), ("dark", centroid < 500.0), ("bright", centroid > 3000.0),
              ("wide", measures[7] > 0.15), ("distorted", preset.get("dist.on")),
              ("unison", preset.get("oscA.unison") >= 5), ("percussive", preset.get("env1.s") == 0),
              ("moving", used_sources(preset) & set(LFO_SOURCES)), ("echo", preset.get("delay.on")),
              ("space", preset.get("reverb.on"))]
    return result + [name for name, present in traits if present]


def load_mothers():
    mothers = [json.loads(path.read_text(encoding="utf-8")) for path in sorted(MOTHERS.glob("*.json"))]
    return sorted(mothers, key=lambda mother: (CATEGORIES.index(mother["category"]), mother["subcategory"],
                                               mother["id"]))


def generate(lab, parameters):
    mothers = load_mothers()
    accepted = collections.defaultdict(list)
    kept = collections.defaultdict(list)
    attempts = collections.Counter()
    rejected = collections.Counter()

    for turn in range(HIGHEST_ROUND):
        batch = []
        for mother in mothers:
            need = PRESETS_PER_MOTHER - len(accepted[mother["id"]])
            if need <= 0:
                continue
            for _ in range(need + need // 2 + 2):
                attempt = attempts[mother["id"]]
                attempts[mother["id"]] += 1
                preset = Preset(parameters, mother["params"])
                if attempt:
                    rng = random.Random(f"{SEED}:{mother['id']}:{attempt}")
                    vary(rng, preset, mother["category"], 1.0 + SCALE_STEP * turn)
                batch.append((mother, attempt, preset))
        if not batch:
            break
        results = run_lab(lab, [candidate_line(mother, preset) for mother, _, preset in batch])

        for (mother, attempt, preset), measures in zip(batch, results):
            if len(accepted[mother["id"]]) >= PRESETS_PER_MOTHER:
                continue
            reason, volume = judge(mother, measures)
            if reason is None:
                vector = features(measures)
                threshold = SUBCATEGORY_DISTANCE.get(mother["subcategory"], DISTANCE)
                group = kept[(mother["category"], mother["subcategory"])]
                if any(math.dist(vector, other) < threshold for other in group):
                    reason = "too similar"
            if reason is not None:
                rejected[reason] += 1
                if attempt == 0 and reason != "too similar":
                    print(f"mother rejected: {mother['id']} ({reason}) {measures[:8]}", file=sys.stderr)
                continue
            group.append(vector)
            preset.set("master.volume", round(volume, 1))
            accepted[mother["id"]].append((preset, tags(mother, preset, measures)))

        total = sum(map(len, accepted.values()))
        print(f"round {turn + 1}: {total} accepted, rejected {dict(rejected)}", file=sys.stderr)

    short = {key: len(value) for key, value in accepted.items() if len(value) < PRESETS_PER_MOTHER}
    if short:
        raise SystemExit(f"quota not reached: {short}")
    return mothers, accepted


def name_pool(category):
    pairs = [f"{adjective} {noun}" for adjective in ADJECTIVES[category].split() for noun in NOUNS[category].split()
             if adjective != noun]
    random.Random(f"{SEED}:names:{category}").shuffle(pairs)
    return iter(pairs)


def build_bank(mothers, accepted):
    names = {category: name_pool(category) for category in CATEGORIES}
    used = set()
    numbers = collections.Counter()
    bank = []

    for mother in mothers:
        category, subcategory = mother["category"], mother["subcategory"]
        for preset, labels in accepted[mother["id"]]:
            name = next(candidate for candidate in names[category] if candidate not in used)
            used.add(name)
            numbers[(category, subcategory)] += 1
            identifier = f"{category}-{subcategory}-{numbers[(category, subcategory)]:04d}".lower()
            bank.append({"format": FORMAT, "id": identifier, "name": name, "category": category,
                         "subcategory": subcategory, "tags": labels, "params": preset.changed()})
    return bank


def main():
    options = argparse.ArgumentParser()
    options.add_argument("--lab", type=pathlib.Path, default=LAB)
    options.add_argument("--output", type=pathlib.Path, default=BANK)
    arguments = options.parse_args()
    listed = subprocess.run([str(arguments.lab), "--parameters"], capture_output=True, text=True, check=True)
    parameters = {parameter.name: parameter for parameter in map(Parameter, listed.stdout.splitlines())}
    bank = build_bank(*generate(arguments.lab, parameters))
    text = json.dumps(bank, separators=(",", ":"))
    arguments.output.write_bytes(gzip.compress(text.encode("utf-8"), 9, mtime=0))
    print(f"{len(bank)} presets, {arguments.output.stat().st_size} bytes")


if __name__ == "__main__":
    main()
