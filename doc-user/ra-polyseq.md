# ra-polyseq — Polyphonic Chord Sequencer

Records and plays back polyphonic CV steps. Each step stores up to 16 channels of 1 V/oct pitch CV.

## Controls
- **Write / Rest / Clear / Reset**: recording and editing actions.
- **Prev / Next**: move the edit cursor.
- **Run**: enable external step triggers.

## Inputs
- **Poly In**: polyphonic 1 V/oct pitch CV recorded into steps.
- **Write / Rest / Clear / Reset / Prev / Next / Run**: trigger/CV inputs for each action.

## Outputs
- **Poly Out**: polyphonic pitch CV for the current step.
- **Gate**: polyphonic gate, 10 V for active channels and 0 V on rests.
- **Trig**: polyphonic trigger pulse on each step advance.
- **End**: trigger pulse on sequence wrap.
