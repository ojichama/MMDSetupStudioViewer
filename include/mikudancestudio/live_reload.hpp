// ===========================================================================
// Live reload - NOT part of the MikuMikuDance v9.32 port.
// ===========================================================================
// Opt-in watcher that re-loads one PMX from disk whenever it changes, so an
// external authoring tool can push a model into a running viewer without the
// operator touching the UI.  See src/app/live_reload.cpp for the contract.
//
// With MIKUDANCESTUDIO_LIVE_PMX unset, LiveReloadPoll returns on its first
// branch and nothing in the port observes this translation unit.
// ===========================================================================
#ifndef MIKUDANCESTUDIO_LIVE_RELOAD_HPP
#define MIKUDANCESTUDIO_LIVE_RELOAD_HPP

namespace mikudancestudio {

class MMDApp;

// Call once per idle frame, before the frame driver.
void LiveReloadPoll(MMDApp* app);

} // namespace mikudancestudio

#endif // MIKUDANCESTUDIO_LIVE_RELOAD_HPP
