#pragma once

namespace cp
{

class PedalRegistry;

// Registers every built-in pedal. Adding a pedal = one class + one line here.
void registerBuiltinPedals (PedalRegistry&);

} // namespace cp
