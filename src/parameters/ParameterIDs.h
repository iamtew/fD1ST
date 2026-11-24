#pragma once

namespace ParamID
{

inline constexpr const char* out_db = "out_db";

inline constexpr const char* xover1_hz = "xover1_hz";
inline constexpr const char* xover2_hz = "xover2_hz";

inline constexpr const char* b0_drive_db = "b0_drive_db";
inline constexpr const char* b1_drive_db = "b1_drive_db";
inline constexpr const char* b2_drive_db = "b2_drive_db";

inline constexpr const char* b0_mix = "b0_mix";
inline constexpr const char* b1_mix = "b1_mix";
inline constexpr const char* b2_mix = "b2_mix";

inline constexpr const char* kDriveIds[3] { b0_drive_db, b1_drive_db, b2_drive_db };
inline constexpr const char* kMixIds[3]   { b0_mix, b1_mix, b2_mix };

} // namespace ParamID
