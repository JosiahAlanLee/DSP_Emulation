# Namagiri Dream

Patch a pitch and clock. DREAM holds the latest note in volts per octave and PLAY goes high for the answer. In Auto, 16 rising edges record a phrase and the next 16 play the answer, ignoring new pitch input. The 33rd edge begins fresh capture. Pitch rounds to the nearest semitone within ±5 V. Clock only the steps you want to learn. A held pitch on a rest counts as a repeated note if clocked.

For manual use turn Auto off. Capture up to 16 notes in a rolling window. Pulse SLEEP to freeze capture and hold the output. One answer note is computed per sample until ready. RECALL arms playback from the start on the next clock (including a simultaneous edge). It also works without waiting for sleep, computing missing notes on demand. Manual playback loops. FORGET takes priority, clears memory and returns to listening. State is transient. Patches retain the mode and cables.

## Rule

Keep the source pitch vocabulary. Starting at its last note, aim for the inverse of each successive source interval. Skip unisons where possible. Prefer a directed pair absent from the entire input, including its wrap. Within that class minimize semitone distance to the target, adding four for each prior visit to that candidate in the answer or sixteen if the approach was also identical. Break ties by first occurrence. A constant phrase stays constant. Two pitches can force familiar transitions.

For example, 0, 3, 5, 7 semitones above C becomes 3, 0, 5, 3. This is deterministic constrained composition. No model training or background thread is involved.

## ByteBusLab

Open examples/namagiri-dream.vcv and connect Kamea MIX to your audio interface. CLK/BUS accepts a mono trigger or the clock on channel nine of Namagiri's bus. The example uses the bus so the clock and pitch travel the same cable distance. Use the three panel buttons or corresponding gate inputs for manual control. The two LEDs indicate sleep and playback.
