# MILXROOMS story and exploration

## Core premise

The protagonist, milxstka, wakes inside Level 0 after a car accident. Their last clear memory is the road, headlights and impact. The bodycam is already recording. There is no reliable explanation for how they arrived, and no immediate understanding of the place.

A complete stranger becomes the central missing person in the mystery. Their voice appears in recordings and transmissions left throughout Level 0. The player never meets another person face-to-face during the expedition, but voices, recordings and messages create the feeling of being in contact with someone who may be nearby, long gone, or not human.

The Backrooms are ancient and may be conscious. The game should provide evidence and contradictions without explaining their origin or nature.

## Story delivery

- Begin with grounded, documentary-like bodycam footage and believable survival details.
- Let the environment gradually become surreal without abruptly abandoning the realism of the opening.
- Use bodycam recordings, radio transmissions, documents, environmental details and occasional memory fragments.
- Keep milxstka mostly quiet, with restrained spoken lines at meaningful moments.
- Make the stranger's recordings useful but not fully trustworthy. Some later recordings may imitate the stranger's voice.
- Keep the player physically alone. Human interaction comes through recordings, radios and voices.
- Each discovery should add a fact, contradict an assumption or change the meaning of an earlier clue.
- Avoid a secret-laboratory explanation and avoid fully explaining the Backrooms.

## Level 0 exploration

Level 0 is one enormous, interconnected maze. Its identity is consistent: yellowed wallpaper, damp carpet, fluorescent ceiling panels and ordinary office remnants. The layout should vary through room scale, sightlines, wall openings, prop clusters, lighting failures and occasional impossible spaces rather than changing the visual theme every few rooms.

The generator must be deterministic from a run seed. Hand-authored landmarks and story-critical locations must remain present and reachable. Optional branches should contain evidence, environmental stories and dangerous discoveries. The player should never need to collect a generic set of keys or fuses just to make progress.

The current native layout uses a connected cell grid with guaranteed doorway links and a larger central opening. Authored spaces include an abandoned workstation, storage shelving, a damaged ceiling section and a row of chairs. Procedural lighting, stains and scattered objects break up repetition.

## Narrative progression

The campaign is one continuous expedition with ten narrative chapters, not ten disconnected maps. Chapters are triggered by discoveries and major environmental changes. The stranger's identity, the missing people and the accident should become more connected over time, but the exact nature of the Backrooms remains unresolved.

Player choices should be subtle and consequential: whether to preserve or destroy a recording, trust a transmission, follow a voice, investigate a disturbing space or leave evidence behind. Choices should not be labeled as good or evil. Exploration and decisions together determine which of six endings becomes available.

## Horror and pacing

- Mix long stretches of environmental dread with brief, unpredictable encounters.
- Use transformed humans and native inhabitants with distinct origins and behaviors.
- Let monster behavior react to story progress and the environment rather than relying on predictable chase loops.
- Change the environment and audio after major discoveries.
- Target a 30–60 minute first complete run, with optional spaces and alternate evidence rewarding replay.
- Preserve uncertainty. Personal mysteries can receive meaningful answers while the larger place remains unknowable.

## Implementation priorities

1. Deterministic connected Level 0 generation with stable landmarks.
2. Authored evidence props with inspection, audio playback and persistent journal entries.
3. Optional routes and story discoveries that affect narrative state.
4. A state-aware encounter director with safe monster placement.
5. Environmental changes and radio events tied to discoveries.
6. Ending conditions and cinematic sequences driven by evidence and player choices.
