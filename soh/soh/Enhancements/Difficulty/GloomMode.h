#pragma once

namespace GloomMode {
// While enabled, Gloom Mode owns Link's Heart Containers and other modes must not change them.
[[nodiscard]] bool IsEnabled();
} // namespace GloomMode
