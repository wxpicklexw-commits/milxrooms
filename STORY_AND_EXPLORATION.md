# MILXROOMS narrative and exploration direction

## Core premise

The player is a missing-person investigator who enters a sealed commercial building after receiving a distress transmission from a search team that disappeared inside it. The transmission appears to come from the player's own radio, but its timestamps predate the investigation. Level 0 is not simply a maze: it is an impossible place that is imitating the building and the people who entered it.

The central mystery is not "where is the exit?" It is "who is transmitting, why does the place know the player, and what happened to the first team?"

## Story delivery

- Environmental evidence, field recordings, incident reports, altered signage and spatial anomalies carry the story.
- Evidence should be discovered by exploring optional branches, not presented as a checklist or waypoint trail.
- Each discovery should add a new fact, contradict an earlier assumption, or change the meaning of a familiar location.
- Keep exposition sparse. The environment and sound should do most of the work.
- The exit is an unreliable promise. Reaching it is not the same as understanding or escaping the place.

## Current playable narrative foundation

The Backrooms run now contains five discoverable field-record fragments. They establish that the rescue radio is deceptive, the building has no real-world site, voices can imitate the player, the halls may be rearranging, and the apparent exit may be a loop. Fragments are discovered by proximity during exploration and presented as field-record text.

This is the first narrative layer, not the finished campaign. The next pass should turn the fragments into authored evidence props with inspection, audio playback, persistent journal entries and optional branches.

## Exploration and procedural generation decisions

- Backrooms Level 0 remains the only selectable map in the current playable build.
- Generate connected room clusters from a deterministic run seed, with guaranteed routes between the start, story-critical spaces and the finale.
- Vary room dimensions, wall openings, dead ends, landmarks, prop clusters, lighting failures and optional passages. Avoid changing only the positions of identical props.
- Use authored room archetypes and connectivity constraints so generated layouts remain coherent and navigable.
- Place story evidence in optional spaces and ensure critical evidence cannot be trapped behind blocked or unreachable geometry.
- Keep a reproducible seed in run metadata so bugs and favorite layouts can be replayed.
- Monster appearances should be driven by a director that considers player progress, visibility, recent encounters and safe spawn locations. Avoid fixed spawn schedules and never spawn a creature in the player's view or inside collision geometry.

## Pacing target

A typical complete run should take 30–60 minutes. Exploration, tension and story discoveries should create the pacing; do not stretch the run with repetitive item collection. Shorter routes and optional discoveries can support replayability.

## Horror and presentation

Use a blend of psychological dread, liminal atmosphere and dangerous encounters. The visual target is photorealistic bodycam footage, with restrained lens distortion, exposure response, grain and believable material detail. Maintain continuous environmental ambience, with local changes in hum, room tone and distant sounds to make spaces feel inhabited. Monsters should be unpredictable and lethal when they catch the player, with a distinct close-range jumpscare before the death transition.

## Implementation order

1. Build a deterministic, connectivity-aware Backrooms layout generator and validate player/monster navigation.
2. Add authored room archetypes, landmarks and non-repeating prop dressing.
3. Replace proximity-only story fragments with inspectable evidence and a persistent journal.
4. Add a narrative event director for radio transmissions, environmental changes and story reveals.
5. Replace fixed monster placements with safe, state-aware encounter placement.
6. Tune ambience, encounter pacing and 30–60 minute run balance.
