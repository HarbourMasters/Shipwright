#pragma once

// Burn, freeze and shock damage ticks: the small repeated damage Link takes while the effect lasts.
namespace DamageTicks {
void SetSuppressed(bool suppressed);
// True, once, for the health change caused by a damage tick that landed this frame.
bool ConsumeTick();
} // namespace DamageTicks
