// SPDX-License-Identifier: GPL-3.0-or-later
// One row per unmeasured gesture. First array: ticks to next column,
// including breaths. Second: key lengths per head in reading order,
// including the extension from each tied endpoint. Zero follows the
// spacing. The third array gives delays within stacked chords,
// deducted from the holds. A = 25 ms/tick. B starts at the last chord.
static const struct { int gap[16], hold[24], delay[6]; } touch[]={
    {{12,8,6,7,23},{53,43,33,26,19},{0}},
    {{5,6,9,6,7,18},{5,6,37,36,27,21,15},{0}},
    {{5,6,9,6,9,13,4,4,4,4,4,5,6},{5,6,94,87,51,32},{0}},
    {{17,5,6,14,8},{17,30},{0}},
    {{14,5,4,4,4,4,5,8},{47,47,14},{2}},
    {{13,4,6,13,5,4,4,5,7},{23,13,23,4,6,38,38},{0}},
    {{19,5,4,4,4,5,7},{46,46},{0}},
    {{15,5,14,4,6},{19,19,15,36,5,14,14},{0}},
    {{3,4,5,6,9,25},{3,48,8,5,15,9,23,23},{0}},
    {{6,6,10,7,7,22},{6,6,42,41,32,25,17},{0}},
    {{5,7,10,7,6,10,4,4,4,4,4,5,8},{5,7,58,23,38,49,43},{0}},
    {{13,5,4,4,4,5,10},{42,34,14,45},{0}},
    {{23,6,5,5,6,10},{23,50,52},{0}},
    {{7,5,7,6,16,6,5,6,7,18},{39,5,28,21,15,40,5,29,23,16},{0}},
    {{8,5,5,6,7,18,8,7,7,11},{46,5,5,29,23,17,48,27,35,28},{0}},
    {{5,5,7,24,4,8},{5,5,7,33,33,33,24},{0}},
    {{7,5,5,6,12,7,10},{33,5,5,6,12,7,15,16},{0}},
    {{12,8,6,4,16,4,4,7},{18,18,12,18,9,5,4,56,16,56},{0}},
    {{6,6,13,10},{6,34,6,13,10},{0}},
    {{4,13,4,4,4,4,8},{4,28,13,40,40},{0}},
    {{18,7,12,7,16,36,20},{24,42,7,19,7,16,31,46,49,53,19},{0}},
    {{144},{0},{13,10,7,4,0,2}}
};

// p.12 patterns. Anchor by gesture and head (both one-based), or by
// negative bar number and eighth. Intervals are signed semitones.
// Above = cadence (tremblement), below = pincé, optionally prepared.
// A negative lean is a plain port de voix. The two little descending
// approaches in system 4 supply their own notes (coulé).
static const struct { int group,head,step,lean; } turns[]={
    {1,1,-2,0},{4,1,-1,4},{4,4,2,0},{7,3,1,0},
    {8,4,-1,4},{8,7,2,0},{9,6,-2,0},
    {12,4,-2,5},{13,1,1,0},{16,7,1,0},{18,1,-1,3},
    {19,4,2,0},{20,2,-2,-4},{21,1,2,0},{21,6,-2,-5},{21,9,2,10},
    {-14,10,1,0},{-25,4,1,0}
};
