#pragma once
// What Windows measures (tools/reverb_room_stats.py, OpenAL Soft 1.25.2, a click 4 m away), as
// the Mac's targets for kmrp-asa-reverb.h. Made by work/eax-asa/gen_targets.py from
// testing/benchmarks/reverb-room-stats-baseline.json; do not edit by hand.

namespace kmrp_asa {

// KMRP Reverb, per preset type: with d the decay FromRoom works out (s) and L its level (dB),
// the decay heard is exp(rt60[0] ln d + rt60[1]), the mids L + mids[0] ln d + mids[1], the lows
// L + lows[0] ln d + lows[1], the broadband level L + level[0] ln d + level[1]. Fitted on every
// room of the type Windows measured (ROOMS); a type with none takes the Hallway's.
struct KmrpFit { int rooms; float rt60[2], mids[2], lows[2], level[2]; };
constexpr KmrpFit kKmrpFit[24] = {
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 0 the game's "none": kept as the game sends it
    {1, {1.0000f, -0.5476f}, {0.0000f, -11.0510f}, {0.0000f, 0.7251f}, {0.0000f, -17.1483f}},  // 1 Padded cell
    {147, {0.9866f, 0.0248f}, {0.2772f, 2.7907f}, {0.3099f, -0.5179f}, {-0.2434f, -3.1987f}},  // 2 Room
    {0, {0.9857f, 0.0246f}, {0.5958f, 2.1975f}, {0.6288f, -0.2246f}, {-0.2170f, -2.4321f}},  // 3 Bathroom
    {71, {0.9180f, -1.0176f}, {0.6435f, -12.4513f}, {1.1186f, -3.8116f}, {0.9641f, -20.5235f}},  // 4 Living room
    {20, {1.0518f, -0.0871f}, {1.4595f, 0.6183f}, {0.8442f, -0.7490f}, {0.8890f, -4.1017f}},  // 5 Stone room
    {9, {0.9917f, 0.0121f}, {0.5607f, 2.2565f}, {0.6801f, -0.8584f}, {0.0402f, -3.7133f}},  // 6 Auditorium
    {1, {1.0000f, 0.0147f}, {0.0000f, 2.8473f}, {0.0000f, -0.2082f}, {0.0000f, -3.7019f}},  // 7 Concert hall
    {14, {1.0666f, -0.0738f}, {0.1328f, 1.1542f}, {0.3611f, -0.2536f}, {-0.1700f, 0.8791f}},  // 8 Cave
    {0, {0.9857f, 0.0246f}, {0.5958f, 2.1975f}, {0.6288f, -0.2246f}, {-0.2170f, -2.4321f}},  // 9 Arena
    {6, {1.2079f, -0.3942f}, {1.0490f, 1.6859f}, {1.0132f, -2.0286f}, {0.7140f, -7.2491f}},  // 10 Hangar
    {35, {0.4837f, -1.1229f}, {0.4972f, 2.3446f}, {0.6752f, -3.1836f}, {0.6134f, -10.9222f}},  // 11 Carpeted hallway
    {213, {0.9857f, 0.0246f}, {0.5958f, 2.1975f}, {0.6288f, -0.2246f}, {-0.2170f, -2.4321f}},  // 12 Hallway
    {59, {0.9872f, 0.0213f}, {0.1313f, 2.3804f}, {0.1646f, -0.0932f}, {-0.6766f, -1.4261f}},  // 13 Stone corridor
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 14 Alley, outdoor: kept as the game sends it
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 15 Forest, outdoor: kept as the game sends it
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 16 City, outdoor: kept as the game sends it
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 17 Mountains, outdoor: kept as the game sends it
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 18 Quarry, outdoor: kept as the game sends it
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 19 Plain, outdoor: kept as the game sends it
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 20 Parkinglot, outdoor: kept as the game sends it
    {31, {1.7699f, -0.9119f}, {1.2296f, 2.0184f}, {1.1146f, -1.5778f}, {0.5998f, -6.8585f}},  // 21 Sewer pipe
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 22 Underwater, outdoor: kept as the game sends it
    {0, {0, 0}, {0, 0}, {0, 0}, {0, 0}},  // 23 Generic, outdoor: kept as the game sends it
};

// Standard Reverb, per row: the decay heard (s), the mids, lows and broadband level against the
// direct sound (dB, the game's send included), the reflections delay (s), and whether Windows
// measured it (else worked out from the row's fields by the fit of those it did). ON false: dry.
struct RowTarget { bool on; float rt60, mids, lows, level, reflections; bool measured; };
constexpr RowTarget kStandard[24] = {
    {false, 0, 0, 0, 0, 0, false},  // 0: the game's "none", dry
    {true, 0.159f, -37.29f, -12.92f, -32.47f, 0.001f, true},  // 1 Padded cell
    {true, 0.405f, -13.46f, -12.94f, -19.45f, 0.002f, true},  // 2 Room
    {true, 1.510f, -3.10f, -2.44f, -12.43f, 0.007f, true},  // 3 Bathroom
    {true, 0.278f, -48.00f, -23.73f, -43.31f, 0.003f, true},  // 4 Living room
    {true, 2.333f, -11.97f, -12.01f, -16.94f, 0.012f, true},  // 5 Stone room
    {true, 4.334f, -14.63f, -14.58f, -21.29f, 0.020f, true},  // 6 Auditorium
    {true, 3.935f, -13.59f, -13.12f, -20.32f, 0.020f, true},  // 7 Concert hall
    {true, 2.916f, -15.16f, -15.10f, -15.59f, 0.015f, true},  // 8 Cave
    {true, 7.166f, -11.78f, -11.46f, -20.25f, 0.020f, true},  // 9 Arena
    {true, 9.867f, -8.99f, -8.68f, -18.38f, 0.020f, true},  // 10 Hangar
    {true, 0.208f, -34.74f, -27.82f, -44.40f, 0.002f, true},  // 11 Carpeted hallway
    {true, 1.500f, -8.83f, -9.00f, -14.21f, 0.007f, true},  // 12 Hallway
    {true, 2.734f, -9.99f, -9.65f, -14.45f, 0.013f, true},  // 13 Stone corridor
    {true, 1.572f, -13.09f, -12.95f, -17.86f, 0.007f, false},  // 14 Alley
    {true, 1.466f, -29.43f, -15.40f, -26.46f, 0.162f, false},  // 15 Forest
    {true, 1.514f, -31.24f, -29.20f, -35.62f, 0.007f, false},  // 16 City
    {true, 1.273f, -34.38f, -27.31f, -39.51f, 0.300f, false},  // 17 Mountains
    {true, 1.563f, -11.85f, -8.13f, -14.32f, 0.061f, false},  // 18 Quarry
    {true, 1.450f, -38.69f, -31.47f, -40.61f, 0.179f, false},  // 19 Plain
    {true, 1.780f, -23.37f, -22.89f, -25.91f, 0.008f, false},  // 20 Parkinglot
    {true, 2.702f, -0.38f, -0.48f, -10.19f, 0.014f, true},  // 21 Sewer pipe
    {true, 1.140f, -8.47f, 3.90f, -12.68f, 0.007f, false},  // 22 Underwater
    {true, 1.563f, -10.29f, -11.12f, -15.84f, 0.007f, false},  // 23 Generic
};

}  // namespace kmrp_asa
