#pragma once
namespace solitaire {

// Kobo's reader (Nickel) is paused while the game runs, but its "go to sleep after N minutes"
// timer keeps counting; after a long game it would put the reader to sleep the moment it resumes.
// This queues one press of each page-turn button (forward, then back) for Nickel to read when it
// resumes, so it sees recent use: on the home screen they do nothing, and in a book the two
// cancel out. Buttons Nickel holds exclusively still accept written events (they go to Nickel).
// Returns false if the reader has no page-turn buttons (nothing is sent).
bool nudgeNickelAwake();

}  // namespace solitaire
